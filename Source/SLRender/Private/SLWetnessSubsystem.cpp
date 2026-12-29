#include "SLWetnessSubsystem.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/SLEffects.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "Interfaces/SLWeather.h"
#include "Interfaces/SLWorldClock.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "Save/SLSaveSubsystem.h"
#include "SLEventBus.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLMapUpload.h"
#include "SLMaterialParameterSubsystem.h"
#include "SLRenderCsv.h"
#include "SLServices.h"
#include "SLSkyRig.h"
#include "SLWeatherSettings.h"
#include "SLWeatherSubsystem.h"
#include "SLWetnessSettings.h"
#include "SLWetSurfaceQuery.h"
#include "Stats/Stats.h"

namespace
{
#if WITH_SL_DEBUG
	TAutoConsoleVariable<int32> CVarWetnessDebug(
		TEXT("sl.Wetness.Debug"),
		0,
		TEXT("1 zeigt die Naesse rund um die Kamera als Punkte: rot trocken, blau nass, weiss Pfuetze"),
		ECVF_Cheat);
#endif

	/** Strahlen je Bild für die Dachkarte. Nach einem Sprung der Kamera ist sie in drei Sekunden fertig. */
	constexpr int32 RoofTraceCount = 96;

	/** Kante der Karte mit den Reifenspuren. Ein Bildpunkt ist 6 cm, ein Reifen gut drei davon breit. */
	constexpr double TireMapCm = 6400.0;

	/** So oft wird die eigene Nässe von Figuren und Autos nachgerechnet, und so weit um die Kamera. */
	constexpr double MoverStepSec = 0.25;
	constexpr double MoverRangeCm = 3000.0;

	/** Ein kleinerer Unterschied ist nicht zu sehen. */
	constexpr double MoverShowStep01 = 0.01;

	constexpr double SecondsPerMin = 60.0;

	/** Teil des Matsches, der abgeht. WayShare ist der Anteil am Weg, nach dem eine Sohle sauber ist, also nur noch 3 % trägt. */
	double GetLossShare01(double WayShare)
	{
		constexpr double CleanRate = 3.5;
		return 1.0 - FMath::Exp(-CleanRate * WayShare);
	}

	void SetMap(UMaterialParameterCollectionInstance& Params, const TCHAR* Name, const FVector2D& Center, double Third, double SizeCm)
	{
		Params.SetVectorParameterValue(Name, FLinearColor(static_cast<float>(Center.X), static_cast<float>(Center.Y), static_cast<float>(Third), static_cast<float>(SizeCm)));
	}
}

const USLWetnessSettings& USLWetnessSubsystem::LoadSettings()
{
	const TSoftObjectPtr<USLWetnessSettings>& Asset = GetDefault<USLWetnessSubsystem>()->SettingsAsset;
	const USLWetnessSettings* Loaded = nullptr;
	if (!Asset.IsNull() && FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: nur Zahlen und Verweise, geladen während der Ladeanzeige.
		Loaded = Asset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("DA_WetnessSettings fehlt (%s), es gelten die Standardwerte. Tools/CreateAssets.ps1 legt es an"), *Asset.ToString());
		Loaded = GetDefault<USLWetnessSettings>();
	}
	return *Loaded;
}

void USLWetnessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Settings = &LoadSettings();
	Balance = MakeUnique<FSLWaterAccounts>(*Settings);
	Tires = MakeUnique<FSLTrackMap>(TireMapCm, Settings->TireClearSec);
	Query = NewObject<USLWetSurfaceQuery>(this);
	RegisterServices();
}

void USLWetnessSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Je nach Startweg (z. B. PIE) kennt die Welt ihre Spielinstanz in Initialize noch nicht.
	RegisterServices();
	if (USLEventBus* const Bus = USLEventBus::Get(this); Bus != nullptr && !WeatherHandle.IsValid())
	{
		WeatherHandle = Bus->Subscribe(SLTags::Event_Weather_Changed, FSLEventDelegate::CreateUObject(this, &USLWetnessSubsystem::HandleWeatherChanged));
	}
	WriteMaterials();
}

