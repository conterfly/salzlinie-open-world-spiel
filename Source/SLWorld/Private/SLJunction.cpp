#include "SLJunction.h"

#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "SLJunctionShape.h"
#include "SLLaneBuilder.h"
#include "SLLog.h"
#include "SLRoadGraphBuilder.h"
#include "SLRoadMeshBuilder.h"
#include "SLRoadNetwork.h"
#include "SLRoadSettings.h"
#include "SLRoadSpline.h"
#include "SLRoadType.h"
#include "SLTrafficLight.h"

namespace
{
	/** Eine neue Kreuzung hat vier Arme im rechten Winkel. */
	constexpr int32 StartArmCount = 4;
}

ASLJunction::ASLJunction()
{
	for (int32 Arm = 0; Arm < StartArmCount; ++Arm)
	{
		Arms.AddDefaulted_GetRef().YawDeg = 360.0f / StartArmCount * Arm;
	}
}

void ASLJunction::Destroyed()
{
	for (ASLTrafficLight* const Light : FindLights())
	{
		Light->Destroy();
	}
	Super::Destroyed();
}

FSLJunctionRecord ASLJunction::MakeRecord(const USLRoadSettings& Settings) const
{
	FSLJunctionRecord Record;
#if WITH_EDITOR
	Record.Id = GetActorGuid();
	Record.Name = GetActorLabel();
#endif
	Record.Position = GetActorLocation();
	Record.bHasLights = bHasLights;
	Record.OffsetSec = bHasLights ? LightOffsetSec : 0.0;
	for (const FSLJunctionArmSetup& Setup : Arms)
	{
		FSLJunctionArm& Arm = Record.Arms.AddDefaulted_GetRef();
		const USLRoadType* const Type = Setup.RoadType != nullptr ? Setup.RoadType.Get() : Settings.DefaultType.Get();
		Arm.Profile = Type != nullptr ? Type->MakeProfile() : FSLRoadProfile();
		Arm.YawDeg = GetActorRotation().Yaw + Setup.YawDeg;
		Arm.bInbound = Setup.bInbound;
		Arm.bSidewalk = Setup.bSidewalk;
	}
	Record.SortArms();
	return Record;
}

TArray<ASLTrafficLight*> ASLJunction::FindLights() const
{
	TArray<AActor*> Attached;
	GetAttachedActors(Attached);
	TArray<ASLTrafficLight*> Lights;
	for (AActor* const Actor : Attached)
	{
		if (ASLTrafficLight* const Light = Cast<ASLTrafficLight>(Actor))
		{
			Lights.Add(Light);
		}
	}
	return Lights;
}

#if WITH_EDITOR
uint32 ASLJunction::MakeKey(const USLRoadSettings& Settings) const
{
	return MakeRecord(Settings).GetKey();
}

void ASLJunction::SetUp(const TArray<FSLJunctionArmSetup>& InArms, bool bInHasLights, float InLightOffsetSec)
{
	Modify();
	Arms = InArms;
	bHasLights = bInHasLights;
	LightOffsetSec = InLightOffsetSec;
}

uint32 ASLJunction::Build(ASLRoadNetwork& Network, const USLRoadSettings& Settings)
{
	const FSLRoadRules Rules = Settings.MakeRules();
	const FSLJunctionRecord Record = MakeRecord(Settings);
	const FSLJunctionRecord* const Known = Network.GetJunctions().FindByPredicate([&Record](const FSLJunctionRecord& Entry) { return Entry.Id == Record.Id; });
	const FSLJunctionRecord Old = Known != nullptr ? *Known : FSLJunctionRecord();
	Network.Set(Record);

	FSLJunctionShape Shape;
	FString Problem;
	if (!Shape.Make(Record, Rules, Problem))
	{
		// Der letzte Stand bleibt stehen, bis die Arme wieder passen.
		UE_LOG(LogSLWorld, Warning, TEXT("%s: %s"), *GetActorLabel(), *Problem);
		return Record.GetKey();
	}
	TArray<TArray<FVector>> Lines;
	for (const FSLJunctionLane& Lane : Shape.Lanes)
	{
		Lines.Add(Lane.Points);
	}
	WriteMeshes(USLRoadMeshBuilder::BuildJunction(Shape, Record), USLRoadMeshBuilder::BuildCorners(Shape, Record), Record.Arms[0].Profile.Surface, Settings);
	WriteLanes(Lines, USLLaneBuilder::TurnProfile, Rules);
	PlaceLights(Record, Shape, Settings);
	MoveRoads(Old, Record, Rules);
	return Record.GetKey();
}

