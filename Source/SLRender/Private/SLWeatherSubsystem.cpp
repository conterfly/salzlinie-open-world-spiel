#include "SLWeatherSubsystem.h"

#include "Engine/World.h"
#include "Interfaces/SLWorldClock.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "Save/SLSaveSubsystem.h"
#include "SLClimateDef.h"
#include "SLEventBus.h"
#include "SLGameplayTags.h"
#include "SLLightning.h"
#include "SLLightSettings.h"
#include "SLLog.h"
#include "SLMaterialParameterSubsystem.h"
#include "SLRenderCsv.h"
#include "SLServices.h"
#include "SLSkyDef.h"
#include "SLSkyRig.h"
#include "SLSunMath.h"
#include "SLWeatherDef.h"
#include "SLWeatherSettings.h"
#include "Stats/Stats.h"

namespace
{
	/** Springt die Uhr in einem Bild so weit, hat jemand geschlafen oder sl.Time.Set benutzt. Zeitfaktor 60 schafft das nie. */
	constexpr double ClockJumpHours = 1.0;

	/** Ab hier gilt das Ziel als das Wetter, das man sieht. */
	constexpr double HalfWay = 0.5;

	constexpr double WeatherHoursPerDay = 24.0;

	template <typename EnumType>
	void SerializeByte(FArchive& Ar, EnumType& Value, EnumType Last)
	{
		uint8 Byte = static_cast<uint8>(Value);
		Ar << Byte;
		if (Byte > static_cast<uint8>(Last))
		{
			Ar.SetError();
			return;
		}
		Value = static_cast<EnumType>(Byte);
	}

	void SerializeLook(FArchive& Ar, FSLWeatherLook& Look)
	{
		Look.Sky.Serialize(Ar);
		Look.Values.Serialize(Ar);
		Ar << Look.WindDeg;
	}
}

const USLWeatherSettings& USLWeatherSubsystem::LoadSettings()
{
	const TSoftObjectPtr<USLWeatherSettings>& Asset = GetDefault<USLWeatherSubsystem>()->SettingsAsset;
	const USLWeatherSettings* Loaded = nullptr;
	if (!Asset.IsNull() && FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: kleine Tabellen, werden vor dem ersten Bild gebraucht.
		Loaded = Asset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("DA_WeatherSettings fehlt (%s), es bleibt immer klar. Tools/CreateAssets.ps1 legt es an"), *Asset.ToString());
		Loaded = GetDefault<USLWeatherSettings>();
	}
	return *Loaded;
}

void USLWeatherSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Settings = &LoadSettings();
	Sequence.SetUp(*Settings);
	Random.Initialize(Settings->SeedNumber);
	RegionId = Settings->StartRegionId;
	Climate = Settings->FindClimate(RegionId);
	Planned = Settings->FindWeather(Settings->StartWeather) != nullptr ? Settings->StartWeather : ESLWeather::Clear;
	StartYearDay = ASLSkyRig::LoadSettings().StartYearDay;
	constexpr float SecPerMin = 60.0f;
	StayLeftSec = Random.FRandRange(Settings->MinStayMin, Settings->MaxStayMin) * SecPerMin;
	StrikeLeftSec = Settings->MinStrikeSec;
	StartBlend(Planned, 0.0);
	RegisterService();
}

void USLWeatherSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Je nach Startweg (z. B. PIE) kennt die Welt ihre Spielinstanz in Initialize noch nicht.
	RegisterService();
	FillForecast();
	WriteWind();
}

void USLWeatherSubsystem::Deinitialize()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Unregister<ISLWeather>(this);
	}
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->UnregisterSaveable(*this);
	}
	Super::Deinitialize();
}

bool USLWeatherSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USLWeatherSubsystem::RegisterService()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Register<ISLWeather>(this);
	}
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		// Erst die Uhr, sonst hielte das Wetter ihre neue Zeit für einen Sprung.
		FSLSaveableOptions Options;
		Options.After = { TEXT("WorldClock") };
		Save->RegisterSaveable(*this, Options);
	}
}