void USLWetnessSubsystem::Deinitialize()
{
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		Bus->Unsubscribe(WeatherHandle);
	}
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->UnregisterWrapper<ISLSurfaceQuery>(Query);
		Services->Unregister<ISLGroundTracks>(this);
	}
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->UnregisterSaveable(*this);
	}
	Super::Deinitialize();
}

bool USLWetnessSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USLWetnessSubsystem::RegisterServices()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->RegisterWrapper<ISLSurfaceQuery>(Query);
		Services->Register<ISLGroundTracks>(this);
	}
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		// Erst Uhr und Wetter, sonst hielte die Bilanz die geladene Zeit für einen Sprung.
		FSLSaveableOptions Options;
		Options.After = { TEXT("WorldClock"), TEXT("Weather") };
		Save->RegisterSaveable(*this, Options);
	}
}

TStatId USLWetnessSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLWetnessSubsystem, STATGROUP_Tickables);
}

void USLWetnessSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* const World = GetWorld();
	const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	if (Player != nullptr)
	{
		FRotator ViewRotation;
		Player->GetPlayerViewPoint(LastView, ViewRotation);
	}
	Update(LastView, DeltaTime);
#if WITH_SL_DEBUG && ENABLE_DRAW_DEBUG
	if (CVarWetnessDebug.GetValueOnGameThread() > 0)
	{
		DrawField();
	}
#endif
}

#if WITH_SL_DEBUG && ENABLE_DRAW_DEBUG
void USLWetnessSubsystem::DrawField() const
{
	constexpr int32 HalfCount = 12;
	constexpr double StepCm = 100.0;
	constexpr double ReachCm = 3000.0;
	const UWorld* const World = GetWorld();
	const ISLSurfaceQuery* const Surfaces = USLServices::Find<ISLSurfaceQuery>(this);
	for (int32 Y = -HalfCount; Y <= HalfCount; ++Y)
	{
		for (int32 X = -HalfCount; X <= HalfCount; ++X)
		{
			const FVector Top = LastView + FVector(X * StepCm, Y * StepCm, 0.0);
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, Top, Top - FVector(0.0, 0.0, ReachCm), ECC_Visibility))
			{
				continue;
			}
			// Dieselbe Abfrage, die auch Reifen benutzen.
			const FSLSurfaceState State = Surfaces->QuerySurface(Hit.ImpactPoint);
			const float Wet01 = State.WetnessPct / 100.0f;
			const FColor Color = State.WaterDepthCm > 0.0f ? FColor::White : FLinearColor(1.0f - Wet01, 0.0f, Wet01).ToFColor(/*bSRGB*/ true);
			constexpr double LiftCm = 2.0;
			constexpr float PointSize = 8.0f;
			DrawDebugPoint(World, Hit.ImpactPoint + FVector(0.0, 0.0, LiftCm), PointSize, Color);
		}
	}
}
#endif

void USLWetnessSubsystem::Update(const FVector& ViewLocation, double DeltaTime)
{
	SL_TIMING_SCOPE(SLRender, Wetness, Gameplay);
	AdvanceWater(DeltaTime);

	Roofs.MoveTo(ViewLocation);
	Puddles.MoveTo(FVector2D(ViewLocation));
	Tires->MoveTo(FVector2D(ViewLocation));
	Prints.MoveTo(FVector2D(ViewLocation));
	Roofs.Trace(*GetWorld(), RoofTraceCount);
	FadePrints(DeltaTime);

	MoverWaitSec += DeltaTime;
	if (MoverWaitSec >= MoverStepSec)
	{
		AdvanceMovers(ViewLocation, MoverWaitSec);
		MoverWaitSec = 0.0;
	}
	WriteMaterials();
}

void USLWetnessSubsystem::TraceAllRoofs()
{
	Roofs.Refresh();
	Roofs.Trace(*GetWorld(), Roofs.GetOpenCount());
}

