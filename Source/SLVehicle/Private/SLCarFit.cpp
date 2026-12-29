#include "SLCarFit.h"
#include "SLLog.h"
#include "SLSeatLayout.h"
#include "SLVehiclePhys.h"
#include "SLVehicleUnits.h"

namespace
{
	/** Weicht ein Maß stärker ab, ist eher ein falscher Knochen erkannt als ein so anderes Auto gebaut. */
	constexpr double MaxChangeFactor = 1.4;

	const FSLCarBone* FindPlace(TConstArrayView<FSLCarBone> Bones, FName Name)
	{
		return Name.IsNone() ? nullptr : Bones.FindByPredicate([Name](const FSLCarBone& Bone) { return Bone.Name == Name; });
	}

	void Replace(float& Value, double NewValue, const TCHAR* Label)
	{
		if (NewValue > Value * MaxChangeFactor || NewValue < Value / MaxChangeFactor)
		{
			UE_LOG(LogSLVehicle, Warning, TEXT("Modell und Kennwerte passen nicht zusammen: %s ist im Modell %.2f, in DA_VehiclePhys %.2f. Es bleibt beim Kennwert"), Label, NewValue, Value);
			return;
		}
		Value = static_cast<float>(NewValue);
	}
}

FSLCarFit FSLCarFit::Find(TConstArrayView<FSLCarBone> Bones, const FSLCarBones& Names)
{
	FSLCarFit Fit;
	constexpr int32 WheelCount = 4;
	const FSLCarBone* Wheels[WheelCount] = {};
	for (int32 Index = 0; Index < WheelCount; ++Index)
	{
		Wheels[Index] = Names.Wheels.IsValidIndex(Index) ? FindPlace(Bones, Names.Wheels[Index]) : nullptr;
		if (Wheels[Index] == nullptr)
		{
			return Fit;
		}
		// Das Modell steht auf der Straße, also ist die Höhe der Radmitte der Halbmesser.
		Fit.RadiusCm += Wheels[Index]->PlaceCm.Z / WheelCount;
	}
	const double FrontX = (Wheels[0]->PlaceCm.X + Wheels[1]->PlaceCm.X) / 2.0;
	const double RearX = (Wheels[2]->PlaceCm.X + Wheels[3]->PlaceCm.X) / 2.0;
	Fit.bHasWheels = true;
	Fit.ShiftCm = -(FrontX + RearX) / 2.0;
	Fit.WheelbaseCm = FrontX - RearX;
	Fit.FrontTrackCm = Wheels[1]->PlaceCm.Y - Wheels[0]->PlaceCm.Y;
	Fit.RearTrackCm = Wheels[3]->PlaceCm.Y - Wheels[2]->PlaceCm.Y;
	return Fit;
}

void FSLCarFit::ApplyTo(USLVehiclePhys& Phys, const FBox& BodyCm) const
{
	if (!bHasWheels)
	{
		return;
	}
	const float OldRadiusCm = Phys.WheelRadiusCm;
	Replace(Phys.WheelbaseM, WheelbaseCm / SLVehicleUnits::CmPerM, TEXT("Radstand"));
	Replace(Phys.FrontTrackM, FrontTrackCm / SLVehicleUnits::CmPerM, TEXT("Spur vorn"));
	Replace(Phys.RearTrackM, RearTrackCm / SLVehicleUnits::CmPerM, TEXT("Spur hinten"));
	Replace(Phys.WheelRadiusCm, RadiusCm, TEXT("Radhalbmesser"));

	// Gleiches Tempo je Drehzahl und gleiche Bremskraft am Boden, auch mit anderer Radgröße.
	const float Factor = Phys.WheelRadiusCm / OldRadiusCm;
	Phys.FinalDriveFactor *= Factor;
	Phys.FrontBrakeNm *= Factor;
	Phys.RearBrakeNm *= Factor;
	Phys.HandbrakeNm *= Factor;

	if (BodyCm.IsValid)
	{
		const FVector SizeM = BodyCm.GetSize() / SLVehicleUnits::CmPerM;
		Replace(Phys.LengthM, SizeM.X, TEXT("Laenge"));
		Replace(Phys.WidthM, SizeM.Y, TEXT("Breite"));
		Replace(Phys.HeightM, SizeM.Z, TEXT("Hoehe"));
	}
}

void FSLCarFit::ApplyTo(USLSeatLayout& Layout, TConstArrayView<FSLCarBone> Bones, const FSLCarBones& Names)
{
	for (int32 Index = 0; Index < Layout.Doors.Num() && Index < Names.Doors.Num(); ++Index)
	{
		if (const FSLCarBone* const Bone = FindPlace(Bones, Names.Doors[Index]))
		{
			// Die Höhe des Knochens sagt nichts über die Unterkante der Tür.
			FSLDoorSpec& Door = Layout.Doors[Index];
			const FVector Move(Bone->PlaceCm.X - Door.HingeCm.X, Bone->PlaceCm.Y - Door.HingeCm.Y, 0.0);
			Door.HingeCm += Move;
			Door.HandleCm += Move;
			Door.StandCm += Move;
		}
	}
}