TStatId USLWeatherSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLWeatherSubsystem, STATGROUP_Tickables);
}

void USLWeatherSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SL_TIMING_SCOPE(SLRender, Weather, Gameplay);

	FollowClock(DeltaTime);
	if (AdvanceSequence(DeltaTime) && !bForced)
	{
		StartBlend(Planned, Sequence.GetBlendSec(Target, Planned));
	}
	else
	{
		AdvanceBlend(DeltaTime);
	}
	GustClockSec += DeltaTime;
	WriteWind();
	AdvanceLightning(DeltaTime);
}

void USLWeatherSubsystem::FollowClock(double DeltaTime)
{
	const double TotalHours = ReadTotalHours();
	if (LastTotalHours >= 0.0 && TotalHours - LastTotalHours >= ClockJumpHours)
	{
		SkipHours(TotalHours - LastTotalHours);
	}
	else if (LastTotalHours >= 0.0)
	{
		RainTotalMm += Look.Values.RainMmH * FMath::Max(TotalHours - LastTotalHours, 0.0);
	}
	LastTotalHours = TotalHours;
}

void USLWeatherSubsystem::SkipHours(double Hours)
{
	if (!ensureMsgf(FMath::IsFinite(Hours) && Hours >= 0.0, TEXT("Das Wetter laeuft nur vorwaerts, nicht um %f Stunden"), Hours))
	{
		return;
	}
	RainTotalMm += GetForecastRainMm(Hours);
	AdvanceSequence(Hours * Settings->GameHourSec);
	StartBlend(bForced ? Target : Planned, 0.0);
}

double USLWeatherSubsystem::GetForecastRainMm(double Hours) const
{
	const auto GetRainMmH = [this](ESLWeather Weather)
	{
		const USLWeatherDef* const Def = Settings->FindWeather(Weather);
		return Def != nullptr ? Def->Values.RainMmH : 0.0f;
	};
	if (bForced)
	{
		return GetRainMmH(Target) * Hours;
	}
	double LeftHours = Hours;
	double SumMm = 0.0;
	const auto AddStep = [&LeftHours, &SumMm, &GetRainMmH, this](ESLWeather Weather, double StaySec)
	{
		const double StepHours = FMath::Clamp(StaySec / Settings->GameHourSec, 0.0, LeftHours);
		SumMm += GetRainMmH(Weather) * StepHours;
		LeftHours -= StepHours;
	};
	AddStep(Planned, StayLeftSec);
	for (const FSLWeatherStep& Step : Forecast)
	{
		AddStep(Step.Weather, Step.StaySec);
	}
	return SumMm;
}

bool USLWeatherSubsystem::AdvanceSequence(double Seconds)
{
	StayLeftSec -= Seconds;
	bool bNew = false;
	while (StayLeftSec <= 0.0)
	{
		FillForecast();
		if (Forecast.IsEmpty())
		{
			// Ohne Klimatabelle, oder das Klima kennt nur dieses eine Wetter.
			constexpr double RetrySec = 600.0;
			StayLeftSec = RetrySec;
			break;
		}
		Planned = Forecast[0].Weather;
		StayLeftSec += Forecast[0].StaySec;
		Forecast.RemoveAt(0);
		bNew = true;
	}
	if (bNew)
	{
		FillForecast();
	}
	return bNew;
}

