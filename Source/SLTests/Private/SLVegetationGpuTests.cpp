// Kosten der Pflanzen in L_Veyara für Modul 015. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.World.015.GpuCost -Game

#include "CoreMinimal.h"
#include "ProfilingDebugging/CsvProfiler.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Async/Future.h"
#include "Camera/CameraActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "SLMeasureLog.h"
#include "SLPlantScatter.h"
#include "SLProfileCsv.h"
#include "SLRoadGraph.h"
#include "SLRoadGraphSubsystem.h"
#include "SLFoliageInteractionSubsystem.h"
#include "SLStreamingDrive.h"
#include "SLStreamingSubsystem.h"
#include "SLTestConditions.h"
#include "SLVegetationSettings.h"
#include "UObject/UObjectIterator.h"

namespace SLVegetationGpuTests
{
	/** Obergrenzen aus Modul 015. */
	constexpr double MaxGpuMs = 0.70;
	constexpr double MaxCpuMs = 0.10;

	/** So viele Stellen am Waldrand misst der Test. */
	constexpr int32 PlaceCount = 3;

	constexpr double EyeHeightCm = 170.0;

	/** Laden der Umgebung und Aufbau des Grases, der erste Start übersetzt dabei Shader. */
	constexpr double MinSettleSec = 6.0;
	constexpr double MaxSettleSec = 1800.0;
	constexpr double LoadRadiusCm = 40000.0;

	/** Nach dem Umschalten müssen Schatten und Lumen zur Ruhe kommen. */
	constexpr double SwitchSec = 3.0;
	constexpr double MeasureSec = 4.0;

	/** Danach eine Fahrt am Boden, dabei entsteht laufend neues Gras. */
	constexpr double DriveSec = 20.0;
	constexpr double DriveCmPerSec = 1500.0;
	constexpr double FileTimeoutSec = 60.0;

	/** Vergleicht die Bildzeit der Grafikkarte mit und ohne Pflanzen und misst dann die Erzeugung während einer Fahrt. */
	class FPlantCostRun
	{
	public:
		explicit FPlantCostRun(FAutomationTestBase& InTest)
			: Test(InTest)
			, Log(InTest, TEXT("015_Vegetation"), TEXT("GpuCost"))
		{
		}

