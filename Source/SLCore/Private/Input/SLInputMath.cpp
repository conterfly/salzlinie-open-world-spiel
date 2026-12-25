#include "Input/SLInputMath.h"

#include "Input/SLInputTuning.h"

FVector2D SLInputMath::ApplyStickResponse(const FVector2D& Raw, const FSLInputTuning& Tuning)
{
	const double DeadZone = Tuning.StickDeadZone01;
	const double Magnitude = Raw.Size();
	if (Magnitude <= DeadZone)
	{
		return FVector2D::ZeroVector;
	}

	// Billige Sticks erreichen in der Diagonale mehr als 1.
	const double Scaled = FMath::Min(1.0, (Magnitude - DeadZone) / (1.0 - DeadZone));
	return Raw * (FMath::Pow(Scaled, static_cast<double>(Tuning.StickExponent)) / Magnitude);
}