void USLWeatherSubsystem::FillForecast()
{
	if (Climate == nullptr)
	{
		return;
	}
	double AheadSec = StayLeftSec;
	for (const FSLWeatherStep& Step : Forecast)
	{
		AheadSec += Step.StaySec;
	}

	// Kommt dasselbe Wetter noch einmal, verlängert es nur das letzte. Die Grenze greift, wenn es gar kein anderes gibt.
	constexpr int32 MaxDraws = 500;
	for (int32 Draw = 0; Draw < MaxDraws && Forecast.Num() < ForecastCount; ++Draw)
	{
		const ESLWeather Last = Forecast.IsEmpty() ? Planned : Forecast.Last().Weather;
		const FSLWeatherStep Step = Sequence.Draw(*Climate, GetMonth(AheadSec / Settings->GameHourSec), Last, Random);
		AheadSec += Step.StaySec;
		if (Step.Weather != Last)
		{
			Forecast.Add(Step);
		}
		else if (Forecast.IsEmpty())
		{
			StayLeftSec += Step.StaySec;
		}
		else
		{
			Forecast.Last().StaySec += Step.StaySec;
		}
	}
}

void USLWeatherSubsystem::SetRegion(FName NewRegionId)
{
	const USLClimateDef* const NewClimate = Settings->FindClimate(NewRegionId);
	RegionId = NewRegionId;
	if (NewClimate == Climate)
	{
		return;
	}
	Climate = NewClimate;
	Forecast.Reset();
	Sequence.ResetBalance();
	if (Climate != nullptr && Climate->GetMonth(GetMonth(0.0)).GetPct(Planned) <= 0.0f)
	{
		// Dieses Wetter gibt es hier nicht, deshalb nicht erst sein Ende abwarten.
		StayLeftSec = 0.0;
	}
	FillForecast();
}

FSLWeatherLook USLWeatherSubsystem::MakeLook(ESLWeather Weather)
{
	FSLWeatherLook Made;
	if (const USLWeatherDef* const Def = Settings->FindWeather(Weather))
	{
		Made.Values = Def->Values;
		Made.Sky = Def->Sky != nullptr ? Def->Sky->State : FSLSkyState();
	}
	Made.WindDeg = Settings->MainWindDeg + Settings->WindSpreadDeg * Random.FRandRange(-1.0f, 1.0f);
	return Made;
}

void USLWeatherSubsystem::StartBlend(ESLWeather Weather, double Seconds)
{
	// Auch mitten in einem anderen Übergang beginnt der neue bei dem, was gerade zu sehen ist.
	Current = BlendSec > 0.0 && BlendDoneSec < HalfWay * BlendSec ? Current : Target;
	From = Look;
	To = MakeLook(Weather);
	Target = Weather;
	BlendSec = FMath::Max(0.0, Seconds);
	BlendDoneSec = 0.0;
	if (BlendSec > 0.0)
	{
		SendChanged();
		return;
	}
	Current = Target;
	Look = To;
	++LookVersion;
	SendChanged();
}

void USLWeatherSubsystem::AdvanceBlend(double Seconds)
{
	if (BlendSec <= 0.0)
	{
		return;
	}
	const double OldAlpha = BlendDoneSec / BlendSec;
	BlendDoneSec = FMath::Min(BlendSec, BlendDoneSec + Seconds);
	const double Alpha = BlendDoneSec / BlendSec;
	++LookVersion;
	if (Alpha >= 1.0)
	{
		Look = To;
		Current = Target;
		BlendSec = 0.0;
		BlendDoneSec = 0.0;
		SendChanged();
		return;
	}
	Look.Sky = FSLSkyState::Blend(From.Sky, To.Sky, Alpha);
	Look.Values = FSLWeatherValues::Blend(From.Values, To.Values, Alpha);
	Look.WindDeg = From.WindDeg + Alpha * FMath::FindDeltaAngleDegrees(From.WindDeg, To.WindDeg);
	if (OldAlpha < HalfWay && Alpha >= HalfWay)
	{
		SendChanged();
	}
}

