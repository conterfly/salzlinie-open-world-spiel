#include "SLEntrySpace.h"

#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/SLWaterQuery.h"
#include "SLSeatLayout.h"
#include "SLServices.h"
#include "SLVehicle.h"
#include "SLVehicleHull.h"
#include "SLVehicleSeatComponent.h"

namespace
{
	/** Weiter neben der Tür wird nicht gemessen. */
	constexpr double MaxSpaceCm = 130.0;

	/** Luft zwischen offener Tür und Wand. */
	constexpr double DoorGapCm = 5.0;

	/** Bordsteine und kleine Stufen zählen nicht als Hindernis. */
	constexpr double StepCm = 25.0;

	/** So hoch darf der Boden neben dem Auto über seinen Rädern liegen. */
	constexpr double MaxRiseCm = 60.0;

	/** Abstand der Körpermitte zum Auto auf dem Weg herum, dazu die Reserve, ab der ein Weg das Auto streift. */
	constexpr double WalkGapCm = 42.0;
	constexpr double TouchGapCm = 30.0;

	/** Abstand der Körpermitte zum Auto beim Klettern aus dem Fenster. */
	constexpr double ClimbGapCm = 55.0;

	constexpr int32 CornerCount = 4;

	/** Weg um das Auto, im Raum des Autos. */
	struct FSLWay
	{
		double LengthCm = 0.0;
		TArray<FVector, TInlineAllocator<CornerCount + 1>> Points;
	};

	bool Crosses(const FBox& Box, const FVector& From, const FVector& To)
	{
		const FVector Way = To - From;
		return !Way.IsNearlyZero() && FMath::LineBoxIntersection(Box, From, To, Way);
	}

	/** Alle Wege von Start nach End, die das Auto nicht streifen, der kürzeste zuerst. */
	TArray<FSLWay> FindWays(const FBox& Footprint, const FVector& Start, const FVector& End)
	{
		const FBox Walk = Footprint.ExpandBy(FVector(WalkGapCm, WalkGapCm, 0.0));
		FBox Core = Footprint;
		Core.Min.Z = -1.0;
		Core.Max.Z = 1.0;
		const FBox Touch = Core.ExpandBy(FVector(TouchGapCm, TouchGapCm, 0.0));
		const FVector Corners[CornerCount] = {
			FVector(Walk.Max.X, Walk.Max.Y, 0.0), FVector(Walk.Min.X, Walk.Max.Y, 0.0),
			FVector(Walk.Min.X, Walk.Min.Y, 0.0), FVector(Walk.Max.X, Walk.Min.Y, 0.0)
		};

		TArray<FSLWay> Ways;
		// Steht die Figur schon nah am Blech, führt jeder Weg zuerst davon weg.
		const FBox& StartBox = Touch.IsInsideOrOn(Start) ? Core : Touch;
		if (!Crosses(Touch, Start, End))
		{
			FSLWay& Direct = Ways.AddDefaulted_GetRef();
			Direct.LengthCm = FVector::Dist(Start, End);
			Direct.Points.Add(End);
		}
		for (int32 First = 0; First < CornerCount; ++First)
		{
			if (Crosses(StartBox, Start, Corners[First]))
			{
				continue;
			}
			for (const int32 Direction : { 1, CornerCount - 1 })
			{
				FSLWay Way;
				FVector Last = Start;
				for (int32 Count = 0; Count < CornerCount - 1; ++Count)
				{
					const FVector& Corner = Corners[(First + Count * Direction) % CornerCount];
					Way.LengthCm += FVector::Dist(Last, Corner);
					Way.Points.Add(Corner);
					Last = Corner;
					if (!Crosses(Touch, Corner, End))
					{
						Way.LengthCm += FVector::Dist(Corner, End);
						Way.Points.Add(End);
						Ways.Add(Way);
						break;
					}
				}
			}
		}
		Ways.StableSort([](const FSLWay& Left, const FSLWay& Right) { return Left.LengthCm < Right.LengthCm; });
		return Ways;
	}
}

