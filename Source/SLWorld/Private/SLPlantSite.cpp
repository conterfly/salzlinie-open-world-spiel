#include "SLPlantSite.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "SLBuildingTypes.h"
#include "SLRoadGraphSubsystem.h"
#include "SLStreetBlock.h"

const FName FSLPlantSite::PostTag(TEXT("SLStreetPost"));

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
	for (TActorIterator<AActor> It(&World); It; ++It)
	{
		const FVector2D Place(It->GetActorLocation());
		if (It->ActorHasTag(PostTag) && Reach.IsInside(Place))
		{
			Site.Posts.Add(Place);
		}
	}
	return Site;
}

void FSLPlantSite::RemoveNearPosts(TArray<FSLPlantSpot>& Spots) const
{
	/** Der Ausleger soll nicht im Stamm stecken und der Gehweg dazwischen frei bleiben. */
	constexpr double GapCm = 250.0;
	Spots.RemoveAll([this](const FSLPlantSpot& Spot)
	{
		return Posts.ContainsByPredicate([&Spot](const FVector2D& Post) { return FVector2D::Distance(Post, FVector2D(Spot.Location)) < GapCm; });
	});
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
