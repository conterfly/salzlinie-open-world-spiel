#include "SLRoadType.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

FSLRoadProfile USLRoadType::MakeProfile() const
{
	FSLRoadProfile Profile;
	// Aus RoadType.Highway wird SL_Highway.
	FString Domain;
	FString Name;
	Id.ToString().Split(TEXT("."), &Domain, &Name);
	Profile.ZoneProfile = FName(*(TEXT("SL_") + Name));
	Profile.Kind = Kind;
	Profile.LaneCount = LaneCount;
	Profile.bOneWay = bOneWay;
	Profile.bHasMarkings = bHasMarkings;
	Profile.LaneWidthCm = LaneWidthCm;
	Profile.MedianWidthCm = MedianWidthCm;
	Profile.ParkingWidthCm = ParkingWidthCm;
	Profile.ShoulderWidthCm = ShoulderWidthCm;
	Profile.SpeedKmh = SpeedKmh;
	Profile.MinRadiusCm = MinRadiusM * 100.0;
	Profile.MaxGrade01 = MaxGradePct / 100.0;
	Profile.DashCm = DashLengthM * 100.0;
	Profile.DashGapCm = DashGapM * 100.0;
	Profile.Surface = Surface;
	Profile.Uses = ESLLaneUse::None;
	for (const ESLLaneUse Use : Uses)
	{
		Profile.Uses |= Use;
	}
	return Profile;
}

#if WITH_EDITOR
EDataValidationResult USLRoadType::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	const FSLRoadProfile Profile = MakeProfile();
	if (MinRadiusM * 100.0f <= Profile.GetHalfWidthCm())
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("MinRadiusM: Die Innenseite einer Kurve mit %.0f m haette keine Breite mehr"), MinRadiusM)));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