void ASLJunction::MoveRoads(const FSLJunctionRecord& Old, const FSLJunctionRecord& New, const FSLRoadRules& Rules)
{
	const TArray<FSLRoadSocket> OldSockets = FSLRoadGraphBuilder::FindSockets({}, { Old }, Rules);
	const TArray<FSLRoadSocket> NewSockets = FSLRoadGraphBuilder::FindSockets({}, { New }, Rules);
	if (OldSockets.Num() != NewSockets.Num())
	{
		return;
	}
	for (TActorIterator<ASLRoadSpline> It(GetWorld()); It; ++It)
	{
		bool bMoved = false;
		for (const bool bIsEnd : { false, true })
		{
			const int32 LastPoint = It->GetSpline().GetNumberOfSplinePoints() - 1;
			const FVector End = It->GetSpline().GetLocationAtSplinePoint(bIsEnd ? LastPoint : 0, ESplineCoordinateSpace::World);
			const int32 Arm = OldSockets.IndexOfByPredicate([&](const FSLRoadSocket& Socket) { return FVector::Dist(Socket.Position, End) <= Rules.JoinCm; });
			if (Arm != INDEX_NONE && !NewSockets[Arm].Position.Equals(End, 0.01))
			{
				It->AttachEnd(bIsEnd, NewSockets[Arm]);
				bMoved = true;
			}
		}
		if (bMoved)
		{
			It->Rebuild(/*bForce*/ false);
		}
	}
}

void ASLJunction::PlaceLights(const FSLJunctionRecord& Record, const FSLJunctionShape& Shape, const USLRoadSettings& Settings)
{
	TArray<ASLTrafficLight*> Lights = FindLights();
	for (int32 Arm = 0; Arm < Record.Arms.Num(); ++Arm)
	{
		if (!Record.bHasLights || Record.Arms[Arm].GetInLaneCount() == 0)
		{
			continue;
		}
		const FVector Foot = Shape.GetLightPlace(Arm);
		// Die Lampen zeigen den ankommenden Autos entgegen.
		const FRotator Facing = Shape.Arms[Arm].Direction.Rotation();
		ASLTrafficLight* Light = Lights.IsEmpty() ? nullptr : Lights.Pop();
		if (Light == nullptr)
		{
			UClass* const Class = Settings.LightClass != nullptr ? Settings.LightClass.Get() : ASLTrafficLight::StaticClass();
			Light = GetWorld()->SpawnActor<ASLTrafficLight>(Class, Foot, Facing);
			if (Light == nullptr)
			{
				UE_LOG(LogSLWorld, Error, TEXT("%s: Der Editor legt keine Ampel an"), *GetActorLabel());
				return;
			}
			// Angehängt lädt sie im World Partition immer mit der Kreuzung, dafür brauchen beide dasselbe Raster.
			Light->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
			Light->SetRuntimeGrid(GetRuntimeGrid());
			Light->SetFolderPath(GetFolderPath());
		}
		Light->SetActorLocationAndRotation(Foot, Facing);
		Light->SetActorLabel(FString::Printf(TEXT("%s_Light_%d"), *GetActorLabel(), Arm));
		Light->SetUp(Record.Id, Arm, Settings);
	}
	for (ASLTrafficLight* const Extra : Lights)
	{
		Extra->Destroy();
	}
}
#endif
