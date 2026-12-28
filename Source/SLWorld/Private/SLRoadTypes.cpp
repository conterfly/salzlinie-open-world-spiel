#include "SLRoadTypes.h"

#include "Misc/Crc.h"
#include "UObject/Class.h"
#include "UObject/PropertyPortFlags.h"

namespace
{
	/** Über alle UPROPERTY-Felder, damit kein neues vergessen wird. */
	template <typename RecordType>
	uint32 MakeKey(const RecordType& Record)
	{
		FString Text;
		RecordType::StaticStruct()->ExportText(Text, &Record, nullptr, nullptr, PPF_None, nullptr);
		return FCrc::StrCrc32(*Text);
	}
}

double FSLRoadProfile::GetLaneOffsetCm(int32 Lane) const
{
	if (bOneWay)
	{
		return (Lane + 0.5 - LaneCount / 2.0) * LaneWidthCm;
	}
	const double FromMiddleCm = MedianWidthCm / 2.0 + (Lane % LaneCount + 0.5) * LaneWidthCm;
	return IsForward(Lane) ? FromMiddleCm : -FromMiddleCm;
}

double FSLRoadProfile::GetHalfWidthCm() const
{
	return (GetTotalLaneCount() * LaneWidthCm + (bOneWay ? 0.0 : MedianWidthCm)) / 2.0 + ParkingWidthCm + ShoulderWidthCm;
}

bool FSLRoadProfile::Matches(const FSLRoadProfile& Other) const
{
	return LaneCount == Other.LaneCount && bOneWay == Other.bOneWay && LaneWidthCm == Other.LaneWidthCm
		&& (bOneWay || MedianWidthCm == Other.MedianWidthCm);
}

FVector FSLJunctionArm::GetDirection() const
{
	const double Yaw = FMath::DegreesToRadians(YawDeg);
	return FVector(FMath::Cos(Yaw), FMath::Sin(Yaw), 0.0);
}

void FSLJunctionRecord::SortArms()
{
	for (FSLJunctionArm& Arm : Arms)
	{
		Arm.YawDeg = FRotator::ClampAxis(Arm.YawDeg);
	}
	Arms.StableSort([](const FSLJunctionArm& A, const FSLJunctionArm& B) { return A.YawDeg < B.YawDeg; });
}

uint32 FSLJunctionRecord::GetKey() const
{
	return MakeKey(*this);
}

uint32 FSLRoadRecord::GetKey() const
{
	return MakeKey(*this);
}
