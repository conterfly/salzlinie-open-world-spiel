// Tests für Modul 030 (Grafikeinstellungen) ohne Grafikkarte. Start über Tools/Test.ps1 -Filter SL.Render.030
// TargetFps und DynResReact stehen in SLGraphicsGpuTests.cpp und brauchen einen eigenen Lauf.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Engine.h"
#include "Graphics/SLQualityPresets.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "SLBenchmark.h"
#include "SLBenchmarkPicker.h"
#include "SLDynamicResPolicy.h"
#include "SLMeasureLog.h"
#include "SLTestGraphicsSettings.h"
#include "SLTestGame.h"

namespace SLGraphicsTests
{
	const TCHAR* const MeasureFolder = TEXT("030_Grafikeinstellungen");

	/** 2560 x 1440 */
	constexpr double TargetPixelCount = 2560.0 * 1440.0;

	/** Lädt den Katalog. nullptr mit Testfehler, wenn das Asset fehlt. */
	const USLQualityPresets* LoadCatalog(FAutomationTestBase& Test)
	{
		const USLQualityPresets& Presets = GetDefault<USLTestGraphicsSettings>()->GetCatalog();
		if (Presets.Options.IsEmpty())
		{
			Test.AddError(TEXT("DA_QualityPresets fehlt oder ist leer. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
			return nullptr;
		}
		return &Presets;
	}

	void TestPreset(FAutomationTestBase& Test, const TCHAR* What, ESLGraphicsPreset Actual, ESLGraphicsPreset Expected)
	{
		Test.TestEqual(What, static_cast<int32>(Actual), static_cast<int32>(Expected));
	}

	void TestSize(FAutomationTestBase& Test, const TCHAR* What, const FIntPoint& Actual, const FIntPoint& Expected)
	{
		Test.TestEqual(What, Actual.ToString(), Expected.ToString());
	}

	/** Die Datei der Einstellungen wird neu gelesen, wie bei einem Neustart. */
	USLTestGraphicsSettings* Restart()
	{
		GConfig->Flush(/*bRemoveFromCache*/ true, GGameUserSettingsIni);
		return FSLTestGraphicsFile::MakeSettings();
	}

	/** Vergleicht jede Variable der Auswahl mit der Engine. Meldet Abweichungen und liefert ihre Zahl. */
	int32 CountWrongVariables(FAutomationTestBase& Test, const USLGraphicsSettings& Settings)
	{
		int32 WrongCount = 0;
		for (const FSLGraphicsOption& Option : Settings.GetCatalog().Options)
		{
			const FSLGraphicsStep* const Step = Settings.GetCatalog().FindStep(Option.Id, Settings.GetStep(Option.Id));
			for (const FString& Variable : Step != nullptr ? Step->Variables : TArray<FString>())
			{
				FString Name;
				FString Value;
				bool bRestart = false;
				FSLGraphicsStep::SplitVariable(Variable, Name, Value, bRestart);
				const IConsoleVariable* const Found = IConsoleManager::Get().FindConsoleVariable(*Name);
				const bool bRight = Found != nullptr && (bRestart || FMath::IsNearlyEqual(Found->GetFloat(), FCString::Atof(*Value), 0.001f));
				if (!bRight)
				{
					Test.AddError(FString::Printf(TEXT("%s: soll %s, ist %s"), *Option.Id.ToString(), *Variable, Found != nullptr ? *Found->GetString() : TEXT("unbekannt")));
					++WrongCount;
				}
			}
		}
		return WrongCount;
	}

	/** Ein Rechner für die Probe: Tempo, Eigenheiten je Stufe und Szene, Messfehler. */
	struct FTestCard
	{
		explicit FTestCard(FRandomStream& InRandom)
			: Random(InRandom)
		{
		}

		/** Normalverteilt um 0. */
		double MakeNoise(double Spread) const
		{
			return Spread * FMath::Sqrt(-2.0 * FMath::Loge(FMath::Max(static_cast<double>(Random.GetFraction()), 1.0e-9))) * FMath::Cos(UE_DOUBLE_TWO_PI * Random.GetFraction());
		}

		FRandomStream& Random;
		TArray<double> TimeMs;
		TArray<double> SceneFactors;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLGraphicsPresetTest, "SL.Render.030.PresetApply",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLGraphicsPresetTest::RunTest(const FString& Parameters)
{
	using namespace SLGraphicsTests;
	const USLQualityPresets* const Presets = LoadCatalog(*this);
	if (Presets == nullptr)
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("PresetApply"));
	Log.AddTarget(TEXT("Optionen"), Presets->Options.Num(), TEXT(""), USLQualityPresets::OptionCount, 0.0);
	int32 RestartCount = 0;
	for (const FSLGraphicsOption& Option : Presets->Options)
	{
		RestartCount += Presets->NeedsRestart(Option.Id) ? 1 : 0;
	}
	Log.AddRange(TEXT("Optionen mit Neustart"), RestartCount, TEXT(""), 0.0, USLQualityPresets::MaxRestartCount);

	const FSLTestGraphicsFile File;
	USLTestGraphicsSettings* const Settings = FSLTestGraphicsFile::MakeSettings();
	TestPreset(*this, TEXT("Erster Start steht auf Hoch"), Settings->GetPreset(), ESLGraphicsPreset::High);
	double LastGpuMs = 0.0;
	for (int32 Index = 0; Index < USLQualityPresets::PresetCount; ++Index)
	{
		const ESLGraphicsPreset Preset = static_cast<ESLGraphicsPreset>(Index);
		Settings->SetPreset(Preset);
		const double StartSec = FPlatformTime::Seconds();
		Settings->ApplyChanges();
		Log.AddRange(FString::Printf(TEXT("Stufe %d angewendet"), Index), FPlatformTime::Seconds() - StartSec, TEXT("s"), 0.0, 2.0);
		TestPreset(*this, TEXT("Stufe erkannt"), Settings->GetPreset(), Preset);
		TestEqual(TEXT("Falsche Variablen"), CountWrongVariables(*this, *Settings), 0);
		TestTrue(TEXT("Jede Stufe kostet mehr als die davor"), Settings->GetPlannedGpuMs() > LastGpuMs);
		LastGpuMs = Settings->GetPlannedGpuMs();
	}

	TestTrue(TEXT("Einzelne Option"), Settings->SetStep(TEXT("Shadows"), TEXT("Low")));
	TestPreset(*this, TEXT("Danach Eigene"), Settings->GetPreset(), ESLGraphicsPreset::Custom);
	AddExpectedError(TEXT("hat keine Stufe"), EAutomationExpectedErrorFlags::Contains, 2);
	TestFalse(TEXT("Unbekannte Stufe"), Settings->SetStep(TEXT("Shadows"), TEXT("Extreme")));
	TestFalse(TEXT("Unbekannte Option"), Settings->SetStep(TEXT("Magic"), TEXT("Low")));

	// Kosten auf dem Zielsystem
	USLQualityPresets::FChoices Choices;
	Presets->Repair(Choices);
	Log.AddRange(TEXT("Hoch, erwartete GPU-Zeit"), Presets->GetGpuMs(Choices, TargetPixelCount), TEXT("ms"), 14.0, Presets->TargetGpuMs + 0.01);
	Log.AddRange(TEXT("Hoch, geplanter Speicher"), Presets->GetMemoryMB(Choices, TargetPixelCount), TEXT("MB"), 6000.0, 10240.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLGraphicsRevertTest, "SL.Render.030.ResolutionRevert",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLGraphicsRevertTest::RunTest(const FString& Parameters)
{
	using namespace SLGraphicsTests;
	if (LoadCatalog(*this) == nullptr)
	{
		return false;
	}
	const FSLTestGraphicsFile File;
	USLTestGraphicsSettings* const Settings = FSLTestGraphicsFile::MakeSettings();
	const FIntPoint OldSize(1920, 1080);
	const FIntPoint NewSize(1280, 720);
	Settings->SetFullscreenMode(EWindowMode::Windowed);
	Settings->SetScreenResolution(OldSize);
	Settings->KeepVideoMode();

	Settings->SetScreenResolution(NewSize);
	Settings->ApplyChanges();
	TestTrue(TEXT("Neue Aufloesung ging an das Fenster"), !Settings->SentSizes.IsEmpty() && Settings->SentSizes.Last() == NewSize);
	TestTrue(TEXT("Rueckfrage laeuft"), Settings->GetRevertSecondsLeft() > 14.9f);
	TestSize(*this, TEXT("Datei behaelt bis dahin die alte"), Restart()->GetScreenResolution(), OldSize);

	// Die Engine bestätigt nach jedem neuen Fenster von selbst. Das darf die Rückfrage nicht beenden.
	Settings->ConfirmVideoMode();
	Settings->AdvanceRevert(14.5f);
	TestSize(*this, TEXT("Nach 14,5 s noch neu"), Settings->GetScreenResolution(), NewSize);
	Settings->AdvanceRevert(0.6f);
	TestSize(*this, TEXT("Nach 15 s wieder alt"), Settings->GetScreenResolution(), OldSize);
	TestSize(*this, TEXT("Alte ging an das Fenster"), Settings->SentSizes.Last(), OldSize);
	TestEqual(TEXT("Rueckfrage beendet"), Settings->GetRevertSecondsLeft(), 0.0f);

	Settings->SetScreenResolution(NewSize);
	Settings->ApplyChanges();
	Settings->KeepVideoMode();
	Settings->AdvanceRevert(20.0f);
	TestSize(*this, TEXT("Bestaetigt bleibt"), Settings->GetScreenResolution(), NewSize);
	TestSize(*this, TEXT("Und steht in der Datei"), Restart()->GetScreenResolution(), NewSize);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLGraphicsPersistTest, "SL.Render.030.PersistSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLGraphicsPersistTest::RunTest(const FString& Parameters)
{
	using namespace SLGraphicsTests;
	const USLQualityPresets* const Presets = LoadCatalog(*this);
	if (Presets == nullptr)
	{
		return false;
	}
	const FSLTestGraphicsFile File;
	USLTestGraphicsSettings* const Settings = FSLTestGraphicsFile::MakeSettings();
	const FIntPoint Size(1600, 900);
	Settings->SetScreenResolution(Size);
	for (const FSLGraphicsOption& Option : Presets->Options)
	{
		const TArray<const FSLGraphicsStep*> Steps = Presets->GetSteps(Option.Id);
		if (Option.Kind != ESLGraphicsKind::Resolution)
		{
			Settings->SetStep(Option.Id, Steps[0]->Step != Option.DefaultStep ? Steps[0]->Step : Steps.Last()->Step);
		}
	}
	Settings->ApplyChanges();
	Settings->KeepVideoMode();

	const USLTestGraphicsSettings* const Loaded = Restart();
	int32 KeptCount = 0;
	for (const FSLGraphicsOption& Option : Presets->Options)
	{
		const bool bKept = Option.Kind == ESLGraphicsKind::Resolution ? Loaded->GetScreenResolution() == Size
			: Loaded->GetStep(Option.Id) == Settings->GetStep(Option.Id) && Loaded->GetStep(Option.Id) != Option.DefaultStep;
		KeptCount += bKept ? 1 : 0;
		TestTrue(FString::Printf(TEXT("%s behalten"), *Option.Id.ToString()), bKept);
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("PersistSettings"));
	Log.AddTarget(TEXT("Nach dem Neustart erhalten"), KeptCount, TEXT(""), USLQualityPresets::OptionCount, 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLGraphicsBadConfigTest, "SL.Render.030.BadConfig",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLGraphicsBadConfigTest::RunTest(const FString& Parameters)
{
	using namespace SLGraphicsTests;
	if (LoadCatalog(*this) == nullptr)
	{
		return false;
	}
	const FSLTestGraphicsFile File;
	const FString Section = USLTestGraphicsSettings::StaticClass()->GetPathName();
	const TCHAR* const BadValues[] =
	{
		TEXT("((\"Shadows\", \"Extreme\"),(\"Magic\", \"High\"),(\"Textures\", \"Low\"))"),
		TEXT("((((\"Shadows\""),
		TEXT("0"),
		TEXT("")
	};
	for (const TCHAR* const Bad : BadValues)
	{
		GConfig->SetString(*Section, TEXT("Choices"), Bad, GGameUserSettingsIni);
		GConfig->SetString(*Section, TEXT("FullscreenMode"), TEXT("99"), GGameUserSettingsIni);
		USLTestGraphicsSettings* const Settings = FSLTestGraphicsFile::MakeSettings();
		TestEqual(*FString::Printf(TEXT("Schatten bei %s"), Bad), Settings->GetStep(TEXT("Shadows")), FName(TEXT("High")));
		TestTrue(TEXT("Anzeigemodus gueltig"), Settings->GetStep(TEXT("WindowMode")) != NAME_None);
		TestFalse(TEXT("Unbekannte Option ist weg"), Settings->GetChoices().Contains(TEXT("Magic")));
		Settings->ApplyNonResolutionSettings();
		TestEqual(TEXT("Falsche Variablen"), CountWrongVariables(*this, *Settings), 0);
	}
	GConfig->SetString(*Section, TEXT("Choices"), BadValues[0], GGameUserSettingsIni);
	TestEqual(TEXT("Gueltige Teile bleiben"), FSLTestGraphicsFile::MakeSettings()->GetStep(TEXT("Textures")), FName(TEXT("Low")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLGraphicsPickTest, "SL.Render.030.BenchmarkPick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLGraphicsPickTest::RunTest(const FString& Parameters)
{
	using namespace SLGraphicsTests;
	const USLQualityPresets* const Presets = LoadCatalog(*this);
	if (Presets == nullptr)
	{
		return false;
	}
	constexpr int32 CardCount = 2000;
	constexpr double SlowestFactor = 3.6;
	constexpr double FastestFactor = 0.35;
	constexpr double PresetSpread = 0.05;
	constexpr double SceneSpread = 0.04;
	constexpr double MeasureSpread = 0.02;

	USLQualityPresets::FChoices Defaults;
	Presets->Repair(Defaults);
	const TArray<int32> Order = FSLBenchmarkPicker::GetSceneOrder(*Presets);
	TestTrue(TEXT("Schwerste Szene zuerst"), !Order.IsEmpty() && Presets->Scenes[Order[0]].LoadFactor == 1.0f);

	FRandomStream Random(30);
	int32 RightCount = 0;
	int32 FarCount = 0;
	for (int32 Index = 0; Index < CardCount; ++Index)
	{
		FTestCard Card(Random);
		const double Speed = FMath::Exp(FMath::Lerp(FMath::Loge(FastestFactor), FMath::Loge(SlowestFactor), static_cast<double>(Random.GetFraction())));
		for (int32 Level = 0; Level < USLQualityPresets::PresetCount; ++Level)
		{
			USLQualityPresets::FChoices Choices = Defaults;
			Presets->SetPreset(static_cast<ESLGraphicsPreset>(Level), Choices);
			Card.TimeMs.Add(Speed * Presets->GetGpuMs(Choices, TargetPixelCount) * FMath::Exp(Card.MakeNoise(PresetSpread)));
		}
		double WorstScene = 0.0;
		for (const FSLBenchmarkScene& Scene : Presets->Scenes)
		{
			Card.SceneFactors.Add(Scene.LoadFactor * FMath::Exp(Card.MakeNoise(SceneSpread)));
			WorstScene = FMath::Max(WorstScene, Card.SceneFactors.Last());
		}
		int32 Truth = 0;
		for (int32 Level = 0; Level < USLQualityPresets::PresetCount; ++Level)
		{
			Truth = Card.TimeMs[Level] * WorstScene <= Presets->TargetPercentileMs ? Level : Truth;
		}

		FSLBenchmarkPicker Picker(*Presets, Defaults, TargetPixelCount);
		ESLGraphicsPreset Tested = ESLGraphicsPreset::High;
		for (const int32 Scene : Order)
		{
			Picker.Add(Tested, Scene, Card.TimeMs[static_cast<int32>(Tested)] * Card.SceneFactors[Scene] * FMath::Exp(Card.MakeNoise(MeasureSpread)));
			Tested = Picker.GetNextPreset();
		}
		const int32 Gap = FMath::Abs(static_cast<int32>(Picker.GetBest()) - Truth);
		RightCount += Gap == 0 ? 1 : 0;
		FarCount += Gap > 1 ? 1 : 0;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("BenchmarkPick"));
	Log.AddRange(TEXT("Richtige Stufe"), 100.0 * RightCount / CardCount, TEXT("%"), 95.0, 100.0);
	Log.AddRange(TEXT("Mehr als eine Stufe daneben"), FarCount, TEXT(""), 0.0, 0.0);
	Log.AddRange(TEXT("Dauer der Einmessung"), (Presets->SceneSec + Presets->SceneWarmUpSec) * Presets->Scenes.Num(), TEXT("s"), 30.0, 45.0);

	TArray<double> Times;
	for (int32 Index = 1; Index <= 200; ++Index)
	{
		Times.Add(201 - Index);
	}
	TestEqual(TEXT("99 von 100 Bildern"), USLBenchmark::GetPercentileMs(Times), 198.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLGraphicsMemoryTest, "SL.Render.030.MemoryFit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLGraphicsMemoryTest::RunTest(const FString& Parameters)
{
	using namespace SLGraphicsTests;
	const USLQualityPresets* const Presets = LoadCatalog(*this);
	if (Presets == nullptr)
	{
		return false;
	}
	USLQualityPresets::FChoices High;
	Presets->Repair(High);
	const double Limit01 = Presets->MaxMemoryPct / 100.0;
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("MemoryFit"));

	USLQualityPresets::FChoices Fitted = High;
	TestEqual(TEXT("12 GB reichen fuer Hoch"), Presets->FitMemory(Fitted, TargetPixelCount, 12288.0 * Limit01), 0);
	const int32 StepCount = Presets->FitMemory(Fitted, TargetPixelCount, 8192.0 * Limit01);
	Log.AddRange(TEXT("8 GB: Schritte zurueck"), StepCount, TEXT(""), 1.0, 5.0);
	Log.AddRange(TEXT("8 GB: geplant"), Presets->GetMemoryMB(Fitted, TargetPixelCount), TEXT("MB"), 4000.0, 8192.0 * Limit01);
	TestEqual(TEXT("Licht bleibt dabei auf Hoch"), Fitted.FindRef(TEXT("Lighting")), FName(TEXT("High")));

	// Reicht auch das Kleinste nicht, hört es trotzdem auf.
	Presets->FitMemory(Fitted, TargetPixelCount, 1000.0);
	TestEqual(TEXT("Alles auf der kleinsten Stufe"), Fitted.FindRef(TEXT("Textures")), FName(TEXT("Low")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLGraphicsDynResSetupTest, "SL.Render.030.DynResSetup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLGraphicsDynResSetupTest::RunTest(const FString& Parameters)
{
	using namespace SLGraphicsTests;
	if (LoadCatalog(*this) == nullptr)
	{
		return false;
	}
	const FSLTestGraphicsFile File;
	USLTestGraphicsSettings* const Settings = FSLTestGraphicsFile::MakeSettings();
	const FSLDynamicResValues Values = USLDynamicResPolicy::MakeValues(*Settings);
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("DynResSetup"));
	Log.AddTarget(TEXT("Groesste Kante"), Values.MaxPct, TEXT("%"), 66.7, 0.01);
	Log.AddTarget(TEXT("Kleinste Kante, Anteil der groessten"), Values.MinPct / Values.MaxPct, TEXT(""), 0.6, 0.01);
	Log.AddTarget(TEXT("Ziel der Grafikkarte"), Values.FrameMs * (1.0 - Values.HeadroomPct / 100.0), TEXT("ms"), 15.5, 0.01);

	USLDynamicResPolicy::Apply(*Settings);
	const IConsoleVariable* const Budget = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DynamicRes.FrameTimeBudget"));
	TestTrue(TEXT("Kommt in der Engine an"), Budget != nullptr && FMath::IsNearlyEqual(Budget->GetFloat(), Values.FrameMs, 0.01f));

	Settings->SetStep(TEXT("FrameLimit"), TEXT("Fps120"));
	Settings->SetStep(TEXT("RenderScale"), TEXT("Native"));
	const FSLDynamicResValues Fast = USLDynamicResPolicy::MakeValues(*Settings);
	Log.AddTarget(TEXT("Zeit je Bild bei 120"), Fast.FrameMs, TEXT("ms"), 8.33, 0.01);
	Log.AddTarget(TEXT("Volle Aufloesung"), Fast.MaxPct, TEXT("%"), 100.0, 0.0);
	return true;
}

#endif
