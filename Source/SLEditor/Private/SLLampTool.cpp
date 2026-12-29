#include "SLLampTool.h"

#include "CollisionQueryParams.h"
#include "Editor.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineDefines.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "ScopedTransaction.h"
#include "SLBuilding.h"
#include "SLLampComponent.h"
#include "SLLampPlan.h"
#include "SLLightDef.h"
#include "SLLog.h"
#include "SLNightLightAssets.h"
#include "SLNightLightSettings.h"
#include "SLPartitionAssets.h"
#include "SLPartitionSetup.h"
#include "SLPlantSite.h"
#include "SLPowerGrid.h"
#include "SLRoadGraph.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadNetwork.h"
#include "SLRoadPath.h"
#include "SLRoadSettings.h"
#include "SLStreamingSettings.h"
#include "SLStreetBlock.h"
#include "SLStreetLamp.h"
#include "SLVegetationAssets.h"
#include "SLVegetationSettings.h"

namespace
{
	const TCHAR* const LampFolder = TEXT("Laternen");
	constexpr double CmPerMeter = 100.0;

	TArray<FSLLampPlace> FindPlaces(UWorld& World, const USLNightLightSettings& Settings)
	{
		const double SpacingCm = Settings.LampSpacingM * CmPerMeter;
		TArray<FSLLampPlace> Places;
		for (TActorIterator<ASLStreetBlock> It(&World); It; ++It)
		{
			if (It->HasRoad())
			{
				Places.Append(FSLLampPlan::AroundBlock(It->GetActorTransform(), SpacingCm, Settings.LampEdgeCm));
			}
		}
		const ASLRoadNetwork* const Network = ASLRoadNetwork::Find(World);
		if (Network != nullptr)
		{
			const FSLRoadRules Rules = USLRoadGraphSubsystem::LoadSettings().MakeRules();
			for (const FSLRoadRecord& Road : Network->GetRoads())
			{
				Places.Append(FSLLampPlan::AlongRoad(FSLRoadPath::Make(Road.Knots, Rules), Road.Profile, SpacingCm, Settings.LampEdgeCm));
			}
		}
		if (const USLVegetationSettings* const Plants = FSLVegetationAssets::LoadSettings())
		{
			const FBox2D Everywhere(FVector2D(-HALF_WORLD_MAX), FVector2D(HALF_WORLD_MAX));
			FSLLampPlan::MoveBetweenTrees(Places, FSLPlantSite::Collect(World, Everywhere, 0.0).Curbs, Plants->MakeRules());
		}
		if (Network != nullptr)
		{
			const USLRoadGraphSubsystem* const Roads = World.GetSubsystem<USLRoadGraphSubsystem>();
			if (Roads != nullptr && Roads->GetGraph().IsValid())
			{
				FSLLampPlan::ClearLanes(Places, *Roads->GetGraph(), Settings.LampEdgeCm);
			}
		}
		return Places;
	}