void USLWeatherSubsystem::RequestWeather(ESLWeather Weather, float TransitionSec)
{
	const bool bValid = static_cast<int32>(Weather) < FSLWeatherSequence::Count && FMath::IsFinite(TransitionSec);
	if (!ensureMsgf(bValid, TEXT("Unbekanntes Wetter %d oder ungueltige Dauer %f"), static_cast<int32>(Weather), TransitionSec))
	{
		return;
	}
	bForced = true;
	if (Weather != Target || (BlendSec > 0.0 && TransitionSec <= 0.0f))
	{
		StartBlend(Weather, TransitionSec);
	}
}

void USLWeatherSubsystem::ReleaseWeather(float TransitionSec)
{
	if (!bForced)
	{
		return;
	}
	bForced = false;
	if (Planned != Target)
	{
		StartBlend(Planned, FMath::IsFinite(TransitionSec) ? TransitionSec : Sequence.GetBlendSec(Target, Planned));
	}
}

FSLWeatherState USLWeatherSubsystem::GetWeather() const
{
	const double TotalHours = ReadTotalHours();
	FSLWeatherState State;
	State.Current = Current;
	State.Target = Target;
	State.Alpha = BlendSec > 0.0 ? static_cast<float>(BlendDoneSec / BlendSec) : 0.0f;
	State.RainMmH = Look.Values.RainMmH;
	State.WindMs = GetGustWindMs();
	const double ClimateC = Climate != nullptr ? Climate->GetTemperatureC(GetMonth(0.0), FMath::Fmod(TotalHours, WeatherHoursPerDay)) : State.TemperatureC;
	State.TemperatureC = static_cast<float>(ClimateC + Look.Values.OffsetC);
	return State;
}

FVector USLWeatherSubsystem::GetGustWindMs() const
{
	// Zwei Wellen, die nie gemeinsam wiederkehren. Zusammen liegen sie zwischen 0 und 1.
	const double Phase = UE_DOUBLE_TWO_PI * GustClockSec / Settings->GustSec;
	const double Gust01 = 0.5 + 0.25 * (FMath::Sin(Phase) + FMath::Sin(Phase * 0.61803));
	return GetMeanWindMs() * (1.0 + Settings->GustShare01 * Gust01);
}

FVector USLWeatherSubsystem::GetMeanWindMs() const
{
	const double AngleRad = FMath::DegreesToRadians(Look.WindDeg);
	return FVector(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0) * Look.Values.WindMs;
}

void USLWeatherSubsystem::SetFlash(const FVector& Place, double CdPerM2)
{
	FlashPlace = Place;
	FlashCdPerM2 = CdPerM2;
}

void USLWeatherSubsystem::WriteWind() const
{
	const UWorld* const World = GetWorld();
	if (USLMaterialParameterSubsystem* const Materials = World != nullptr ? World->GetSubsystem<USLMaterialParameterSubsystem>() : nullptr)
	{
		Materials->SetWind(GetGustWindMs());
	}
}

void USLWeatherSubsystem::SendChanged() const
{
	if (USLEventBus* const EventBus = USLEventBus::Get(this))
	{
		EventBus->BroadcastStruct(SLTags::Event_Weather_Changed, GetWeather());
	}
}

void USLWeatherSubsystem::AdvanceLightning(double DeltaTime)
{
	constexpr float StormStart01 = 0.5f;
	if (Look.Values.Storm01 < StormStart01)
	{
		return;
	}
	StrikeLeftSec -= DeltaTime;
	if (StrikeLeftSec <= 0.0)
	{
		// Zufall ohne festen Startwert: Blitze gehören nicht in den Spielstand.
		StrikeLeftSec = FMath::FRandRange(Settings->MinStrikeSec, Settings->MaxStrikeSec);
		StrikeLightning(FMath::FRandRange(Settings->MinStrikeKm, Settings->MaxStrikeKm));
	}
}

ASLLightning* USLWeatherSubsystem::StrikeLightning(double DistanceKm)
{
	UWorld* const World = GetWorld();
	if (World == nullptr)
	{
		return nullptr;
	}
	ASLLightning* const Lightning = World->SpawnActor<ASLLightning>();
	if (Lightning != nullptr)
	{
		Lightning->Strike(*Settings, DistanceKm, bReduceFlashes);
	}
	return Lightning;
}

