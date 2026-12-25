// GPU-Messung für Modul 021. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.021.GpuCost -Game

#include "CoreMinimal.h"
#include "ProfilingDebugging/CsvProfiler.h"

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

namespace SLLightGpuTests
{
	/** Messung nach Master 5: Route von 60 s, 3 Läufe. */
	constexpr double RunTimeSec = 60.0;
	constexpr int32 RunsPerHour = 3;

	/** Vor jedem Lauf laden Texturen nach, Belichtung und Lumen beruhigen sich. */
	constexpr double WarmUpSec = 10.0;
	constexpr double FileTimeoutSec = 60.0;

	constexpr double MaxLumenMs = 3.60;
	constexpr double MaxShadowMs = 1.30;

	struct FTimeOfDay
	{
		const TCHAR* Name;
		double Hour;
	};
	const FTimeOfDay TimesOfDay[] = { { TEXT("Mittag"), 12.0 }, { TEXT("Mitternacht"), 0.0 } };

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

	/** Fliegt die Route je Tageszeit dreimal ab und wertet die Dateien des CSV Profilers aus. */
	class FMeasureFlight
	{
	public:
		explicit FMeasureFlight(FAutomationTestBase& InTest)
			: Test(InTest)
		{
		}

		/** Einmal je Bild aufrufen. true, wenn alles gemessen oder die Messung abgebrochen ist. */
		bool Update()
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

	private:
		enum class EPhase : uint8
		{
			Start,
			WarmUp,
			Fly,
			ReadFile
		};

		bool Start()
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

		void BeginWarmUp(double Now)
		{
			if (Run % RunsPerHour == 0 && Clock.IsValid())
			{
				// Danach läuft die Uhr normal weiter, denn die wandernde Sonne gehört zu den Kosten.
				Clock->AdvanceToHour(TimesOfDay[Run / RunsPerHour].Hour);
			}
			Phase = EPhase::WarmUp;
			PhaseStart = Now;
		}

		void MoveCamera(double Share01) const
		{
			if (Camera.IsValid())
			{
				// Blick zu einem Punkt etwas weiter vorn, damit die Kamera weich um die Ecken schwenkt
				constexpr double LookAheadShare01 = 0.04;
				const FVector From = GetRoutePoint(Share01);
				Camera->SetActorLocationAndRotation(From, (GetRoutePoint(Share01 + LookAheadShare01) - From).Rotation());
			}
		}

		/** Wertet den Lauf aus und startet den nächsten. true nach dem letzten Lauf oder bei einem Fehler. */
		bool FinishRun(double Now)
		{
			const FString FileName = File.Get();
			TArray<FString> Lines;
			double LumenMs = 0.0;
			double ShadowMs = 0.0;
			if (!FFileHelper::LoadFileToStringArray(Lines, *FileName) || !FSLGpuCsv::ReadMeanMs(Lines, TEXT("Lumen"), LumenMs) || !FSLGpuCsv::ReadMeanMs(Lines, TEXT("Shadow"), ShadowMs))
			{
				Test.AddError(FString::Printf(TEXT("Keine GPU-Zeiten fuer Lumen und Schatten in %s"), *FileName));
				return true;
			}
			++Run;
			SumLumenMs += LumenMs;
			SumShadowMs += ShadowMs;
			Test.AddInfo(FString::Printf(TEXT("Lauf %d: Lumen %.2f ms, Schatten %.2f ms (%s)"), Run, LumenMs, ShadowMs, *FileName));

			if (Run % RunsPerHour == 0)
			{
				ReportTimeOfDay(TimesOfDay[Run / RunsPerHour - 1].Name);
			}
			if (Run == RunsPerHour * static_cast<int32>(UE_ARRAY_COUNT(TimesOfDay)))
			{
				return true;
			}
			BeginWarmUp(Now);
			return false;
		}

		void ReportTimeOfDay(const TCHAR* Name)
		{
			const double LumenMs = SumLumenMs / RunsPerHour;
			const double ShadowMs = SumShadowMs / RunsPerHour;
			SumLumenMs = 0.0;
			SumShadowMs = 0.0;
			Test.AddInfo(FString::Printf(TEXT("%s, Mittel aus %d Laeufen: Lumen %.2f ms, Schatten %.2f ms"), Name, RunsPerHour, LumenMs, ShadowMs));
			// Eine Null hieße, dass die Engine die Zeit nicht gemessen hat.
			Test.TestTrue(FString::Printf(TEXT("%s: Lumen hoechstens %.2f ms"), Name, MaxLumenMs), LumenMs > 0.0 && LumenMs <= MaxLumenMs);
			Test.TestTrue(FString::Printf(TEXT("%s: Schatten hoechstens %.2f ms"), Name, MaxShadowMs), ShadowMs > 0.0 && ShadowMs <= MaxShadowMs);
		}

		FAutomationTestBase& Test;
		TWeakObjectPtr<USLWorldClockSubsystem> Clock;
		TWeakObjectPtr<ACameraActor> Camera;
		TSharedFuture<FString> File;
		EPhase Phase = EPhase::Start;
		double PhaseStart = 0.0;
		int32 Run = 0;
		double SumLumenMs = 0.0;
		double SumShadowMs = 0.0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLLightGpuCostTest, "SL.Render.021.GpuCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLLightGpuCostTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SLLightGpuTests::FMeasureFlight> Flight = MakeShared<SLLightGpuTests::FMeasureFlight>(*this);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

#endif
