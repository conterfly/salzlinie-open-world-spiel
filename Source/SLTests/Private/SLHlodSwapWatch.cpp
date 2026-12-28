#include "SLHlodSwapWatch.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "WorldPartition/HLOD/HLODRuntimeSubsystem.h"
#include "WorldPartition/HLOD/IWorldPartitionHLODObject.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "WorldPartition/WorldPartitionRuntimeHash.h"

namespace
{
	/** Kürzer als die Ladeentfernung der nächsten Fernmodelle, damit sie hier immer geladen sind. */
	constexpr double WatchRadiusCm = 200000.0;

	bool IsAnyVisible(const TArray<IWorldPartitionHLODObject*>& Objects)
	{
		return Objects.ContainsByPredicate([](const IWorldPartitionHLODObject* Object)
		{
			const AActor* const Actor = Object != nullptr ? Cast<AActor>(Object->GetUObject()) : nullptr;
			return Actor != nullptr && Actor->GetRootComponent() != nullptr && Actor->GetRootComponent()->IsVisible();
		});
	}
}

void FSLHlodSwapWatch::Update(UWorld& World, const FVector& Center)
{
	const UWorldPartitionHLODRuntimeSubsystem* const Models = World.GetSubsystem<UWorldPartitionHLODRuntimeSubsystem>();
	const UWorldPartition* const Partition = World.GetWorldPartition();
	if (Models == nullptr || Partition == nullptr || Partition->RuntimeHash == nullptr)
	{
		return;
	}
	Partition->RuntimeHash->ForEachStreamingCells([this, Models, &Center](const UWorldPartitionRuntimeCell* Cell)
	{
		if (Cell->GetIsHLOD() || FVector::DistSquared2D(Cell->GetContentBounds().GetCenter(), Center) > FMath::Square(WatchRadiusCm))
		{
			return true;
		}
		const TArray<IWorldPartitionHLODObject*>& Objects = Models->GetHLODObjectsForCell(Cell);
		const FGuid Id = Cell->GetGuid();
		if (Objects.IsEmpty() && !GapFrames.Contains(Id))
		{
			return true;
		}
		const bool bVisible = Cell->GetCurrentState() == EWorldPartitionRuntimeCellState::Activated;
		if (const bool* const bWasVisible = CellVisible.Find(Id))
		{
			SwapCount += *bWasVisible != bVisible ? 1 : 0;
		}
		CellVisible.Add(Id, bVisible);

		int32& Gap = GapFrames.FindOrAdd(Id);
		Gap = bVisible || IsAnyVisible(Objects) ? 0 : Gap + 1;
		LongestGap = FMath::Max(LongestGap, Gap);
		return true;
	});
}
