#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Camera/CameraActor.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "SLBuildingTypes.h"
#include "SLGpuCsv.h"
#include "SLPostProcessBase.h"
#include "SLSkyRig.h"
#include "SLWorldClockSubsystem.h"

namespace
{
	/** Messung nach Master 5: Route von 60 s, 3 Läufe. */
	constexpr double RunTimeSec = 60.0;
	constexpr int32 RunsPerHour = 3;

	/** Vor jedem Lauf laden Texturen nach, Belichtung und Lumen beruhigen sich. */
	constexpr double WarmUpSec = 10.0;
	constexpr double FileTimeoutSec = 60.0;

	/** Punkt auf der Straßenmitte rund um den Block. Share01 läuft von 0 bis 1 einmal herum. */
	FVector GetRoutePoint(double Share01)
	{
		constexpr double EyeHeightCm = 170.0;
		constexpr double OffsetCm = FSLStreetDims::SidewalkWidthCm + FSLStreetDims::RoadWidthCm / 2.0;
		constexpr double LengthCm = FSLStreetDims::BlockLengthCm + 2.0 * OffsetCm;
		constexpr double WidthCm = FSLStreetDims::BlockWidthCm + 2.0 * OffsetCm;
		const FVector Corners[] =
		{
			FVector(-LengthCm / 2.0, WidthCm / 2.0, EyeHeightCm), FVector(LengthCm / 2.0, WidthCm / 2.0, EyeHeightCm),
			FVector(LengthCm / 2.0, -WidthCm / 2.0, EyeHeightCm), FVector(-LengthCm / 2.0, -WidthCm / 2.0, EyeHeightCm)
		};
		double RestCm = FMath::Frac(Share01) * 2.0 * (LengthCm + WidthCm);
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const double SideCm = Side % 2 == 0 ? LengthCm : WidthCm;
			if (RestCm <= SideCm)
			{
				return FMath::Lerp(Corners[Side], Corners[(Side + 1) % 4], RestCm / SideCm);
			}
			RestCm -= SideCm;
		}
		return Corners[0];
	}
}

FSLMeasureFlight::FSLMeasureFlight(FAutomationTestBase& InTest, FPlan InPlan)
	: Test(InTest)
	, Plan(MoveTemp(InPlan))
{
	SumsMs.SetNumZeroed(Plan.Budgets.Num());
}

bool FSLMeasureFlight::Update()
{
	const double Now = FPlatformTime::Seconds();
	switch (Phase)
	{
	case EPhase::Start:
		if (!Start())
		{
			return true;
		}
		BeginWarmUp(Now);
		break;

	case EPhase::WarmUp:
		MoveCamera(0.0);
		if (Now - PhaseStart >= WarmUpSec)
		{
			FCsvProfiler::Get()->BeginCapture();
			Phase = EPhase::Fly;
			PhaseStart = Now;
		}
		break;

	case EPhase::Fly:
		MoveCamera((Now - PhaseStart) / RunTimeSec);
		if (Plan.OnFrame)
		{
			Plan.OnFrame(Now);
		}
		if (Now - PhaseStart >= RunTimeSec)
		{
			File = FCsvProfiler::Get()->EndCapture();
			Phase = EPhase::ReadFile;
			PhaseStart = Now;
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
		Test.AddError(TEXT("In L_M1 fehlt die Beleuchtung. Im Editor sl.Light.Setup ausfuehren und speichern"));
		return false;
	}
	Camera = World->SpawnActor<ACameraActor>();
	if (!Camera.IsValid())
	{
		Test.AddError(TEXT("Die Messkamera fehlt"));
		return false;
	}
	Player->SetViewTarget(Camera.Get());

	// TSR Quality rechnet mit zwei Dritteln der Auflösung.
	for (const TCHAR* const Command : { TEXT("t.MaxFPS 0"), TEXT("r.VSync 0"), TEXT("r.ScreenPercentage 66.7"), TEXT("r.GPUCsvStatsEnabled 1") })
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

void FSLMeasureFlight::BeginWarmUp(double Now)
{
	if (Run % RunsPerHour == 0 && Clock.IsValid())
	{
		// Danach läuft die Uhr normal weiter, denn die wandernde Sonne gehört zu den Kosten.
		Clock->AdvanceToHour(Plan.TimesOfDay[Run / RunsPerHour].Hour);
	}
	Phase = EPhase::WarmUp;
	PhaseStart = Now;
}

void FSLMeasureFlight::MoveCamera(double Share01) const
{
	if (Camera.IsValid())
	{
		// Blick zu einem Punkt etwas weiter vorn, damit die Kamera weich um die Ecken schwenkt
		constexpr double LookAheadShare01 = 0.04;
		const FVector From = GetRoutePoint(Share01);
		Camera->SetActorLocationAndRotation(From, (GetRoutePoint(Share01 + LookAheadShare01) - From).Rotation());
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
	FString Values;
	for (int32 Index = 0; Index < Plan.Budgets.Num(); ++Index)
	{
		const FBudget& Budget = Plan.Budgets[Index];
		double Ms = 0.0;
		if (!FSLGpuCsv::ReadMeanMs(Lines, Budget.Column, Ms) && Budget.bRequired)
		{
			Test.AddError(FString::Printf(TEXT("Keine GPU-Zeit fuer %s in %s"), Budget.Label, *FileName));
			return true;
		}
		SumsMs[Index] += Ms;
		Values += FString::Printf(TEXT("%s %.2f ms, "), Budget.Label, Ms);
	}
	Test.AddInfo(FString::Printf(TEXT("Lauf %d: %s%s"), Run, *Values, *FileName));

	if (Run % RunsPerHour == 0)
	{
		ReportTimeOfDay(Plan.TimesOfDay[Run / RunsPerHour - 1].Name);
	}
	if (Run == RunsPerHour * Plan.TimesOfDay.Num())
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
		const double MeanMs = SumsMs[Index] / RunsPerHour;
		SumsMs[Index] = 0.0;
		// Eine Null hieße, dass die Engine die Zeit nicht gemessen hat.
		const bool bOk = MeanMs > 0.0 && MeanMs <= Budget.MaxMs;
		const FString Text = FString::Printf(TEXT("%s, Mittel aus %d Laeufen: %s %.2f ms, erlaubt %.2f ms"), Name, RunsPerHour, Budget.Label, MeanMs, Budget.MaxMs);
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