void USLWetnessSubsystem::AdvanceWater(double DeltaTime)
{
	AirLeftSec -= DeltaTime;
	if (AirLeftSec <= 0.0)
	{
		constexpr double AirStepSec = 1.0;
		AirLeftSec = AirStepSec;
		Air = ReadAir();
	}
	const double RainMmH = USLServices::Find<ISLWeather>(this)->GetWeather().RainMmH;

	const ISLWorldClock* const Clock = USLServices::Find<ISLWorldClock>(this);
	constexpr double GameHoursPerDay = 24.0;
	const double TotalHours = Clock->GetGameDay() * GameHoursPerDay + Clock->GetGameHour();
	const USLWeatherSubsystem* const Weather = GetWorld()->GetSubsystem<USLWeatherSubsystem>();
	const double RainMm = Weather != nullptr ? Weather->GetRainTotalMm() : 0.0;
	const double PassedHours = LastTotalHours >= 0.0 ? FMath::Max(TotalHours - LastTotalHours, 0.0) : 0.0;
	const double FallenMm = LastTotalHours >= 0.0 ? FMath::Max(RainMm - LastRainMm, 0.0) : 0.0;
	LastTotalHours = TotalHours;
	LastRainMm = RainMm;
	Balance->AdvanceSoil(PassedHours, FallenMm, Air.TemperatureC);

	// Springt die Uhr in einem Bild so weit, hat jemand geschlafen oder sl.Time.Set benutzt. Zeitfaktor 60 schafft das nie.
	constexpr double WetClockJumpHours = 1.0;
	if (PassedHours < WetClockJumpHours)
	{
		Balance->Advance(DeltaTime, RainMmH, Air, ToSun);
		return;
	}
	const double SkippedSec = PassedHours * USLWeatherSubsystem::LoadSettings().GameHourSec;
	constexpr double SoakingMm = 1.0;
	if (FallenMm > SoakingMm)
	{
		// Wann genau es in der Zwischenzeit geregnet hat, weiß niemand mehr. Im Mittel war es in der Hälfte.
		Balance->SetWater(1.0, 1.0);
		Balance->Advance(SkippedSec / 2.0, RainMmH, Air, ToSun);
		return;
	}
	Balance->Advance(SkippedSec, RainMmH, Air, ToSun);
}

FSLDryingAir USLWetnessSubsystem::ReadAir()
{
	if (!SkyRig.IsValid())
	{
		if (const TActorIterator<ASLSkyRig> It(GetWorld()); It)
		{
			SkyRig = *It;
		}
	}
	const FSLWeatherState Weather = USLServices::Find<ISLWeather>(this)->GetWeather();
	FSLDryingAir Read;
	Read.TemperatureC = Weather.TemperatureC;
	Read.WindMs = Weather.WindMs.Size2D();
	if (SkyRig.IsValid())
	{
		ToSun = ASLSkyRig::GetDirectionTo(SkyRig->GetSunLight());
	}
	Read.GroundLux = SkyRig.IsValid() ? SkyRig->GetGroundLux() : 0.0;
	return Read;
}

void USLWetnessSubsystem::HandleWeatherChanged(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	// Licht, Wärme und Wind sind jetzt anders, deshalb sofort neu messen.
	AirLeftSec = 0.0;
}

void USLWetnessSubsystem::SetDrought(double Drought01)
{
	// Der Boden bekommt so viel Wasser, wie zu dieser Dürre passt. Sonst wäre sie nach ein paar Tagen wieder weg.
	Balance->SetSoil(Settings->SoilCapacityMm * Settings->DroughtStart01 * (1.0 - Drought01), Drought01);
}

void USLWetnessSubsystem::AddTire(const FSLTireTrack& Track, const FSLSurfaceState& Ground)
{
	// Auf trockener Straße gibt es kein Wasser zu verdrängen.
	if (IsAnythingWet())
	{
		Tires->PressLine(FVector2D(Track.From), FVector2D(Track.To), Track.WidthCm / 2.0, GetNowSec());
	}
	constexpr double CmPerMeter = 100.0;
	const double WayM = FVector::Dist(Track.From, Track.To) / CmPerMeter;
	FSLPrintLook Look = Touch(FSoleKey(FObjectKey(Track.Owner), Track.Wheel), Ground, Track.SinkCm, GetLossShare01(WayM / Settings->MudWayM));
	if (Ground.SoftDepthCm <= 0.0f)
	{
		// Gummi bleibt nur auf trockener Straße kleben, Wasser schmiert.
		constexpr double StickSlip01 = 0.1;
		Look.Rubber01 = FMath::Clamp((Track.Slip01 - StickSlip01) / (1.0 - StickSlip01), 0.0, 1.0) * (1.0 - Ground.WetnessPct / 100.0);
	}
	Prints.StampTire(Track.From, Track.To, Track.WidthCm, Track.RolledCm, Look);
}

