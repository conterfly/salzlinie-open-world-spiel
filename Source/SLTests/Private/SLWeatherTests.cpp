// Tests für Modul 023 (Wetter) ohne Grafikkarte. Start über Tools/Test.ps1 -Filter SL.Render.023
// GpuCost steht in SLWeatherGpuTests.cpp und braucht einen eigenen Lauf.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/World.h"
#include "Interfaces/SLWeather.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "Save/SLSaveData.h"
#include "Save/SLSaveSubsystem.h"
#include "SLClimateDef.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLFallComponent.h"
#include "SLFogMath.h"
#include "SLGameplayTags.h"
#include "SLLightning.h"
#include "SLMeasure.h"
#include "SLMeasureLog.h"
#include "SLServices.h"
#include "SLSkyRig.h"
#include "SLTestGame.h"
#include "SLWeatherDef.h"
#include "SLWeatherSettings.h"
#include "SLWeatherSubsystem.h"
#include "SLWorldClockSubsystem.h"

namespace SLWeatherTests
{
	const TCHAR* const MeasureFolder = TEXT("023_Wetter");

	/** Bildrate aus Master 5. */
	constexpr double FrameSec = 1.0 / 60.0;

	/** Ein Spiel mit laufendem Wetter und den echten Assets. */
	struct FWeatherWorld
	{
		explicit FWeatherWorld(FAutomationTestBase& Test)
		{
			if (USLWeatherSubsystem::LoadSettings().Weathers.Num() != USLWeatherSettings::WeatherCount)
			{
				Test.AddError(TEXT("DA_WeatherSettings fehlt oder ist leer. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
				return;
			}
			Weather = Game.GetWorld()->GetSubsystem<USLWeatherSubsystem>();
			if (Test.TestNotNull(TEXT("USLWeatherSubsystem"), Weather))
			{
				// Die leere Testwelt startet kein Spiel, deshalb von Hand.
				Weather->OnWorldBeginPlay(*Game.GetWorld());
			}
		}

		void Advance(double Seconds, double StepSec = FrameSec) const
		{
			for (int32 Left = FMath::CeilToInt32(Seconds / StepSec); Left > 0; --Left)
			{
				Weather->Tick(static_cast<float>(StepSec));
			}
		}

		FSLTestGame Game;
		USLWeatherSubsystem* Weather = nullptr;
	};

	FString GetName(ESLWeather Weather)
	{
		return StaticEnum<ESLWeather>()->GetNameStringByValue(static_cast<int64>(Weather));
	}

	/** Zählt Ereignisse mit, solange es lebt. */
	struct FListener
	{
		FListener(UObject* Owner, FGameplayTag Tag, TFunction<void(const FInstancedStruct&)> Handle)
			: Bus(USLEventBus::Get(Owner))
		{
			Handles.Add(Bus->Subscribe(Tag, FSLEventDelegate::CreateWeakLambda(Owner, [Call = MoveTemp(Handle)](FGameplayTag, const FInstancedStruct& Payload)
			{
				Call(Payload);
			})));
		}

		~FListener()
		{
			Bus->Unsubscribe(Handles[0]);
		}

		USLEventBus* Bus;
		TArray<FSLEventHandle> Handles;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWeatherTransitionTimeTest, "SL.Render.023.TransitionTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLWeatherTransitionTimeTest::RunTest(const FString& Parameters)
{
	using namespace SLWeatherTests;

	const FWeatherWorld World(*this);
	if (World.Weather == nullptr)
	{
		return false;
	}
	const USLWeatherSettings& Settings = USLWeatherSubsystem::LoadSettings();
	const FSLWeatherSequence& Sequence = World.Weather->GetSequence();
	double ShortestSec = UE_DOUBLE_BIG_NUMBER;
	double LongestSec = 0.0;
	for (int32 From = 0; From < FSLWeatherSequence::Count; ++From)
	{
		for (int32 To = 0; To < FSLWeatherSequence::Count; ++To)
		{
			if (From != To)
			{
				const double Seconds = Sequence.GetBlendSec(static_cast<ESLWeather>(From), static_cast<ESLWeather>(To));
				ShortestSec = FMath::Min(ShortestSec, Seconds);
				LongestSec = FMath::Max(LongestSec, Seconds);
			}
		}
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("TransitionTime"));
	Log.AddRange(TEXT("Kuerzester Wechsel"), ShortestSec, TEXT("s"), 120.0, 300.0);
	Log.AddRange(TEXT("Laengster Wechsel"), LongestSec, TEXT("s"), 120.0, 300.0);

	// Jetzt in echt: Drei Ereignisse je Wechsel, die Dauer stimmt, und danach bleibt das Wetter lange genug.
	struct FSent
	{
		FSLWeatherState State;
		double AtSec = 0.0;
	};
	TArray<FSent> Sent;
	double Now = 0.0;
	const FListener Listener(World.Weather, SLTags::Event_Weather_Changed, [&Sent, &Now](const FInstancedStruct& Payload) { Sent.Add({ Payload.Get<FSLWeatherState>(), Now }); });
	constexpr double StepSec = 0.1;
	constexpr double WatchSec = 4.0 * 3600.0;
	double LastEndSec = 0.0;
	double ShortestHoldSec = UE_DOUBLE_BIG_NUMBER;
	int32 ChangeCount = 0;
	double LargestJump = 0.0;
	double LastSightLog = FMath::Loge(static_cast<double>(World.Weather->GetLook().Values.SightM));
	while (Now < WatchSec)
	{
		Now += StepSec;
		World.Weather->Tick(static_cast<float>(StepSec));
		const double SightLog = FMath::Loge(static_cast<double>(World.Weather->GetLook().Values.SightM));
		LargestJump = FMath::Max(LargestJump, FMath::Abs(SightLog - LastSightLog));
		LastSightLog = SightLog;
	}
	for (int32 Index = 0; Index + 2 < Sent.Num(); Index += 3)
	{
		const FSent& Start = Sent[Index];
		const FSent& Half = Sent[Index + 1];
		const FSent& End = Sent[Index + 2];
		const FString What = GetName(Start.State.Current) + TEXT(" nach ") + GetName(Start.State.Target);
		TestEqual(*(What + TEXT(": Alpha am Anfang")), Start.State.Alpha, 0.0f);
		TestEqual(*(What + TEXT(": Alpha in der Mitte")), Half.State.Alpha, 0.5f, 0.01f);
		TestTrue(*(What + TEXT(": am Ende ist das Ziel da")), End.State.Current == Start.State.Target);
		TestEqual(*(What + TEXT(": Dauer in s")), End.AtSec - Start.AtSec, Sequence.GetBlendSec(Start.State.Current, Start.State.Target), 2.0 * StepSec);
		ShortestHoldSec = FMath::Min(ShortestHoldSec, Start.AtSec - LastEndSec);
		LastEndSec = End.AtSec;
		++ChangeCount;
	}
	TestTrue(*FString::Printf(TEXT("%d Wechsel in vier Stunden, mindestens 8"), ChangeCount), ChangeCount >= 8);
	constexpr double MinHoldSec = 360.0;
	Log.AddRange(TEXT("Kuerzeste Zeit ohne Wechsel"), ShortestHoldSec, TEXT("s"), MinHoldSec, 7200.0);
	// 6,2 natürliche Logarithmen in mindestens 120 s
	Log.AddRange(TEXT("Groesster Sprung der Sicht in 0,1 s"), 100.0 * (FMath::Exp(LargestJump) - 1.0), TEXT("%"), 0.0, 0.6);
	TestEqual(TEXT("Zahl der Vorhersagen"), World.Weather->GetForecast().Num(), USLWeatherSubsystem::ForecastCount);

	constexpr int32 TickCount = 200;
	constexpr double MaxTickMs = 0.05;
	const FSLMeasure TickMs = FSLMeasure::TimeMs([&World]() { World.Weather->Tick(static_cast<float>(FrameSec)); }, TickCount);
	Log.AddRange(TEXT("Steuerung je Bild"), TickMs.Mean, TEXT("ms"), 0.0, MaxTickMs);
	TestEqual(TEXT("Boeen in Prozent"), 100.0 * Settings.GustShare01, 40.0, 0.01);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWeatherClimateShareTest, "SL.Render.023.ClimateShare",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLWeatherClimateShareTest::RunTest(const FString& Parameters)
{
	using namespace SLWeatherTests;

	const FWeatherWorld World(*this);
	USLWorldClockSubsystem* const Clock = World.Game.GetWorld()->GetSubsystem<USLWorldClockSubsystem>();
	if (World.Weather == nullptr || !TestNotNull(TEXT("USLWorldClockSubsystem"), Clock))
	{
		return false;
	}
	Clock->OnWorldBeginPlay(*World.Game.GetWorld());

	// 1.000 Spieltage in Schritten von einer Spielstunde. Die Uhr springt, das Wetter muss nachkommen.
	constexpr int32 HourCount = 24000;
	int32 Hours[FSLWeatherSequence::Count] = {};
	World.Weather->Tick(static_cast<float>(FrameSec));
	for (int32 Hour = 0; Hour < HourCount; ++Hour)
	{
		Clock->AdvanceHours(1.0);
		World.Weather->Tick(static_cast<float>(FrameSec));
		++Hours[static_cast<int32>(World.Weather->GetWeather().Target)];
	}
	const auto GetPct = [&Hours](ESLWeather Weather) { return 100.0 * Hours[static_cast<int32>(Weather)] / HourCount; };
	for (int32 Index = 0; Index < FSLWeatherSequence::Count; ++Index)
	{
		AddInfo(FString::Printf(TEXT("%s %.1f %%"), *GetName(static_cast<ESLWeather>(Index)), GetPct(static_cast<ESLWeather>(Index))));
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("ClimateShare"));
	constexpr double WetPct = 18.0;
	constexpr double TolerancePct = 1.5;
	Log.AddRange(TEXT("Regen und Gewitter an der Kueste"), GetPct(ESLWeather::Rain) + GetPct(ESLWeather::Thunderstorm), TEXT("%"), WetPct - TolerancePct, WetPct + TolerancePct);
	TestEqual(TEXT("Stunden mit Sandsturm am Meer"), Hours[static_cast<int32>(ESLWeather::Sandstorm)], 0);

	// Jahresmittel aller vier Klimatabellen, jeder Tag zählt gleich.
	constexpr int32 MonthDays[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	constexpr double DaysPerYear = 365.0;
	const auto GetWetPct = [](const FSLClimateMonth& Month) { return static_cast<double>(Month.RainPct) + Month.ThunderstormPct; };
	const USLWeatherSettings& Settings = USLWeatherSubsystem::LoadSettings();
	TestEqual(TEXT("Zahl der Klimatabellen"), Settings.Climates.Num(), 4);
	for (const USLClimateDef* const Climate : Settings.Climates)
	{
		if (!TestTrue(TEXT("Klima mit 12 Monaten"), Climate != nullptr && Climate->Months.Num() == USLClimateDef::MonthCount))
		{
			return false;
		}
		double YearPct = 0.0;
		double WettestPct = 0.0;
		for (int32 Month = 0; Month < USLClimateDef::MonthCount; ++Month)
		{
			const double MonthPct = GetWetPct(Climate->Months[Month]);
			YearPct += MonthPct * MonthDays[Month] / DaysPerYear;
			WettestPct = FMath::Max(WettestPct, MonthPct);
		}
		AddInfo(FString::Printf(TEXT("%s: %.1f %% Regenzeit im Jahr, nassester Monat %.1f %%"), *Climate->Id.ToString(), YearPct, WettestPct));
		constexpr double TablePct = 0.2;
		if (Climate->Id == TEXT("Climate.Desert"))
		{
			TestTrue(TEXT("Wueste hat in jedem Monat hoechstens 3 % Regenzeit"), WettestPct <= 3.0);
		}
		else if (Climate->Id != TEXT("Climate.Mountain"))
		{
			TestEqual(*(Climate->Id.ToString() + TEXT(": Regenzeit im Jahr")), YearPct, Climate->Id == TEXT("Climate.Swamp") ? 30.0 : WetPct, TablePct);
		}
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWeatherThunderDelayTest, "SL.Render.023.ThunderDelay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLWeatherThunderDelayTest::RunTest(const FString& Parameters)
{
	using namespace SLWeatherTests;

	const FWeatherWorld World(*this);
	if (World.Weather == nullptr)
	{
		return false;
	}
	constexpr double DistanceKm = 2.0;
	int32 ThunderCount = 0;
	double PayloadKm = 0.0;
	const FListener Listener(World.Weather, SLTags::Event_Weather_Thunder, [&ThunderCount, &PayloadKm](const FInstancedStruct& Payload)
	{
		++ThunderCount;
		PayloadKm = Payload.Get<FSLThunderPayload>().DistanceKm;
	});

	ASLLightning* const Lightning = World.Weather->StrikeLightning(DistanceKm);
	if (!TestNotNull(TEXT("Blitz"), Lightning))
	{
		return false;
	}
	Lightning->DispatchBeginPlay();
	const USLWeatherSettings& Settings = USLWeatherSubsystem::LoadSettings();
	TestEqual(TEXT("Entfernung zur Kamera in km"), Lightning->GetActorLocation().Size2D() / 100000.0, DistanceKm, 0.001);
	TestTrue(TEXT("3 bis 5 Lichtimpulse"), Lightning->GetPulseCount() >= ASLLightning::MinPulseCount && Lightning->GetPulseCount() <= ASLLightning::MaxPulseCount);
	TestEqual(TEXT("Dauer aller Impulse in s"), Lightning->GetFlashSec(), 0.4, 0.001);
	TestEqual(TEXT("Glut in der Wolke in cd/m2"), World.Weather->GetFlashCdPerM2(), static_cast<double>(Settings.CloudGlowCdPerM2), 1.0);

	double NowSec = 0.0;
	double DarkSec = 0.0;
	while (ThunderCount == 0 && NowSec < 20.0)
	{
		NowSec += FrameSec;
		Lightning->Tick(static_cast<float>(FrameSec));
		DarkSec = World.Weather->GetFlashCdPerM2() > 0.0 ? NowSec : DarkSec;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("ThunderDelay"));
	Log.AddRange(TEXT("Donner nach dem Blitz in 2 km"), NowSec, TEXT("s"), 5.7, 5.9);
	Log.AddRange(TEXT("Letztes Licht nach dem Einschlag"), DarkSec, TEXT("s"), 0.3, 0.42);
	TestEqual(TEXT("Genau ein Donner"), ThunderCount, 1);
	TestEqual(TEXT("Entfernung im Ereignis"), PayloadKm, DistanceKm, 0.001);
	TestTrue(TEXT("Der Blitz raeumt sich selbst weg"), Lightning->IsActorBeingDestroyed());

	// Schalter für lichtempfindliche Spieler: Das Bild darf nicht flackern.
	World.Weather->SetReduceFlashes(true);
	const ASLLightning* const Soft = World.Weather->StrikeLightning(DistanceKm);
	if (!TestNotNull(TEXT("Sanfter Blitz"), Soft))
	{
		return false;
	}
	double LargestStep01 = 0.0;
	int32 TurnCount = 0;
	double LastStep01 = 0.0;
	for (double Seconds = FrameSec; Seconds < Soft->GetFlashSec() + FrameSec; Seconds += FrameSec)
	{
		const double Step01 = Soft->GetBrightness01(Seconds) - Soft->GetBrightness01(Seconds - FrameSec);
		LargestStep01 = FMath::Max(LargestStep01, FMath::Abs(Step01));
		TurnCount += Step01 * LastStep01 < 0.0 ? 1 : 0;
		LastStep01 = Step01;
	}
	Log.AddRange(TEXT("Sanfter Blitz, groesste Aenderung je Bild"), 100.0 * LargestStep01, TEXT("%"), 0.0, 1.0);
	TestEqual(TEXT("Sanfter Blitz wird genau einmal heller und dunkler"), TurnCount, 1);
	TestEqual(TEXT("Sanfter Blitz hat keine Impulse"), Soft->GetPulseCount(), 0);

	// Im Gewitter kommen Blitze von selbst, alle 8 bis 40 s.
	World.Weather->RequestWeather(ESLWeather::Thunderstorm, 0.0f);
	World.Weather->SetFlash(FVector::ZeroVector, 0.0);
	int32 StrikeCount = 0;
	constexpr double StormSec = 600.0;
	constexpr double StepSec = 0.1;
	for (double Seconds = 0.0; Seconds < StormSec; Seconds += StepSec)
	{
		World.Weather->Tick(static_cast<float>(StepSec));
		if (World.Weather->GetFlashPlace() != FVector::ZeroVector)
		{
			++StrikeCount;
			World.Weather->SetFlash(FVector::ZeroVector, 0.0);
		}
	}
	Log.AddRange(TEXT("Blitze in 10 min Gewitter"), StrikeCount, TEXT("Blitze"), StormSec / 40.0, StormSec / 8.0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWeatherMissionOverrideTest, "SL.Render.023.MissionOverride",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLWeatherMissionOverrideTest::RunTest(const FString& Parameters)
{
	using namespace SLWeatherTests;

	const FWeatherWorld World(*this);
	if (World.Weather == nullptr)
	{
		return false;
	}
	ISLWeather* const Service = USLServices::Find<ISLWeather>(World.Weather);
	if (!TestTrue(TEXT("USLWeatherSubsystem ist als ISLWeather angemeldet"), Service == static_cast<ISLWeather*>(World.Weather)))
	{
		return false;
	}
	const ESLWeather Before = Service->GetWeather().Target;

	// Größte Änderung von einem Bild zum nächsten, je Wert im Verhältnis zu seinem ganzen Bereich.
	const auto GetChange = [](const FSLWeatherLook& A, const FSLWeatherLook& B)
	{
		const double Sky = FMath::Abs(A.Sky.Coverage01 - B.Sky.Coverage01);
		const double Rain = FMath::Abs(A.Values.RainMmH - B.Values.RainMmH) / 25.0;
		const double Wind = FMath::Abs(A.Values.WindMs - B.Values.WindMs) / 25.0;
		const double Sight = FMath::Abs(FMath::Loge(static_cast<double>(A.Values.SightM) / B.Values.SightM)) / 6.2;
		return FMath::Max(FMath::Max(Sky, Rain), FMath::Max(Wind, Sight));
	};
	double LargestChange = 0.0;
	const auto Watch = [&World, &LargestChange, &GetChange](double Seconds)
	{
		for (int32 Left = FMath::CeilToInt32(Seconds / FrameSec); Left > 0; --Left)
		{
			const FSLWeatherLook Last = World.Weather->GetLook();
			World.Weather->Tick(static_cast<float>(FrameSec));
			LargestChange = FMath::Max(LargestChange, GetChange(Last, World.Weather->GetLook()));
		}
	};

	// Eine Mission will Gewitter in 60 s. Nach der Hälfte überlegt sie es sich anders und will einen
	// Sandsturm. Den gibt es an der Küste von selbst nie, so ist die Rückkehr eindeutig zu erkennen.
	constexpr float RequestSec = 60.0f;
	Service->RequestWeather(ESLWeather::Thunderstorm, RequestSec);
	Watch(0.5 * RequestSec);
	Service->RequestWeather(ESLWeather::Sandstorm, RequestSec);
	Watch(RequestSec + 1.0);
	TestTrue(TEXT("Sandsturm ist da"), Service->GetWeather().Current == ESLWeather::Sandstorm);
	TestEqual(TEXT("Regen im Sandsturm in mm/h"), Service->GetWeather().RainMmH, 0.0f, 0.001f);

	// Die Folge aus dem Klima läuft im Hintergrund weiter, der Wunsch gilt trotzdem.
	World.Advance(5400.0, 1.0);
	TestTrue(TEXT("Sandsturm bleibt, bis die Mission ihn freigibt"), World.Weather->IsForced() && Service->GetWeather().Current == ESLWeather::Sandstorm);

	Service->ReleaseWeather(RequestSec);
	Watch(2.0);
	TestTrue(TEXT("Rueckkehr laeuft"), Service->GetWeather().Alpha > 0.0f && Service->GetWeather().Target != ESLWeather::Sandstorm);
	Watch(RequestSec);
	TestTrue(TEXT("Nach der Rueckkehr gilt wieder das Klima"), !World.Weather->IsForced() && Service->GetWeather().Current != ESLWeather::Sandstorm);

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("MissionOverride"));
	// Gleichmäßig in 60 s wären es 0,028 % je Bild. Ein Sprung wäre hundertmal so groß.
	Log.AddRange(TEXT("Groesste Aenderung je Bild"), 100.0 * LargestChange, TEXT("%"), 0.0, 0.1);
	AddInfo(FString::Printf(TEXT("Vorher %s, danach %s"), *GetName(Before), *GetName(Service->GetWeather().Current)));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWeatherVisibilityTest, "SL.Render.023.Visibility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLWeatherVisibilityTest::RunTest(const FString& Parameters)
{
	using namespace SLWeatherTests;

	const FWeatherWorld World(*this);
	if (World.Weather == nullptr)
	{
		return false;
	}
	ASLSkyRig* const Rig = World.Game.GetWorld()->SpawnActor<ASLSkyRig>();
	if (!TestNotNull(TEXT("SkyRig"), Rig))
	{
		return false;
	}
	Rig->DispatchBeginPlay();
	struct FCase
	{
		ESLWeather Weather;
		double SightM;
		double RainMmH;
		double WindMs;
	};
	// Messwerte aus Modul 023
	const FCase Cases[] =
	{
		{ ESLWeather::Clear, 20000.0, 0.0, 2.0 }, { ESLWeather::Rain, 3000.0, 6.0, 7.0 }, { ESLWeather::Thunderstorm, 2000.0, 25.0, 18.0 },
		{ ESLWeather::Fog, 80.0, 0.0, 1.0 }, { ESLWeather::Sandstorm, 40.0, 0.0, 22.0 }
	};
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Visibility"));
	const UExponentialHeightFogComponent& Fog = Rig->GetHeightFog();
	for (const FCase& Case : Cases)
	{
		World.Weather->RequestWeather(Case.Weather, 0.0f);
		World.Weather->Tick(static_cast<float>(FrameSec));
		Rig->Tick(static_cast<float>(FrameSec));
		const FString Name = GetName(Case.Weather);
		const double ContrastPct = 100.0 * FSLFogMath::GetContrast01(Fog.FogDensity, Fog.FogHeightFalloff, Case.SightM);
		Log.AddRange(FString::Printf(TEXT("%s, Kontrast in %.0f m"), *Name, Case.SightM), ContrastPct, TEXT("%"), 1.5, 2.0);
		const double NearPct = 100.0 * FSLFogMath::GetContrast01(Fog.FogDensity, Fog.FogHeightFalloff, 0.25 * Case.SightM);
		TestTrue(*FString::Printf(TEXT("%s: Auf einem Viertel der Strecke bleiben %.0f %% Kontrast, mindestens 30"), *Name, NearPct), NearPct >= 30.0);
		const FSLWeatherState State = World.Weather->GetWeather();
		TestEqual(*(Name + TEXT(": Regen in mm/h")), static_cast<double>(State.RainMmH), Case.RainMmH, 0.01);
		TestEqual(*(Name + TEXT(": mittlerer Wind in m/s")), World.Weather->GetMeanWindMs().Size(), Case.WindMs, 0.01);
		TestEqual(*(Name + TEXT(": Tropfen oder Sand in der Luft")), Rig->GetFall().GetVisibleFlag(), Case.RainMmH > 0.0 || Case.Weather == ESLWeather::Sandstorm);
	}
	TestTrue(TEXT("Raeumlicher Nebel ist an"), Fog.bEnableVolumetricFog != 0);

	// Böen: höchstens 40 % mehr als der mittlere Wind, und diese 40 % kommen auch vor.
	double StrongestMs = 0.0;
	double WeakestMs = UE_DOUBLE_BIG_NUMBER;
	for (double Seconds = 0.0; Seconds < 600.0; Seconds += 0.1)
	{
		World.Weather->Tick(0.1f);
		StrongestMs = FMath::Max(StrongestMs, World.Weather->GetGustWindMs().Size());
		WeakestMs = FMath::Min(WeakestMs, World.Weather->GetGustWindMs().Size());
	}
	Log.AddRange(TEXT("Staerkste Boee im Sandsturm"), StrongestMs, TEXT("m/s"), 22.0 * 1.35, 22.0 * 1.4);
	Log.AddRange(TEXT("Schwaechster Wind im Sandsturm"), WeakestMs, TEXT("m/s"), 22.0, 22.0 * 1.05);
	constexpr double RoundingMs = 0.001;
	const FSLFallLook& Rain = USLWeatherSubsystem::LoadSettings().Rain;
	Log.AddRange(TEXT("Langsamster Tropfen"), Rain.SpeedMs * USLFallComponent::MinSpeedShare, TEXT("m/s"), 6.0 - RoundingMs, 9.0 + RoundingMs);
	const double MaxSpeedShare = USLFallComponent::MinSpeedShare + USLFallComponent::SpeedShareStep * (USLFallComponent::SpeedStepCount - 1);
	Log.AddRange(TEXT("Schnellster Tropfen"), Rain.SpeedMs * MaxSpeedShare, TEXT("m/s"), 6.0 - RoundingMs, 9.0 + RoundingMs);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWeatherSaveStateTest, "SL.Render.023.SaveState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLWeatherSaveStateTest::RunTest(const FString& Parameters)
{
	using namespace SLWeatherTests;

	const FWeatherWorld World(*this);
	USLSaveSubsystem* const Save = USLSaveSubsystem::Get(World.Game.GetWorld());
	if (World.Weather == nullptr || !TestNotNull(TEXT("USLSaveSubsystem"), Save))
	{
		return false;
	}
	// Bis mitten in einen Übergang laufen lassen
	constexpr double StepSec = 0.25;
	for (double Seconds = 0.0; Seconds < 7200.0 && World.Weather->GetWeather().Alpha < 0.3f; Seconds += StepSec)
	{
		World.Weather->Tick(static_cast<float>(StepSec));
	}
	const FSLWeatherState Saved = World.Weather->GetWeather();
	const FSLWeatherLook SavedLook = World.Weather->GetLook();
	const double SavedStaySec = World.Weather->GetStayLeftSec();
	const FSLSaveData Data = Save->Capture();
	TestTrue(TEXT("Beim Speichern laeuft ein Uebergang"), Saved.Alpha >= 0.3f && Saved.Alpha < 1.0f);

	const auto Continue = [&World]()
	{
		FString Path;
		ESLWeather Last = World.Weather->GetWeather().Target;
		for (double Seconds = 0.0; Seconds < 7200.0; Seconds += StepSec)
		{
			World.Weather->Tick(static_cast<float>(StepSec));
			const ESLWeather Now = World.Weather->GetWeather().Target;
			if (Now != Last)
			{
				Path += GetName(Now) + FString::Printf(TEXT(" nach %.0f s, "), Seconds);
				Last = Now;
			}
		}
		return Path;
	};
	const FString First = Continue();
	World.Weather->RequestWeather(ESLWeather::Fog, 0.0f);

	if (!TestTrue(TEXT("Stand laesst sich laden"), Save->Apply(Data)))
	{
		return false;
	}
	const FSLWeatherState Loaded = World.Weather->GetWeather();
	TestTrue(TEXT("Wetter nach dem Laden"), Loaded.Current == Saved.Current && Loaded.Target == Saved.Target);
	TestEqual(TEXT("Alpha nach dem Laden"), Loaded.Alpha, Saved.Alpha, 1.0e-6f);
	TestEqual(TEXT("Regen nach dem Laden"), Loaded.RainMmH, Saved.RainMmH, 1.0e-6f);
	TestEqual(TEXT("Sicht nach dem Laden"), World.Weather->GetLook().Values.SightM, SavedLook.Values.SightM, 1.0e-3f);
	TestEqual(TEXT("Wolken nach dem Laden"), World.Weather->GetLook().Sky.Coverage01, SavedLook.Sky.Coverage01, 1.0e-6f);
	TestEqual(TEXT("Zeit bis zum naechsten Wechsel"), World.Weather->GetStayLeftSec(), SavedStaySec, 1.0e-6);
	TestFalse(TEXT("Wunsch von nach dem Speichern ist weg"), World.Weather->IsForced());
	TestEqual(TEXT("Zwei Stunden nach dem Laden kommt dasselbe Wetter wie ohne Laden"), Continue(), First);
	AddInfo(First);
	return !HasAnyErrors();
}

#endif
