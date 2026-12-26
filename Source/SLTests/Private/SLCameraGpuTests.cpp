// Belichtung und Bildeffekte für Modul 029. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.029.ExposureTime -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "SceneManagement.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "SLCameraSettings.h"
#include "SLMaterialParams.h"
#include "SLPlayerCameraManager.h"
#include "SLWorldClockSubsystem.h"

namespace SLCameraGpuTests
{
	/** Helligkeit einer Fläche mit 18 % Rückstrahlung bei 100.000 lx und bei 5 lx, in cd/m2 */
	constexpr float SunnyBrightness = 5730.0f;
	constexpr float DarkBrightness = 0.29f;

	constexpr double MaxError01 = 0.1;

	/** So lange beruhigt sich das Bild vor jeder Messung. Danach gilt die Belichtung als Ziel. */
	constexpr double SettleSec = 12.0;

	/** Liest die Belichtung des Hauptbilds aus dem Renderer. */
	class FExposureReader : public FSceneViewExtensionBase
	{
	public:
		explicit FExposureReader(const FAutoRegister& AutoRegister)
			: FSceneViewExtensionBase(AutoRegister)
		{
		}

		virtual void BeginRenderViewFamily(FSceneViewFamily& ViewFamily) override
		{
			for (const FSceneView* const View : ViewFamily.Views)
			{
				if (View != nullptr && View->State != nullptr)
				{
					// [PRÜFEN] Wert des letzten fertigen Bilds, 2 bis 3 Bilder alt.
					Exposure = View->State->GetLastEyeAdaptationExposure();
				}
			}
		}

		double Exposure = 0.0;
	};

	/** Leuchtende Wand vor der Kamera, hoch über der Karte. Hell, dann dunkel, dann wieder hell. */
	class FExposureRun
	{
	public:
		explicit FExposureRun(FAutomationTestBase& InTest)
			: Test(InTest)
		{
		}

		/** Einmal je Bild aufrufen. true, wenn alles gemessen oder abgebrochen ist. */
		bool Update()
		{
			const double Now = FPlatformTime::Seconds();
			if (!Reader.IsValid())
			{
				if (!Start())
				{
					return true;
				}
				PhaseStart = Now;
				return false;
			}
			Samples.Add({ Now - PhaseStart, Reader->Exposure });
			if (Now - PhaseStart < SettleSec)
			{
				return false;
			}

			const USLCameraSettings& Settings = ASLPlayerCameraManager::LoadSettings();
			if (Phase == 1)
			{
				Report(TEXT("Von 100.000 lx ins Dunkle"), Settings.BrightenSec);
			}
			else if (Phase == 2)
			{
				Report(TEXT("Aus dem Dunkeln zu 100.000 lx"), Settings.DarkenSec);
				return true;
			}
			++Phase;
			SetBrightness(Phase == 1 ? DarkBrightness : SunnyBrightness);
			StartExposure = Reader->Exposure;
			Samples.Reset();
			PhaseStart = Now;
			return false;
		}

	private:
		struct FSample
		{
			double TimeSec;
			double Exposure;
		};

		bool Start()
		{
			UWorld* World = nullptr;
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				World = Context.WorldType == EWorldType::Game && Context.World() != nullptr ? Context.World() : World;
			}
			APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
			USLWorldClockSubsystem* const Clock = World != nullptr ? World->GetSubsystem<USLWorldClockSubsystem>() : nullptr;
			if (Player == nullptr || Clock == nullptr || !Player->PlayerCameraManager->IsA<ASLPlayerCameraManager>())
			{
				Test.AddError(TEXT("Kein laufendes Spiel mit ASLPlayerCameraManager. Mit Tools/Test.ps1 -Game starten"));
				return false;
			}
			UStaticMesh* const Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			UMaterialInterface* const Emissive = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SL/Render/025_Materialien/M_Emissive.M_Emissive"));
			if (Cube == nullptr || Emissive == nullptr)
			{
				Test.AddError(TEXT("M_Emissive fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
				return false;
			}

			// Mitternacht: Sonne und Himmel sind dann viel dunkler als die Wand.
			Clock->AdvanceToHour(0.0f);
			const FVector Place(0.0, 0.0, 50000.0);
			ACameraActor* const Camera = World->SpawnActor<ACameraActor>(Place, FRotator::ZeroRotator);
			AStaticMeshActor* const Wall = World->SpawnActor<AStaticMeshActor>(Place + FVector(200.0, 0.0, 0.0), FRotator::ZeroRotator);
			Wall->SetMobility(EComponentMobility::Movable);
			Wall->GetStaticMeshComponent()->SetStaticMesh(Cube);
			// 0,1 m dick, 20 m breit und hoch
			Wall->SetActorScale3D(FVector(0.1, 20.0, 20.0));
			Material = Wall->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0, Emissive);
			SetBrightness(SunnyBrightness);
			Player->SetViewTarget(Camera);
			Reader = FSceneViewExtensions::NewExtension<FExposureReader>();
			return true;
		}