void USLWetnessSubsystem::AddFootprint(const FSLFootprint& Print, const FSLSurfaceState& Ground)
{
	if (IsAnythingWet())
	{
		// Ein Schuh ist etwa dreimal so lang wie breit.
		constexpr double FootWidthShare = 0.36;
		const double WidthCm = Print.LengthCm * FootWidthShare;
		const FVector2D Reach = FVector2D(Print.Forward).GetSafeNormal() * (Print.LengthCm - WidthCm) / 2.0;
		Tires->PressLine(FVector2D(Print.Place) - Reach, FVector2D(Print.Place) + Reach, WidthCm / 2.0, GetNowSec());
	}
	Prints.StampFoot(Print.Place, Print.Forward, Print.LengthCm, Print.bLeft,
		Touch(FSoleKey(FObjectKey(Print.Owner), Print.bLeft ? 0 : 1), Ground, Print.SinkCm, GetLossShare01(1.0 / Settings->MudStepCount)));
	USLServices::Find<ISLEffects>(this)->AddStep(Print, Ground);
}

FSLPrintLook USLWetnessSubsystem::Touch(const FSoleKey& Sole, const FSLSurfaceState& Ground, double SinkCm, double LossShare01)
{
	FSLPrintLook Look;
	if (Ground.SoftDepthCm > 0.0f)
	{
		Look.DepthCm = SinkCm;
		// Unter 35 % Feuchte krümelt der Boden, darüber klebt er.
		constexpr double StickyFromPct = 35.0;
		constexpr double StickyFullPct = 85.0;
		const FSLSoilRow* const Soil = Settings->FindSoil(Ground.Type);
		const double Picked01 = Soil != nullptr ? Soil->Sticky01 * FMath::Clamp((Ground.MoisturePct - StickyFromPct) / (StickyFullPct - StickyFromPct), 0.0, 1.0) : 0.0;
		if (Picked01 > 0.0)
		{
			constexpr int32 TidyFromCount = 512;
			if (Soles.Num() >= TidyFromCount && !Soles.Contains(Sole))
			{
				ForgetGoneSoles();
			}
			double& Mud01 = Soles.FindOrAdd(Sole, 0.0);
			Mud01 = FMath::Max(Mud01, Picked01);
		}
		return Look;
	}
	double* const Mud01 = Soles.Find(Sole);
	if (Mud01 == nullptr)
	{
		return Look;
	}
	Look.Mud01 = *Mud01;
	// In einer Pfütze wird die Sohle viel schneller sauber.
	constexpr double WashShare01 = 0.5;
	*Mud01 *= 1.0 - (Ground.WaterDepthCm > 0.0f ? FMath::Max(LossShare01, WashShare01) : LossShare01);
	constexpr double Clean01 = 0.03;
	if (*Mud01 < Clean01)
	{
		Soles.Remove(Sole);
	}
	return Look;
}

void USLWetnessSubsystem::ForgetGoneSoles()
{
	for (auto It = Soles.CreateIterator(); It; ++It)
	{
		if (It.Key().Key.ResolveObjectPtr() == nullptr)
		{
			It.RemoveCurrent();
		}
	}
}

double USLWetnessSubsystem::GetSoleMud01(const UObject& Owner, int32 Part) const
{
	return Soles.FindRef(FSoleKey(FObjectKey(&Owner), Part));
}