		/** Einmal je Bild aufrufen. true, wenn alles gemessen oder abgebrochen ist. */
		bool Update()
		{
			const double Now = FPlatformTime::Seconds();
			if (Phase != EPhase::Start && !Camera.IsValid())
			{
				Test.AddError(TEXT("Die Karte wurde waehrend der Messung gewechselt"));
				return true;
			}
			switch (Phase)
			{
			case EPhase::Start:
				if (!Start())
				{
					return true;
				}
				Go(EPhase::Settle, Now);
				break;

			case EPhase::Settle:
				Look(Places[Place], Directions[Place]);
				if (IsSettled(Now))
				{
					PlantCount += CountPlants();
					Go(EPhase::With, Now);
				}
				else if (Now - PhaseStart > MaxSettleSec)
				{
					Test.AddError(TEXT("Karte oder Shader werden nicht fertig"));
					return true;
				}
				break;

			case EPhase::With:
				if (Measure(Now, WithMs))
				{
					ShowPlants(false);
					Go(EPhase::Without, Now);
				}
				break;

			case EPhase::Without:
				if (Measure(Now, WithoutMs))
				{
					ShowPlants(true);
					++Place;
					Go(Place < Places.Num() ? EPhase::Settle : EPhase::Drive, Now);
					if (Phase == EPhase::Drive)
					{
						FCsvProfiler::Get()->BeginCapture();
					}
				}
				break;

			case EPhase::Drive:
				Look(Places.Last() + Directions.Last() * DriveCmPerSec * (Now - PhaseStart), Directions.Last());
				if (Now - PhaseStart >= DriveSec)
				{
					File = FCsvProfiler::Get()->EndCapture();
					Go(EPhase::ReadFile, Now);
				}
				break;

			case EPhase::ReadFile:
				if (File.IsReady())
				{
					Report();
					return true;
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
			Settle,
			With,
			Without,
			Drive,
			ReadFile
		};

		void Go(EPhase NewPhase, double Now)
		{
			Phase = NewPhase;
			PhaseStart = Now;
			SumMs = 0.0;
			FrameCount = 0;
		}

		bool Start()
		{
			World = FSLStreamingDrive::FindGameWorld();
			const USLRoadGraphSubsystem* const Roads = World.IsValid() ? World->GetSubsystem<USLRoadGraphSubsystem>() : nullptr;
			APlayerController* const Player = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			if (Player == nullptr || Roads == nullptr || !Roads->GetGraph().IsValid())
			{
				Test.AddError(TEXT("Kein laufendes Spiel mit Strassennetz. Mit Tools/Test.ps1 -Game starten"));
				return false;
			}
			FindPlaces(*Roads->GetGraph());
			if (Places.IsEmpty())
			{
				Test.AddError(TEXT("Kein Waldrand an einer Strasse"));
				return false;
			}
			Camera = World->SpawnActor<ACameraActor>();
			Player->SetViewTarget(Camera.Get());
			Player->SetIgnoreMoveInput(true);
			for (const TCHAR* const Command : { TEXT("t.MaxFPS 0"), TEXT("r.VSync 0"), TEXT("r.ScreenPercentage 66.7") })
			{
				GEngine->Exec(World.Get(), Command);
			}
			return true;
		}

		/** Stellen auf Straßen, an denen rundherum am meisten Wald steht, weit genug auseinander. */
		void FindPlaces(const FSLRoadGraph& Graph)
		{
			constexpr double MinDistanceCm = 20000.0;
			constexpr double LookRadiusCm = 4000.0;
			constexpr int32 LookCount = 8;
			const USLVegetationSettings& Settings = USLFoliageInteractionSubsystem::LoadSettings();
			const FSLPlantScatter Scatter(Settings.MakeSpecies(), Settings.MakeRules());
			struct FCandidate
			{
				FVector Location;
				FVector Direction;
				double Forest;
			};
			TArray<FCandidate> Candidates;
			const FSLRoadGraphData& Data = Graph.GetData();
			for (const FSLRoadLane& Lane : Data.Lanes)
			{
				for (int32 Point = 1; Point < Lane.PointCount; Point += 10)
				{
					const FVector From(Data.Points[Lane.FirstPoint + Point - 1]);
					const FVector To(Data.Points[Lane.FirstPoint + Point]);
					double Forest = 0.0;
					for (int32 Step = 0; Step < LookCount; ++Step)
					{
						const double AngleRad = UE_DOUBLE_TWO_PI * Step / LookCount;
						Forest += Scatter.GetForest01(FVector2D(To) + FVector2D(FMath::Cos(AngleRad), FMath::Sin(AngleRad)) * LookRadiusCm);
					}
					Candidates.Add({ To, (To - From).GetSafeNormal2D(), Forest });
				}
			}
			Candidates.Sort([](const FCandidate& A, const FCandidate& B) { return A.Forest > B.Forest; });
			for (const FCandidate& Candidate : Candidates)
			{
				const bool bFar = !Places.ContainsByPredicate([&Candidate](const FVector& Other) { return FVector::Dist2D(Other, Candidate.Location) < MinDistanceCm; });
				if (bFar && Places.Num() < PlaceCount && Candidate.Forest > 0.0 && !Candidate.Direction.IsZero())
				{
					Places.Add(Candidate.Location + FVector(0.0, 0.0, EyeHeightCm));
					Directions.Add(Candidate.Direction);
				}
			}
		}

		void Look(const FVector& Location, const FVector& Direction) const { Camera->SetActorLocationAndRotation(Location, Direction.Rotation()); }

		bool IsSettled(double Now) const
		{
			const USLStreamingSubsystem* const Streaming = World->GetSubsystem<USLStreamingSubsystem>();
			const bool bLoaded = Streaming == nullptr || !Streaming->IsStreaming() || Streaming->CountCells(Camera->GetActorLocation(), LoadRadiusCm).GetMissing() == 0;
			return Now - PhaseStart >= MinSettleSec && bLoaded && !FSLTestConditions::AreAssetsCompiling();
		}

		/** Ruft Use für jede Komponente mit Pflanzen in dieser Karte auf. */
		void ForEachPlants(TFunctionRef<void(UInstancedStaticMeshComponent&)> Use) const
		{
			const FString Folder = TEXT("/Game/SL/World/015_Vegetation/");
			for (TObjectIterator<UInstancedStaticMeshComponent> It; It; ++It)
			{
				const UStaticMesh* const Mesh = It->GetStaticMesh();
				if (It->GetWorld() == World.Get() && Mesh != nullptr && Mesh->GetPathName().StartsWith(Folder))
				{
					Use(**It);
				}
			}
		}

		int32 CountPlants() const
		{
			int32 Count = 0;
			ForEachPlants([&Count](const UInstancedStaticMeshComponent& Plants) { Count += Plants.GetInstanceCount(); });
			return Count;
		}

		void ShowPlants(bool bShow) const
		{
			ForEachPlants([bShow](UInstancedStaticMeshComponent& Plants) { Plants.SetVisibility(bShow); });
		}

		/** Sammelt nach der Ruhezeit die Bildzeiten der Grafikkarte. true, wenn genug da sind. */
		bool Measure(double Now, double& OutSumMs)
		{
			if (Now - PhaseStart < SwitchSec)
			{
				return false;
			}
			SumMs += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
			++FrameCount;
			if (Now - PhaseStart < SwitchSec + MeasureSec)
			{
				return false;
			}
			OutSumMs += SumMs / FrameCount;
			return true;
		}

		void Report()
		{
			// Fernmodelle aus Modul 010 enthalten schon Bäume. Hier zählt nur, was als Pflanze gezeichnet wird.
			const double CostMs = (WithMs - WithoutMs) / Places.Num();
			Log.AddRange(TEXT("Pflanzen rund um die Kamera"), static_cast<double>(PlantCount) / Places.Num(), TEXT("Pflanzen"), 1000.0, 10000000.0);
			Test.AddInfo(FString::Printf(TEXT("Grafikkarte mit Pflanzen %.2f ms, ohne %.2f ms"), WithMs / Places.Num(), WithoutMs / Places.Num()));
			Log.AddRange(TEXT("Pflanzen auf der Grafikkarte"), CostMs, TEXT("ms"), -MaxGpuMs, MaxGpuMs);

			TArray<FString> Lines;
			const FString FileName = File.Get();
			if (!FFileHelper::LoadFileToStringArray(Lines, *FileName))
			{
				Test.AddError(FString::Printf(TEXT("%s ist nicht lesbar"), *FileName));
				return;
			}
			double SiteMs = 0.0;
			double TracksMs = 0.0;
			if (!FSLProfileCsv::ReadColumn(Lines, TEXT("SLWorld/PlantSite"), SiteMs))
			{
				Test.AddError(TEXT("Waehrend der Fahrt entstand kein Gras. Steht PCGVolume_PCG_Meadow in der Karte (sl.Vegetation.Place)?"));
			}
			FSLProfileCsv::ReadColumn(Lines, TEXT("SLWorld/GrassTracks"), TracksMs);
			Log.AddRange(TEXT("Erzeugung und Spuren auf dem Game Thread"), SiteMs + TracksMs, TEXT("ms"), 0.0, MaxCpuMs);
		}

		FAutomationTestBase& Test;
		FSLMeasureLog Log;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ACameraActor> Camera;
		TArray<FVector> Places;
		TArray<FVector> Directions;
		TSharedFuture<FString> File;
		EPhase Phase = EPhase::Start;
		double PhaseStart = 0.0;
		int32 Place = 0;
		int64 PlantCount = 0;
		double WithMs = 0.0;
		double WithoutMs = 0.0;
		double SumMs = 0.0;
		int32 FrameCount = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVegetationCostTest, "SL.World.015.GpuCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLVegetationCostTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SLVegetationGpuTests::FPlantCostRun> Run = MakeShared<SLVegetationGpuTests::FPlantCostRun>(*this);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Run]() { return Run->Update(); }));
	return true;
}

#endif
