#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Camera/CameraActor.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Graphics/SLGraphicsSettings.h"
#include "Graphics/SLQualityPresets.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/SLWeather.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Perf/SLPerfRoute.h"
#include "Perf/SLPerfRouteActor.h"
#include "SLPostProcessBase.h"
#include "SLProfileCsv.h"
#include "SLServices.h"
#include "SLSkyRig.h"
#include "SLTestConditions.h"
#include "SLWorldClockSubsystem.h"

namespace
{
	constexpr double FileTimeoutSec = 60.0;

	/** Der allererste Start übersetzt alle Shader der Karte. */
	constexpr double CompileTimeoutSec = 1800.0;
}

FSLMeasureFlight::FSLMeasureFlight(FAutomationTestBase& InTest, FPlan InPlan)
	: Test(InTest)
	, Plan(MoveTemp(InPlan))
{
	SumsMs.SetNumZeroed(Plan.Budgets.Num());
}

bool FSLMeasureFlight::Update()
{
	if (Phase != EPhase::Start && !Route.IsValid())
	{
		Test.AddError(TEXT("Die Karte wurde waehrend der Messung gewechselt"));
		return true;
	}
	const double Now = FPlatformTime::Seconds();
	switch (Phase)
	{
	case EPhase::Start:
		if (!Start())
		{
			return true;
		}
		SetPhase(EPhase::FirstLap, Now);
		break;

	case EPhase::FirstLap:
		MoveCamera((Now - PhaseStart) / Route->LapSec);
		if (Now - PhaseStart >= Route->LapSec && !FSLTestConditions::AreAssetsCompiling())
		{
			BeginWarmUp(Now);
		}
		else if (Now - PhaseStart > CompileTimeoutSec)
		{
			Test.AddError(TEXT("Die Shader werden nicht fertig"));
			return true;
		}
		break;

	case EPhase::WarmUp:
		MoveCamera(0.0);
		if (Now - PhaseStart >= Route->WarmUpSec)
		{
			FCsvProfiler::Get()->BeginCapture();
			SetPhase(EPhase::Fly, Now);
		}
		break;

	case EPhase::Fly:
		MoveCamera((Now - PhaseStart) / Route->LapSec);
		if (Plan.OnFrame)
		{
			Plan.OnFrame(Now);
		}
		if (Now - PhaseStart >= Route->LapSec)
		{
			File = FCsvProfiler::Get()->EndCapture();
			SetPhase(EPhase::ReadFile, Now);
		}
		break;

	case EPhase::ReadFile:
		if (File.IsReady())
		{
			return FinishRun(Now);
		}
		if (Now - PhaseStart > FileTimeoutSec)
		{
			Test.AddError(TEXT("Der CSV Profiler schreibt seine Datei nicht"));
			return true;
		}
		break;
	}
	return false;
}

