#include "SLRoadPlan.h"

#include "Misc/Paths.h"
#include "SLCsvStructList.h"
#include "SLLog.h"
#include "UObject/Package.h"

namespace
{
	bool HasGaps(const USLRoadPlan& Plan)
	{
		bool bHasGaps = false;
		for (const FSLPlannedArm& Arm : Plan.Arms)
		{
			if (!Plan.Junctions.ContainsByPredicate([&Arm](const FSLPlannedJunction& Junction) { return Junction.Name == Arm.Junction; }))
			{
				UE_LOG(LogSLEditor, Error, TEXT("SLPlannedArms.csv: Kreuzung %s gibt es nicht"), *Arm.Junction.ToString());
				bHasGaps = true;
			}
		}
		for (const FSLPlannedRoad& Road : Plan.Roads)
		{
			if (Plan.GetKnots(Road.Name).Num() < 2)
			{
				UE_LOG(LogSLEditor, Error, TEXT("SLPlannedPoints.csv: %s braucht mindestens zwei Punkte"), *Road.Name.ToString());
				bHasGaps = true;
			}
		}
		return bHasGaps;
	}
}

USLRoadPlan* USLRoadPlan::Load()
{
	const FString Folder = FPaths::ProjectDir() / TEXT("SourceData/011_Strassennetz");
	USLRoadPlan* const Plan = NewObject<USLRoadPlan>(GetTransientPackage());
	const bool bRead = FSLCsvStructList::ReadFile(Folder / TEXT("SLPlannedJunctions.csv"), *Plan, GET_MEMBER_NAME_CHECKED(USLRoadPlan, Junctions))
		&& FSLCsvStructList::ReadFile(Folder / TEXT("SLPlannedArms.csv"), *Plan, GET_MEMBER_NAME_CHECKED(USLRoadPlan, Arms))
		&& FSLCsvStructList::ReadFile(Folder / TEXT("SLPlannedRoads.csv"), *Plan, GET_MEMBER_NAME_CHECKED(USLRoadPlan, Roads))
		&& FSLCsvStructList::ReadFile(Folder / TEXT("SLPlannedPoints.csv"), *Plan, GET_MEMBER_NAME_CHECKED(USLRoadPlan, Points))
		&& FSLCsvStructList::ReadFile(Folder / TEXT("SLPlannedBlocks.csv"), *Plan, GET_MEMBER_NAME_CHECKED(USLRoadPlan, Blocks));
	return bRead && !HasGaps(*Plan) ? Plan : nullptr;
}

TArray<FSLRoadKnot> USLRoadPlan::GetKnots(FName Road) const
{
	TArray<FSLRoadKnot> Knots;
	for (const FSLPlannedPoint& Point : Points)
	{
		if (Point.Road == Road)
		{
			FSLRoadKnot& Knot = Knots.AddDefaulted_GetRef();
			Knot.Position = FVector(Point.XM, Point.YM, Point.ZM) * 100.0;
			Knot.ArriveTangent = FVector(Point.TangentXM, Point.TangentYM, Point.TangentZM) * 100.0;
			Knot.LeaveTangent = Knot.ArriveTangent;
		}
	}
	return Knots;
}