void USLWetnessSubsystem::FadePrints(double DeltaTime)
{
	constexpr double WashingMmH = 6.0;
	constexpr double MaxRainShare = 4.0;
	const double Rain = FMath::Min(USLServices::Find<ISLWeather>(this)->GetWeather().RainMmH / WashingMmH, MaxRainShare);
	const double WashedPerSec = Rain / (Settings->PrintRainMin * SecondsPerMin);
	FSLPrintFading Fading;
	Fading.DepthSec = 1.0 / (1.0 / (Settings->PrintMin * SecondsPerMin) + WashedPerSec);
	Fading.MudSec = 1.0 / (1.0 / (Settings->MudMin * SecondsPerMin) + WashedPerSec);
	Fading.RubberSec = Settings->RubberMin * SecondsPerMin;
	Prints.Advance(DeltaTime, Fading);
}

void USLWetnessSubsystem::AddPuddles(const USLPuddleMask& Mask)
{
	Puddles.Add(Mask);
}

void USLWetnessSubsystem::RemovePuddles(const USLPuddleMask& Mask)
{
	Puddles.Remove(Mask);
}

double USLWetnessSubsystem::GetWet01At(const FVector& Location, const FVector& Normal) const
{
	return GetGroundWater(Location, Normal).Wet01;
}

FSLGroundWater USLWetnessSubsystem::GetGroundWater(const FVector& Location, const FVector& Normal) const
{
	const FSLSunExposure Exposure = Roofs.GetExposure(Location, Normal);
	const double Open01 = 1.0 - Roofs.GetShelter01(Location, Normal);
	const double Film01 = 1.0 - Settings->TireClear01 * Tires->GetShare01(FVector2D(Location), GetNowSec());
	FSLGroundWater Water;
	Water.Wet01 = FMath::Min(Balance->GetWet01(Exposure), 1.0) * Open01 * Film01;

	// Am Hang läuft der Regen ab, bevor er einsickert.
	const double Flat01 = FMath::Clamp(Normal.Z, 0.0, 1.0);
	Water.Soil01 = FMath::Clamp(Balance->GetSoilMm(Exposure) / Settings->SoilCapacityMm * Flat01, 0.0, 1.0);

	const double Sun01 = FMath::Clamp((Air.GroundLux - Settings->OvercastLx) / (Settings->SunLx - Settings->OvercastLx), 0.0, 1.0) * Exposure.Dot(FSLSunExposure::FromSun(ToSun));
	// Nasser Boden bleibt kühl, weil das Wasser verdunstet.
	constexpr double WetCooling01 = 0.7;
	Water.TemperatureC = Air.TemperatureC + Settings->SunHeatC * Sun01 * (1.0 - WetCooling01 * Water.Wet01);
	return Water;
}

double USLWetnessSubsystem::GetDepthCmAt(const FVector& Location) const
{
	const double HollowCm = Puddles.GetHollowCm(FVector2D(Location));
	if (HollowCm <= 0.0)
	{
		return 0.0;
	}
	return Balance->GetDepthCm(HollowCm, Roofs.GetExposure(Location, FVector::UpVector)) * (1.0 - Roofs.GetShelter01(Location, FVector::UpVector));
}

void USLWetnessSubsystem::AdvanceMovers(const FVector& ViewLocation, double Seconds)
{
	const FCollisionObjectQueryParams Kinds(ECC_TO_BITFIELD(ECC_Pawn) | ECC_TO_BITFIELD(ECC_Vehicle));
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLWetMovers), /*bTraceComplex*/ false);
	TArray<FOverlapResult> Found;
	GetWorld()->OverlapMultiByObjectType(Found, ViewLocation, FQuat::Identity, Kinds, FCollisionShape::MakeBox(FVector(MoverRangeCm)), Params);

	TArray<FMover> Near;
	for (const FOverlapResult& Overlap : Found)
	{
		AActor* const Actor = Overlap.GetActor();
		if (Actor == nullptr || Near.ContainsByPredicate([Actor](const FMover& Item) { return Item.Actor == Actor; }))
		{
			continue;
		}
		const double Rained01 = GetWet01At(Actor->GetActorLocation(), FVector::UpVector);
		const FMover* const Known = Movers.FindByPredicate([Actor](const FMover& Item) { return Item.Actor == Actor; });
		FMover& Mover = Near.Add_GetRef(Known != nullptr ? *Known : FMover{ Actor, Rained01 });
		// Draußen ist es so nass wie die Straße. Unter Dach tropft es nur langsam ab.
		Mover.Wet01 = FMath::Max(Rained01, Mover.Wet01 - Seconds / (Settings->MoverDryMin * SecondsPerMin));
		if (FMath::Abs(Mover.Wet01 - Mover.ShownWet01) < MoverShowStep01)
		{
			continue;
		}
		Mover.ShownWet01 = Mover.Wet01;
		Actor->ForEachComponent<UPrimitiveComponent>(/*bIncludeFromChildActors*/ false, [&Mover](UPrimitiveComponent* Component)
		{
			USLMaterialParameterSubsystem::SetOwnWetness(*Component, static_cast<float>(Mover.Wet01));
		});
	}
	Movers = MoveTemp(Near);
}