	/** Stellt den Fuß auf Gehweg oder Gelände. false, wenn dort ein Haus steht. */
	bool SettleFoot(const UWorld& World, FTransform& Foot)
	{
		constexpr double ReachCm = 200.0;
		const FVector Place = Foot.GetLocation();
		FHitResult Hit;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLLampFoot), /*bTraceComplex*/ true);
		const FVector Reach(0.0, 0.0, ReachCm);
		if (!World.LineTraceSingleByObjectType(Hit, Place + Reach, Place - Reach, FCollisionObjectQueryParams(ECC_TO_BITFIELD(ECC_WorldStatic)), Params))
		{
			return true;
		}
		Foot.SetLocation(FVector(Place.X, Place.Y, Hit.ImpactPoint.Z));
		return !Hit.bStartPenetrating && Cast<ASLBuilding>(Hit.GetActor()) == nullptr;
	}

	void DestroyOldLamps(UWorld& World)
	{
		TArray<AActor*> OldActors;
		for (TActorIterator<ASLStreetLamp> It(&World); It; ++It)
		{
			if (It->GetFolderPath() == FName(LampFolder))
			{
				OldActors.Add(*It);
			}
		}
		for (AActor* const Old : OldActors)
		{
			World.EditorDestroyActor(Old, /*bShouldModifyLevel*/ true);
		}
	}

	/** Alle Lichter der Karte: Laternen, Fenster, Ladenlampen und Schilder. */
	bool BuildGrid(UWorld& World, const USLNightLightSettings& Settings)
	{
		TArray<FVector2D> Places;
		TArray<FSLFarLamp> FarLamps;
		for (TActorIterator<ASLStreetLamp> It(&World); It; ++It)
		{
			const FVector Place = It->GetLamp().GetComponentLocation();
			Places.Add(FVector2D(Place));
			if (const USLLightDef* const Light = It->GetLamp().GetLightDef())
			{
				// Aus der Ferne sieht man das gestreute Licht der hellen Straße mit, deshalb zählt der ganze Lichtstrom.
				const float IntensityCd = Light->FluxLm / (4.0f * UE_PI);
				FarLamps.Add({ Place, FLinearColor::MakeFromColorTemperature(Light->ColorKelvin) * IntensityCd });
			}
		}
		for (TActorIterator<ASLBuilding> It(&World); It; ++It)
		{
			constexpr int32 ShopLightCount = 2;
			const FVector2D Place(It->GetActorLocation());
			Places.Add(Place);
			for (int32 Light = 0; Light < ShopLightCount && It->GetSignPlace().IsSet(); ++Light)
			{
				Places.Add(Place);
			}
		}

		ASLPowerGrid* Grid = nullptr;
		if (const TActorIterator<ASLPowerGrid> Found(&World); Found)
		{
			Grid = *Found;
		}
		else
		{
			Grid = World.SpawnActor<ASLPowerGrid>(FVector::ZeroVector, FRotator::ZeroRotator);
			if (Grid == nullptr)
			{
				return false;
			}
			Grid->SetActorLabel(TEXT("Stromnetz"));
			Grid->SetFolderPath(LampFolder);
		}
		Grid->SetUp(FSLPowerPlan::Split(Places, Settings.MaxGroupLightCount, Settings.GroupPrefix), FarLamps, Settings);
		return true;
	}

	void RunLampBuild(UWorld* World)
	{
		if (World == nullptr || World->WorldType != EWorldType::Editor)
		{
			UE_LOG(LogSLEditor, Error, TEXT("Nur im Editor und bei beendetem Spieltest moeglich"));
			return;
		}
		int32 LampCount = 0;
		FString Problem;
		if (!USLLampTool::BuildFromAssets(*World, LampCount, Problem))
		{
			UE_LOG(LogSLEditor, Error, TEXT("Laternen nicht aufgestellt: %s"), *Problem);
			return;
		}
		const USLStreamingSettings* const Streaming = World->IsPartitionedWorld() ? FSLPartitionAssets::LoadSettings() : nullptr;
		if (Streaming != nullptr)
		{
			FSLPartitionSetup::AssignActors(*World, *Streaming);
		}
		TArray<FString> Names;
		for (TActorIterator<ASLPowerGrid> It(World); It; ++It)
		{
			for (const FSLPowerGroup& Group : It->GetGroups())
			{
				Names.Add(FString::Printf(TEXT("%s (%d)"), *Group.Name.ToString(), Group.LightCount));
			}
		}
		UE_LOG(LogSLEditor, Display, TEXT("%d Laternen. Viertel mit Zahl der Lichter: %s. Jetzt File > Save All"), LampCount, *FString::Join(Names, TEXT(", ")));
	}

	const FAutoConsoleCommandWithWorld LampBuildCommand(
		TEXT("sl.Light.Build"),
		TEXT("Stellt Laternen an alle Strassen und teilt das Stromnetz in Viertel"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunLampBuild));
}

bool USLLampTool::Build(UWorld& World, const FClasses& Classes, const USLNightLightSettings& Settings, int32& OutLampCount, FString& OutProblem)
{
	OutLampCount = 0;
	TArray<FSLLampPlace> Places = FindPlaces(World, Settings);
	if (Places.IsEmpty())
	{
		OutProblem = TEXT("Die Karte hat weder Strassen noch einen Strassenblock");
		return false;
	}
	const FScopedTransaction Transaction(NSLOCTEXT("SLEditor", "BuildLamps", "Laternen aufstellen"));
	DestroyOldLamps(World);
	for (FSLLampPlace& Place : Places)
	{
		if (!SettleFoot(World, Place.Foot))
		{
			continue;
		}
		ASLStreetLamp* const Lamp = World.SpawnActor<ASLStreetLamp>(Place.bSodium ? Classes.Sodium : Classes.Led, Place.Foot);
		if (Lamp == nullptr)
		{
			OutProblem = TEXT("Der Editor legt keinen Actor an");
			return false;
		}
		++OutLampCount;
		Lamp->SetActorLabel(FString::Printf(TEXT("Laterne_%04d"), OutLampCount));
		Lamp->SetFolderPath(LampFolder);
		Lamp->Tags.Add(FSLPlantSite::PostTag);
	}
	if (!BuildGrid(World, Settings))
	{
		OutProblem = TEXT("Der Editor legt das Stromnetz nicht an");
		return false;
	}
	return true;
}

bool USLLampTool::BuildFromAssets(UWorld& World, int32& OutLampCount, FString& OutProblem)
{
	const USLNightLightSettings* const Settings = FSLNightLightAssets::LoadSettings();
	const FClasses Classes = { FSLNightLightAssets::LoadLampClass(/*bSodium*/ false), FSLNightLightAssets::LoadLampClass(/*bSodium*/ true) };
	if (Settings == nullptr || Classes.Led == nullptr || Classes.Sodium == nullptr)
	{
		OutLampCount = 0;
		OutProblem = TEXT("Laternen fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");
		return false;
	}
	return Build(World, Classes, *Settings, OutLampCount, OutProblem);
}

void USLLampTool::RunFromMenu()
{
	RunLampBuild(GEditor != nullptr ? GEditor->GetEditorWorldContext().World() : nullptr);
}