		void SetBrightness(float Brightness) const
		{
			if (Material.IsValid())
			{
				Material->SetScalarParameterValue(SLMaterialParams::LitBrightness, Brightness);
			}
		}

		/** Vergleicht die Belichtung nach AllowedSec mit der am Ende der Messung. */
		void Report(const TCHAR* Name, double AllowedSec) const
		{
			const double Goal = Samples.Last().Exposure;
			if (Goal <= 0.0 || StartExposure <= 0.0)
			{
				Test.AddError(TEXT("Der Renderer liefert keine Belichtung"));
				return;
			}
			double ReachedSec = 0.0;
			for (const FSample& Sample : Samples)
			{
				ReachedSec = FMath::Abs(Sample.Exposure / Goal - 1.0) > MaxError01 ? Sample.TimeSec : ReachedSec;
			}
			const double RangeEv100 = FMath::Abs(FMath::Log2(Goal / StartExposure));
			Test.AddInfo(FString::Printf(TEXT("%s: %.1f Blenden, nach %.2f s hoechstens 10 %% daneben"), Name, RangeEv100, ReachedSec));
			Test.TestTrue(FString::Printf(TEXT("%s: mindestens 10 Blenden Unterschied"), Name), RangeEv100 >= 10.0);
			Test.TestTrue(FString::Printf(TEXT("%s: Ziel nach %.0f s"), Name, AllowedSec), ReachedSec <= AllowedSec);
			// Gegenprobe: Ein sofortiger Sprung wäre keine Anpassung.
			Test.TestTrue(FString::Printf(TEXT("%s: kein Sprung"), Name), ReachedSec >= AllowedSec * 0.5);
		}

		FAutomationTestBase& Test;
		TSharedPtr<FExposureReader, ESPMode::ThreadSafe> Reader;
		TWeakObjectPtr<UMaterialInstanceDynamic> Material;
		TArray<FSample> Samples;
		double StartExposure = 0.0;
		double PhaseStart = 0.0;

		/** 0 hell zum Beruhigen, 1 dunkel, 2 hell */
		int32 Phase = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLExposureTimeTest, "SL.Render.029.ExposureTime",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLExposureTimeTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SLCameraGpuTests::FExposureRun> Run = MakeShared<SLCameraGpuTests::FExposureRun>(*this);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Run]() { return Run->Update(); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCameraGpuCostTest, "SL.Render.029.GpuCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLCameraGpuCostTest::RunTest(const FString& Parameters)
{
	FSLMeasureFlight::FPlan Plan;
	Plan.TimesOfDay = { { TEXT("Mittag"), 12.0 } };
	// Belichtung und Vignette laufen in Schritten mit, die es ohnehin gibt. Extra kostet nur die Bewegungsunschärfe.
	// [PRÜFEN] Spaltenname Postprocessing in 5.9, deshalb nur als Warnung. 2,50 ms ist das Budget aus Master 5 für Post und TSR zusammen.
	Plan.Budgets = { { TEXT("MotionBlur"), TEXT("Bewegungsunschaerfe"), 0.50, true }, { TEXT("Postprocessing"), TEXT("Post und TSR"), 2.50, false } };
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

#endif
