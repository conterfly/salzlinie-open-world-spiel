#include "SLPlantSite.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "SLBuildingTypes.h"
#include "SLRoadGraphSubsystem.h"
#include "SLStreetBlock.h"

FSLPlantSite FSLPlantSite::Collect(const UWorld& World, const FBox2D& Area, double ReachCm)
{
	FSLPlantSite Site;
	if (const USLRoadGraphSubsystem* const Roads = World.GetSubsystem<USLRoadGraphSubsystem>())
	{
		Site.Clearings.SetRoads(Roads->GetGraph());
	}
	const FBox2D Reach = Area.ExpandBy(ReachCm);
	for (TActorIterator<ASLPartActor> It(&World); It; ++It)
	{
		// Gehwege und Bauteile ohne Kollision zählen mit, dort soll auch nichts wachsen.
		const FBox Local = It->CalculateComponentsBoundingBoxInLocalSpace(/*bNonColliding*/ true);
		const FTransform Frame = It->GetActorTransform();
		const FBox Bounds = Local.TransformBy(Frame);
		if (!Local.IsValid || !Reach.Intersect(FBox2D(FVector2D(Bounds.Min), FVector2D(Bounds.Max))))
		{
			continue;
		}
		Site.Clearings.AddBlock(Frame, Local);
		if (It->IsA<ASLStreetBlock>())
		{
			AddCurbs(Frame, Site.Curbs);
		}
	}
	return Site;
}

void FSLPlantSite::AddCurbs(const FTransform& Block, TArray<FSLPlantCurb>& OutCurbs)
{
	using FBlockDims = FSLStreetDims;
	const double HalfX = FBlockDims::BlockLengthCm / 2.0 + FBlockDims::SidewalkWidthCm;
	const double HalfY = FBlockDims::BlockWidthCm / 2.0 + FBlockDims::SidewalkWidthCm;
	const FVector Corners[] =
	{
		FVector(-HalfX, -HalfY, FBlockDims::CurbHeightCm), FVector(HalfX, -HalfY, FBlockDims::CurbHeightCm),
		FVector(HalfX, HalfY, FBlockDims::CurbHeightCm), FVector(-HalfX, HalfY, FBlockDims::CurbHeightCm)
	};
	constexpr int32 CornerCount = UE_ARRAY_COUNT(Corners);
	for (int32 Side = 0; Side < CornerCount; ++Side)
	{
		FSLPlantCurb& Curb = OutCurbs.AddDefaulted_GetRef();
		Curb.Start = Block.TransformPosition(Corners[Side]);
		Curb.End = Block.TransformPosition(Corners[(Side + 1) % CornerCount]);
		Curb.Inward = (Block.GetLocation() - (Curb.Start + Curb.End) / 2.0).GetSafeNormal2D();
	}
}
