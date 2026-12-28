#include "SLStreamingPredictor.h"

#include "Interfaces/SLRoadGraph.h"
#include "SLStreamingSettings.h"

namespace
{
	/** Ein km/h in cm/s. */
	constexpr double KmhToCmPerSec = 100.0 / 3.6;

	/** Bis zu diesem Winkel folgt die Fahrt der Spur. Quer zur Straße ist es eine Kreuzung oder Gelände. */
	constexpr double MaxLaneAngleDeg = 60.0;

	/** Winkel von A nach B, positiv von +X nach +Y. */
	double GetTurn(const FVector2D& A, const FVector2D& B)
	{
		return FMath::Atan2(A.X * B.Y - A.Y * B.X, A.X * B.X + A.Y * B.Y);
	}
}

void USLStreamingPredictor::Configure(const USLStreamingSettings& NewSettings)
{
	Settings = &NewSettings;
	Reset();
}

void USLStreamingPredictor::Reset()
{
	bHasLocation = false;
	Velocity = FVector2D::ZeroVector;
	TurnRate = 0.0;
}

void USLStreamingPredictor::Track(const FVector& NewLocation, double DeltaSec)
{
	if (Settings == nullptr || DeltaSec <= 0.0 || NewLocation.ContainsNaN())
	{
		return;
	}
	const FVector2D NewVelocity = FVector2D(NewLocation - Location) / DeltaSec;
	const bool bJumped = NewVelocity.SizeSquared() > FMath::Square(Settings->MaxSpeedKmh * KmhToCmPerSec);
	if (!bHasLocation || bJumped)
	{
		Reset();
		Location = NewLocation;
		bHasLocation = true;
		return;
	}
	Location = NewLocation;

	const double Share01 = 1.0 - FMath::Exp(-DeltaSec / Settings->SmoothingSec);
	const FVector2D OldVelocity = Velocity;
	Velocity = FMath::Lerp(OldVelocity, NewVelocity, Share01);
	// Im Stand hat die Richtung keinen Sinn.
	const bool bMoving = OldVelocity.SizeSquared() > 1.0 && Velocity.SizeSquared() > 1.0;
	TurnRate = FMath::Lerp(TurnRate, bMoving ? GetTurn(OldVelocity, Velocity) / DeltaSec : 0.0, Share01);
}

TArray<FVector> USLStreamingPredictor::PredictPath(const ISLRoadGraph& Roads) const
{
	TArray<FVector> Path;
	const double SpeedCmPerSec = Velocity.Size();
	if (Settings == nullptr || SpeedCmPerSec < FMath::Max(1.0, Settings->MinSpeedKmh * KmhToCmPerSec))
	{
		return Path;
	}
	const double LengthCm = FMath::Min(SpeedCmPerSec * Settings->LookAheadSec, Settings->MaxDistanceM * 100.0);
	const int32 Count = FMath::CeilToInt32(LengthCm / (Settings->StepM * 100.0));
	if (Count <= 0)
	{
		return Path;
	}
	const double StepCm = LengthCm / Count;
	const double TurnPerStep = TurnRate * StepCm / SpeedCmPerSec;

	FVector2D Direction = Velocity / SpeedCmPerSec;
	FVector Place = Location;
	Path.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (!FollowLane(Roads, Place, Direction))
		{
			// Ohne Straße geht die Kurve so weiter wie jetzt. Halb vor und halb nach dem Schritt trifft den Kreis genau.
			Direction = Direction.GetRotated(FMath::RadiansToDegrees(Index == 0 ? TurnPerStep / 2.0 : TurnPerStep));
		}
		Place += FVector(Direction * StepCm, 0.0);
		Path.Add(Place);
	}
	return Path;
}

double USLStreamingPredictor::GetSpeedKmh() const
{
	return Velocity.Size() / KmhToCmPerSec;
}

bool USLStreamingPredictor::FollowLane(const ISLRoadGraph& Roads, FVector& InOutPlace, FVector2D& InOutDirection) const
{
	const FSLLaneInfo Lane = Roads.GetNearestLane(InOutPlace);
	if (Lane.LaneId == INDEX_NONE || FVector::DistSquared2D(Lane.Position, InOutPlace) > FMath::Square(Settings->MaxLaneDistanceM * 100.0))
	{
		return false;
	}
	const FVector2D LaneDirection = FVector2D(Lane.Direction).GetSafeNormal();
	const double Along = FVector2D::DotProduct(InOutDirection, LaneDirection);
	if (FMath::Abs(Along) < FMath::Cos(FMath::DegreesToRadians(MaxLaneAngleDeg)))
	{
		return false;
	}
	// Auf der Gegenspur geht es andersherum weiter.
	InOutDirection = Along > 0.0 ? LaneDirection : -LaneDirection;
	// Zurück auf die Spur, sonst trägt jeder gerade Schritt weiter aus der Kurve hinaus.
	InOutPlace = Lane.Position;
	return true;
}