FSLEntrySpace::FSLEntrySpace(const ASLVehicle& InVehicle, const ACharacter& InCharacter)
	: Vehicle(InVehicle)
	, Character(InCharacter)
	, Layout(InVehicle.GetSeats()->GetLayout())
	, Params(SCENE_QUERY_STAT(SLVehicleEntry), /*bTraceComplex*/ false, &InVehicle)
	, Frame(FRotator(0.0, InVehicle.GetActorRotation().Yaw, 0.0), InVehicle.GetActorLocation())
	, Footprint(ForceInit)
{
	Params.AddIgnoredActor(&InCharacter);
	TArray<AActor*> Attached;
	InVehicle.GetAttachedActors(Attached, /*bResetArray*/ true, /*bRecursivelyIncludeAttachedActors*/ true);
	Params.AddIgnoredActors(Attached);
	const FTransform ToFrame = Vehicle.GetActorTransform().GetRelativeTransform(Frame);
	for (const FBox& Box : Vehicle.GetHull()->GetBoxes())
	{
		Footprint += Box.TransformBy(ToFrame);
	}
}

double FSLEntrySpace::GetDoorSpaceCm(const FSLDoorSpec& Door) const
{
	constexpr double HalfThicknessCm = 1.0;
	const FTransform& Car = Vehicle.GetActorTransform();
	const double HalfHeightCm = FMath::Max((Door.HeightCm - StepCm / 2.0) / 2.0, 5.0);
	const FVector Start = Door.HingeCm + FVector(-Door.LengthCm / 2.0, Door.GetSide() * HalfThicknessCm, Door.HeightCm - HalfHeightCm);
	const FVector End = Start + FVector(0.0, Door.GetSide() * MaxSpaceCm, 0.0);
	const FCollisionShape Shape = FCollisionShape::MakeBox(FVector(Door.LengthCm / 2.0, HalfThicknessCm, HalfHeightCm));
	FHitResult Hit;
	if (!Vehicle.GetWorld()->SweepSingleByChannel(Hit, Car.TransformPositionNoScale(Start), Car.TransformPositionNoScale(End), Car.GetRotation(), ECC_Pawn, Shape, Params))
	{
		return MaxSpaceCm;
	}
	return Hit.bStartPenetrating ? 0.0 : Hit.Time * MaxSpaceCm + 2.0 * HalfThicknessCm;
}

double FSLEntrySpace::GetDoorLimitDeg(const FSLDoorSpec& Door, double SpaceCm) const
{
	const double Sine = FMath::Clamp((SpaceCm - DoorGapCm) / Door.LengthCm, 0.0, 1.0);
	return FMath::Min<double>(FMath::RadiansToDegrees(FMath::Asin(Sine)), Layout.MaxDoorDeg);
}

bool FSLEntrySpace::HasRoom(const FVector& Feet) const
{
	const UCapsuleComponent& Capsule = *Character.GetCapsuleComponent();
	const float RadiusCm = Capsule.GetScaledCapsuleRadius();
	const float HalfHeightCm = Capsule.GetScaledCapsuleHalfHeight() - static_cast<float>(StepCm / 2.0);
	const FVector Center = Feet + FVector(0.0, 0.0, StepCm + HalfHeightCm);
	return !Vehicle.GetWorld()->OverlapBlockingTestByChannel(Center, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(RadiusCm, HalfHeightCm), Params);
}

bool FSLEntrySpace::FindStand(const FVector& Spot, FVector& OutFeet) const
{
	const double DropCm = Layout.MaxDropM * 100.0;
	FHitResult Hit;
	const bool bGround = Vehicle.GetWorld()->LineTraceSingleByChannel(Hit, Spot + FVector(0.0, 0.0, MaxRiseCm), Spot - FVector(0.0, 0.0, DropCm), ECC_Pawn, Params);
	if (!bGround || Hit.bStartPenetrating || Hit.ImpactNormal.Z < Character.GetCharacterMovement()->GetWalkableFloorZ())
	{
		return false;
	}
	const double WaterCm = USLServices::Find<ISLWaterQuery>(&Vehicle)->GetWaterHeight(Hit.ImpactPoint) - Hit.ImpactPoint.Z;
	if (WaterCm > Layout.MaxWaterM * 100.0 || !HasRoom(Hit.ImpactPoint))
	{
		return false;
	}
	OutFeet = Hit.ImpactPoint;
	return true;
}