void USLWetnessSubsystem::WriteMaterials()
{
	UMaterialParameterCollectionInstance* const Params = Settings->WorldParams != nullptr ? GetWorld()->GetParameterCollectionInstance(Settings->WorldParams) : nullptr;
	if (Params == nullptr)
	{
		return;
	}
	Params->SetScalarParameterValue(SLWorldParams::Wetness, static_cast<float>(Balance->GetWet01()));
	Params->SetVectorParameterValue(SLWorldParams::WetBySun, Balance->GetWetBySun());
	Params->SetVectorParameterValue(SLWorldParams::FillBySun, Balance->GetFillBySun());
	Params->SetScalarParameterValue(SLWorldParams::Drought, static_cast<float>(Balance->GetDrought01()));
	Params->SetScalarParameterValue(SLWorldParams::TireClear, Settings->TireClear01);
	// Ab 10 mm/h liegen die Tropfenringe so dicht, dass mehr nicht auffällt.
	constexpr double FullRingsMmH = 10.0;
	Params->SetScalarParameterValue(SLWorldParams::RainRings, static_cast<float>(FMath::Clamp(USLServices::Find<ISLWeather>(this)->GetWeather().RainMmH / FullRingsMmH, 0.0, 1.0)));

	SetMap(*Params, SLWorldParams::RoofMap, Roofs.GetMap().GetCenter(), 0.0, Roofs.GetMap().GetSizeCm());
	SetMap(*Params, SLWorldParams::PuddleMap, Puddles.GetMap().GetCenter(), 0.0, Puddles.GetMap().GetSizeCm());
	SetMap(*Params, SLWorldParams::PrintMap, Prints.GetMap().GetCenter(), 0.0, Prints.GetMap().GetSizeCm());
	SetMap(*Params, SLWorldParams::TireMap, Tires->GetMap().GetCenter(), Tires->GetClock(GetNowSec()), Tires->GetMap().GetSizeCm());
	FSLMapUpload::Send(Settings->RoofTexture, Roofs.GetMap(), Roofs.GetMap().TakeChanges());
	FSLMapUpload::Send(Settings->PuddleTexture, Puddles.GetMap(), Puddles.GetMap().TakeChanges());
	FSLMapUpload::Send(Settings->PrintTexture, Prints.GetMap(), Prints.TakeChanges());
	FSLMapUpload::Send(Settings->TireTexture, Tires->GetMap(), Tires->TakeChanges());
}

double USLWetnessSubsystem::GetNowSec() const
{
	const UWorld* const World = GetWorld();
	return World != nullptr ? World->GetTimeSeconds() : 0.0;
}

void USLWetnessSubsystem::WriteSave(FArchive& Ar)
{
	Balance->Serialize(Ar);
}

void USLWetnessSubsystem::ReadSave(FArchive& Ar, int32 Version)
{
	FSLWaterAccounts Saved(*Settings);
	Saved.Serialize(Ar);
	if (!ensureMsgf(!Ar.IsError(), TEXT("Ungueltige Naesse im Spielstand, die jetzige bleibt")))
	{
		return;
	}
	*Balance = Saved;
	// Uhr und Wetter sind schon geladen. Die Zeit bis dahin ist keine vergangene Zeit.
	LastTotalHours = -1.0;
	AirLeftSec = 0.0;
}