double USLWeatherSubsystem::ReadTotalHours() const
{
	const ISLWorldClock* const Clock = USLServices::Find<ISLWorldClock>(this);
	return Clock->GetGameDay() * WeatherHoursPerDay + Clock->GetGameHour();
}

int32 USLWeatherSubsystem::GetMonth(double HoursAhead) const
{
	const int32 Day = FMath::FloorToInt32((ReadTotalHours() + HoursAhead) / WeatherHoursPerDay);
	return USLSunMath::GetMonth(StartYearDay + Day);
}

void USLWeatherSubsystem::WriteSave(FArchive& Ar)
{
	int32 Seed = Random.GetCurrentSeed();
	int32 StepCount = Forecast.Num();
	Ar << RegionId << Seed << StayLeftSec << bForced << BlendSec << BlendDoneSec << StepCount;
	for (ESLWeather* const Weather : { &Planned, &Current, &Target })
	{
		SerializeByte(Ar, *Weather, ESLWeather::Sandstorm);
	}
	for (FSLWeatherStep& Step : Forecast)
	{
		SerializeByte(Ar, Step.Weather, ESLWeather::Sandstorm);
		Ar << Step.StaySec;
	}
	SerializeLook(Ar, From);
	SerializeLook(Ar, To);
	SerializeLook(Ar, Look);
	Sequence.Serialize(Ar);
}

void USLWeatherSubsystem::ReadSave(FArchive& Ar, int32 Version)
{
	FName SavedRegion;
	int32 Seed = 0;
	double SavedStaySec = 0.0;
	bool bSavedForced = false;
	double SavedBlendSec = 0.0;
	double SavedDoneSec = 0.0;
	int32 StepCount = 0;
	Ar << SavedRegion << Seed << SavedStaySec << bSavedForced << SavedBlendSec << SavedDoneSec << StepCount;
	ESLWeather Weathers[3] = {};
	for (ESLWeather& Weather : Weathers)
	{
		SerializeByte(Ar, Weather, ESLWeather::Sandstorm);
	}
	TArray<FSLWeatherStep> Steps;
	const bool bCountOk = StepCount >= 0 && StepCount <= ForecastCount;
	for (int32 Index = 0; bCountOk && Index < StepCount; ++Index)
	{
		FSLWeatherStep& Step = Steps.AddDefaulted_GetRef();
		SerializeByte(Ar, Step.Weather, ESLWeather::Sandstorm);
		Ar << Step.StaySec;
	}
	FSLWeatherLook Looks[3];
	for (FSLWeatherLook& Saved : Looks)
	{
		SerializeLook(Ar, Saved);
	}
	FSLWeatherSequence SavedSequence = Sequence;
	SavedSequence.Serialize(Ar);
	const bool bTimesOk = FMath::IsFinite(SavedStaySec) && SavedBlendSec >= 0.0 && SavedDoneSec >= 0.0 && SavedDoneSec <= SavedBlendSec;
	if (!ensureMsgf(!Ar.IsError() && bCountOk && bTimesOk, TEXT("Ungueltiges Wetter im Spielstand, das jetzige bleibt")))
	{
		return;
	}

	RegionId = SavedRegion;
	Climate = Settings->FindClimate(RegionId);
	Random.Initialize(Seed);
	StayLeftSec = SavedStaySec;
	bForced = bSavedForced;
	BlendSec = SavedBlendSec;
	BlendDoneSec = SavedDoneSec;
	Planned = Weathers[0];
	Current = Weathers[1];
	Target = Weathers[2];
	Forecast = MoveTemp(Steps);
	From = Looks[0];
	To = Looks[1];
	Look = Looks[2];
	Sequence = SavedSequence;
	++LookVersion;
	LastTotalHours = ReadTotalHours();
	SendChanged();
}