bool FSLEntrySpace::IsWayFree(const FVector& FromFeet, const FVector& ToFeet) const
{
	const UCapsuleComponent& Capsule = *Character.GetCapsuleComponent();
	const float RadiusCm = Capsule.GetScaledCapsuleRadius() - 2.0f;
	const float HalfHeightCm = Capsule.GetScaledCapsuleHalfHeight() - static_cast<float>(StepCm);
	const FVector Up(0.0, 0.0, StepCm * 2.0 + HalfHeightCm);
	FHitResult Hit;
	return !Vehicle.GetWorld()->SweepSingleByChannel(Hit, FromFeet + Up, ToFeet + Up, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(RadiusCm, HalfHeightCm), Params);
}

bool FSLEntrySpace::FindRoute(const FVector& Goal, TArray<FVector>& OutRoute) const
{
	const FVector StartFeet = Character.GetActorLocation() - FVector(0.0, 0.0, Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const FVector Start = Frame.InverseTransformPositionNoScale(StartFeet);
	const FVector End = Frame.InverseTransformPositionNoScale(Goal);
	for (const FSLWay& Way : FindWays(Footprint, FVector(Start.X, Start.Y, 0.0), FVector(End.X, End.Y, 0.0)))
	{
		OutRoute.Reset();
		FVector Last = StartFeet;
		double WalkedCm = 0.0;
		bool bFree = true;
		for (const FVector& Point : Way.Points)
		{
			// Die Höhe läuft vom Start zum Ziel gleichmäßig mit, z. B. am Hang.
			WalkedCm += FVector::Dist2D(Frame.InverseTransformPositionNoScale(Last), Point);
			FVector Next = Frame.TransformPositionNoScale(Point);
			Next.Z = FMath::Lerp(StartFeet.Z, Goal.Z, Way.LengthCm > 0.0 ? WalkedCm / Way.LengthCm : 1.0);
			bFree = bFree && IsWayFree(Last, Next);
			OutRoute.Add(Next);
			Last = Next;
		}
		if (bFree)
		{
			return true;
		}
	}
	return false;
}

bool FSLEntrySpace::FindClimbSpot(FVector& OutFeet, double& OutSide) const
{
	const FVector Middle = Footprint.GetCenter();
	const double Left = Footprint.Min.Y - ClimbGapCm;
	const double Right = Footprint.Max.Y + ClimbGapCm;
	const double RearX = (Footprint.Min.X + Middle.X) / 2.0;
	const FVector Spots[] = {
		FVector(Middle.X, Left, Footprint.Min.Z), FVector(Middle.X, Right, Footprint.Min.Z),
		FVector(RearX, Left, Footprint.Min.Z), FVector(RearX, Right, Footprint.Min.Z),
		FVector(Footprint.Min.X - ClimbGapCm, Middle.Y, Footprint.Min.Z), FVector(Footprint.Max.X + ClimbGapCm, Middle.Y, Footprint.Min.Z)
	};
	const FVector Inside = Frame.TransformPositionNoScale(FVector(Middle.X, Middle.Y, Footprint.Min.Z));
	for (const FVector& Spot : Spots)
	{
		// Hinter einer Wand zählt nicht.
		if (FindStand(Frame.TransformPositionNoScale(Spot), OutFeet) && IsWayFree(FVector(Inside.X, Inside.Y, OutFeet.Z), OutFeet))
		{
			OutSide = Spot.Y < Middle.Y ? -1.0 : 1.0;
			return true;
		}
	}
	OutSide = 0.0;
	OutFeet = Frame.TransformPositionNoScale(FVector(Middle.X, Middle.Y, Footprint.Max.Z));
	return HasRoom(OutFeet);
}
