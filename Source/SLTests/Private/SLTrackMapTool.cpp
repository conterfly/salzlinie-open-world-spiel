#include "SLTrackMapTool.h"

FVector FSLTrackMapTool::GetLocation(double Share01)
{
	constexpr double RoadMiddleCm = FSLStreetDims::BlockWidthCm / 2.0 + FSLStreetDims::SidewalkWidthCm + FSLStreetDims::RoadWidthCm / 2.0;
	return FVector((Share01 - 0.5) * LengthCm, RoadMiddleCm, 150.0);
}

#if WITH_EDITOR

#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"
#include "SLBlockTool.h"
#include "SLBuildingDef.h"
#include "SLLightAssets.h"
#include "SLLightTool.h"
#include "SLMapTool.h"
#include "SLPartitionAssets.h"
#include "SLPartitionSetup.h"
#include "SLStreamingSettings.h"
#include "WorldPartition/HLOD/HLODLayer.h"

namespace
{
	void RunCreateTrack(const TArray<FString>& Arguments)
	{
		USLMapTool::RunCommand(FSLTrackMapTool::MapPackageName, Arguments, [](FString& OutProblem)
		{
			return USLMapTool::CreateNew(FSLTrackMapTool::MapPackageName, /*bPartitioned*/ true, &FSLTrackMapTool::Fill, OutProblem);
		});
	}

	const FAutoConsoleCommand CreateTrackCommand(
		TEXT("sl.Map.CreateTrack"),
		TEXT("Legt die 10 km lange Teststrecke L_Test_010 an, wenn es sie noch nicht gibt. Quit beendet danach den Editor"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&RunCreateTrack));
}

bool FSLTrackMapTool::Fill(UWorld& World, FString& OutProblem)
{
	const USLStreamingSettings* const Settings = FSLPartitionAssets::LoadSettings();
	const TArray<UHLODLayer*> Models = Settings != nullptr ? FSLPartitionAssets::LoadDistanceModels(*Settings) : TArray<UHLODLayer*>();
	const TArray<const USLBuildingDef*> Buildings = USLBlockTool::LoadBuildings();
	UClass* const SkyRigClass = FSLLightAssets::LoadSkyRigClass();
	if (Models.IsEmpty() || Buildings.IsEmpty() || SkyRigClass == nullptr)
	{
		OutProblem = TEXT("Assets fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");
		return false;
	}
	if (!FSLPartitionSetup::ApplyGrids(World, *Settings, Models, OutProblem) || !USLLightTool::SetUp(World, *SkyRigClass, OutProblem))
	{
		return false;
	}

	for (int32 Index = 0; Index < BlockCount; ++Index)
	{
		const FVector Center((Index - (BlockCount - 1) / 2.0) * PitchCm, 0.0, 0.0);
		if (USLBlockTool::Place(World, Center, Buildings, FString::Printf(TEXT("Block_%02d"), Index + 1), OutProblem) == nullptr)
		{
			return false;
		}
	}

	APlayerStart* const Start = World.SpawnActor<APlayerStart>(GetLocation(0.0), FRotator::ZeroRotator);
	if (Start == nullptr)
	{
		OutProblem = TEXT("Der Editor legt keinen PlayerStart an");
		return false;
	}
	Start->SetIsSpatiallyLoaded(false);
	FSLPartitionSetup::AssignActors(World, *Settings);
	return true;
}

#endif
