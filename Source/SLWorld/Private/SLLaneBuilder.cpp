#include "SLLaneBuilder.h"

#include "SLLog.h"
#include "SLRoadGraphBuilder.h"
#if WITH_EDITOR
#include "ZoneGraphDelegates.h"
#include "ZoneGraphSettings.h"
#include "ZoneShapeComponent.h"
#endif

const FName USLLaneBuilder::TurnProfile = TEXT("SL_Turn");

TArray<FSLZoneLane> USLLaneBuilder::MakeZoneLanes(const FSLRoadProfile& Profile)
{
	TArray<FSLZoneLane> Lanes;
	const auto AddStrip = [&Lanes](double WidthCm)
	{
		if (WidthCm > 0.0)
		{
			Lanes.Add({ WidthCm });
		}
	};
	const double SideCm = Profile.ParkingWidthCm + Profile.ShoulderWidthCm;
	AddStrip(SideCm);
	for (int32 Lane = 0; Lane < Profile.LaneCount; ++Lane)
	{
		Lanes.Add({ Profile.LaneWidthCm, /*Direction*/ 1, Profile.Uses });
	}
	if (!Profile.bOneWay)
	{
		AddStrip(Profile.MedianWidthCm);
		for (int32 Lane = 0; Lane < Profile.LaneCount; ++Lane)
		{
			Lanes.Add({ Profile.LaneWidthCm, /*Direction*/ -1, Profile.Uses });
		}
	}
	AddStrip(SideCm);
	return Lanes;
}

#if WITH_EDITOR
namespace
{
	const FZoneLaneProfile* FindZoneProfile(FName Name)
	{
		return GetDefault<UZoneGraphSettings>()->GetLaneProfiles().FindByPredicate([Name](const FZoneLaneProfile& Entry) { return Entry.Name == Name; });
	}

	int32 GetDirection(EZoneLaneDirection Direction)
	{
		return Direction == EZoneLaneDirection::Forward ? 1 : Direction == EZoneLaneDirection::Backward ? -1 : 0;
	}
}

bool USLLaneBuilder::Write(UZoneShapeComponent& Shape, TConstArrayView<FVector> Line, FName ZoneProfile, const FSLRoadRules& Rules)
{
	const FZoneLaneProfile* const Found = FindZoneProfile(ZoneProfile);
	if (Found == nullptr)
	{
		UE_LOG(LogSLWorld, Error, TEXT("Lane Profile %s fehlt in Config/DefaultPlugins.ini"), *ZoneProfile.ToString());
		return false;
	}
	const FTransform& Origin = Shape.GetComponentTransform();
	TArray<FZoneShapePoint>& Points = Shape.GetMutablePoints();
	Points.Reset();
	for (const FVector& Place : FSLRoadGraphBuilder::Simplify(TArray<FVector>(Line), Rules.LaneErrorCm))
	{
		Points.Add(FZoneShapePoint(Origin.InverseTransformPosition(Place)));
	}
	Shape.SetShapeType(FZoneShapeType::Spline);
	Shape.SetCommonLaneProfile(FZoneLaneProfileRef(*Found));
	Shape.UpdateShape();
	return true;
}

TArray<FString> USLLaneBuilder::FindProblems(const FSLRoadProfile& Profile)
{
	const FString Name = Profile.ZoneProfile.ToString();
	const FZoneLaneProfile* const Found = FindZoneProfile(Profile.ZoneProfile);
	if (Found == nullptr)
	{
		return { FString::Printf(TEXT("Lane Profile %s fehlt in Config/DefaultPlugins.ini"), *Name) };
	}
	const TArray<FSLZoneLane> Expected = MakeZoneLanes(Profile);
	if (Expected.Num() != Found->Lanes.Num())
	{
		return { FString::Printf(TEXT("%s hat %d Streifen, der Strassentyp braucht %d"), *Name, Found->Lanes.Num(), Expected.Num()) };
	}
	TArray<FString> Problems;
	for (int32 Index = 0; Index < Expected.Num(); ++Index)
	{
		const FZoneLaneDesc& Lane = Found->Lanes[Index];
		const bool bSameUses = Expected[Index].Direction == 0 || Lane.Tags.GetValue() == static_cast<uint32>(Expected[Index].Uses);
		if (!FMath::IsNearlyEqual(Lane.Width, Expected[Index].WidthCm, 0.1) || GetDirection(Lane.Direction) != Expected[Index].Direction || !bSameUses)
		{
			Problems.Add(FString::Printf(TEXT("%s, Streifen %d: %.0f cm, Richtung %d, Tags %u. Noetig sind %.0f cm, %d, %u"), *Name, Index, Lane.Width,
				GetDirection(Lane.Direction), Lane.Tags.GetValue(), Expected[Index].WidthCm, Expected[Index].Direction, static_cast<uint32>(Expected[Index].Uses)));
		}
	}
	return Problems;
}

void USLLaneBuilder::RequestRebuild()
{
	UE::ZoneGraphDelegates::OnZoneGraphRequestRebuild.Broadcast();
}
#endif