bool FSLMeasureFlight::Start()
{
	UWorld* World = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game && Context.World() != nullptr)
		{
			World = Context.World();
		}
	}
	APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	Clock = World != nullptr ? World->GetSubsystem<USLWorldClockSubsystem>() : nullptr;
	if (Player == nullptr || !Clock.IsValid())
	{
		Test.AddError(TEXT("Kein laufendes Spiel. Mit Tools/Test.ps1 -Game starten"));
		return false;
	}
	if (!TActorIterator<ASLSkyRig>(World) || !TActorIterator<ASLPostProcessBase>(World))
	{
		Test.AddError(TEXT("In der Karte fehlt die Beleuchtung. Im Editor sl.Light.Setup ausfuehren und speichern"));
		return false;
	}
	Route = USLPerfRoute::Load();
	Path = World->SpawnActor<ASLPerfRouteActor>();
	if (!Route.IsValid() || !Path.IsValid() || !Path->SetRoute(*Route))
	{
		Test.AddError(TEXT("DA_PerfRoute_M1 fehlt oder ist leer. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	if (Plan.TimesOfDay.IsEmpty())
	{
		Plan.TimesOfDay.Add({ TEXT("Uhrzeit der Route"), Route->StartHour });
	}
	Camera = World->SpawnActor<ACameraActor>();
	if (!Camera.IsValid())
	{
		Test.AddError(TEXT("Die Messkamera fehlt"));
		return false;
	}
	Player->SetViewTarget(Camera.Get());

	if (USLGraphicsSettings* const Settings = USLGraphicsSettings::Get())
	{
		// Alle Budgets gelten für die Stufe Hoch, egal was auf diesem Rechner eingestellt ist.
		TMap<FName, FName> Choices = Settings->GetChoices();
		Settings->GetCatalog().SetPreset(ESLGraphicsPreset::High, Choices);
		Settings->TryChoices(Choices);
	}
	// TSR Quality rechnet mit zwei Dritteln der Auflösung. Die dynamische Auflösung würde jede Überschreitung verstecken.
	for (const TCHAR* const Command : { TEXT("r.DynamicRes.OperationMode 0"), TEXT("t.MaxFPS 0"), TEXT("r.VSync 0"), TEXT("r.ScreenPercentage 66.7"), TEXT("r.GPUCsvStatsEnabled 1") })
	{
		GEngine->Exec(World, Command);
	}
	for (const TCHAR* const Command : Plan.Commands)
	{
		GEngine->Exec(World, Command);
	}

	FVector2D Size = FVector2D::ZeroVector;
	if (const UGameViewportClient* const Viewport = World->GetGameViewport())
	{
		Viewport->GetViewportSize(Size);
	}
	Test.AddInfo(FString::Printf(TEXT("Bildgroesse %.0f x %.0f"), Size.X, Size.Y));
	if (FMath::RoundToInt32(Size.X) != 2560 || FMath::RoundToInt32(Size.Y) != 1440)
	{
		Test.AddWarning(TEXT("Das Budget gilt fuer 2560 x 1440, der Bildschirm ist dafuer wohl zu klein"));
	}
	return true;
}

void FSLMeasureFlight::SetPhase(EPhase NewPhase, double Now)
{
	Phase = NewPhase;
	PhaseStart = Now;
}

void FSLMeasureFlight::BeginWarmUp(double Now)
{
	if (Clock.IsValid())
	{
		// Vor jedem Lauf dieselbe Uhrzeit. Danach läuft die Uhr weiter, denn die wandernde Sonne gehört zu den Kosten.
		Clock->AdvanceToHour(Plan.TimesOfDay[Run / Route->RunCount].Hour);
		USLServices::Find<ISLWeather>(Clock.Get())->RequestWeather(Plan.Weather.Get(Route->Weather), /*TransitionSec*/ 0.0f);
	}
	FSLTestConditions::SeedRandom(Route->SeedNumber);
	SetPhase(EPhase::WarmUp, Now);
}

void FSLMeasureFlight::MoveCamera(double Share01) const
{
	if (Camera.IsValid() && Path.IsValid())
	{
		const FTransform View = Path->GetCamera(Share01);
		Camera->SetActorLocationAndRotation(View.GetLocation(), View.Rotator());
	}
}

bool FSLMeasureFlight::FinishRun(double Now)
{
	const FString FileName = File.Get();
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *FileName))
	{
		Test.AddError(FString::Printf(TEXT("%s ist nicht lesbar"), *FileName));
		return true;
	}
	++Run;
	if (Plan.OnRun)
	{
		Plan.OnRun(FileName, Lines);
	}
	FString Values;
	for (int32 Index = 0; Index < Plan.Budgets.Num(); ++Index)
	{
		const FBudget& Budget = Plan.Budgets[Index];
		double Ms = 0.0;
		if (!FSLProfileCsv::ReadGpuMs(Lines, Budget.Column, Ms) && Budget.bRequired)
		{
			Test.AddError(FString::Printf(TEXT("Keine GPU-Zeit fuer %s in %s"), Budget.Label, *FileName));
			return true;
		}
		SumsMs[Index] += Ms;
		Values += FString::Printf(TEXT("%s %.2f ms, "), Budget.Label, Ms);
	}
	Test.AddInfo(FString::Printf(TEXT("Lauf %d: %s%s"), Run, *Values, *FileName));

	if (Run % Route->RunCount == 0)
	{
		ReportTimeOfDay(Plan.TimesOfDay[Run / Route->RunCount - 1].Name);
	}
	if (Run == Route->RunCount * Plan.TimesOfDay.Num())
	{
		return true;
	}
	BeginWarmUp(Now);
	return false;
}

void FSLMeasureFlight::ReportTimeOfDay(const TCHAR* Name)
{
	for (int32 Index = 0; Index < Plan.Budgets.Num(); ++Index)
	{
		const FBudget& Budget = Plan.Budgets[Index];
		const double MeanMs = SumsMs[Index] / Route->RunCount;
		SumsMs[Index] = 0.0;
		// Eine Null hieße, dass die Engine die Zeit nicht gemessen hat.
		const bool bOk = MeanMs > 0.0 && MeanMs <= Budget.MaxMs;
		const FString Text = FString::Printf(TEXT("%s, Mittel aus %d Laeufen: %s %.2f ms, erlaubt %.2f ms"), Name, Route->RunCount, Budget.Label, MeanMs, Budget.MaxMs);
		if (bOk)
		{
			Test.AddInfo(Text);
		}
		else if (Budget.bRequired)
		{
			Test.AddError(Text);
		}
		else
		{
			Test.AddWarning(Text);
		}
	}
}

#endif
