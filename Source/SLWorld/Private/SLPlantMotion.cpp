#include "SLPlantMotion.h"

namespace
{
	/** Eigenschwingung eines Zweigs, rund zweimal je Sekunde, und wie schnell sie abklingt. */
	constexpr double TwigRate = 12.0;
	constexpr double TwigDamping = 0.35;

	/** Dasselbe für einen Stamm samt Krone. */
	constexpr double TrunkRate = 15.0;
	constexpr double TrunkFadePerSec = 2.2;

	/** Danach steht der Stamm still. */
	constexpr double ShakeLengthSec = 3.0;
}

void FSLPlantMotion::Advance(double Seconds, const FVector& ViewLocation, TArray<FSLPlantPusher> Found)
{
	ShakeSec += Seconds;
	Found.Sort([&ViewLocation](const FSLPlantPusher& A, const FSLPlantPusher& B)
	{
		return FVector::DistSquared(A.Place, ViewLocation) < FVector::DistSquared(B.Place, ViewLocation);
	});
	Found.SetNum(FMath::Min(Found.Num(), PushCount));

	// Mit größeren Schritten schaukelt sich die Feder auf.
	constexpr double MaxStepSec = 0.05;
	const double StepSec = FMath::Min(Seconds, MaxStepSec);
	TArray<FPush, TInlineAllocator<PushCount>> Next;
	for (const FSLPlantPusher& Body : Found)
	{
		const FPush* const Known = Pushes.FindByPredicate([&Body](const FPush& Item) { return Item.Body.Key == Body.Key; });
		constexpr double JumpCm = 500.0;
		if (Known == nullptr || FVector::DistSquared(Known->LastPlace, Body.Place) > FMath::Square(JumpCm))
		{
			Next.Add({ Body, Body.Place, Body.Place, FVector::ZeroVector });
			continue;
		}
		FPush& Push = Next.Add_GetRef(*Known);
		Push.Body = Body;
		if (Seconds > 0.0)
		{
			const FVector Velocity = (Body.Place - Push.LastPlace) / Seconds;
			const FVector Pull = FMath::Square(TwigRate) * (Body.Place - Push.Shown) + 2.0 * TwigDamping * TwigRate * (Velocity - Push.ShownVelocity);
			Push.ShownVelocity += Pull * StepSec;
			Push.Shown += Push.ShownVelocity * StepSec;
			Push.LastPlace = Body.Place;
		}
		// Der Körper selbst steckt nie in den Zweigen, egal wie weit sie nachschwingen.
		const double SlackCm = Body.RadiusCm * 0.5;
		Push.Shown = Body.Place + (Push.Shown - Body.Place).GetClampedToMaxSize(SlackCm);
	}
	Pushes = MoveTemp(Next);
}

void FSLPlantMotion::Bump(const FVector2D& Foot, const FVector2D& Direction, double ImpulseNs)
{
	// Ein Mensch im Lauf (500 Ns) bewegt die Krone 4 cm, ein Auto mit 50 km/h (20.000 Ns) knapp 30.
	constexpr double CmPerRootNs = 0.2;
	constexpr double MaxCm = 40.0;
	const double PushCm = FMath::Min(CmPerRootNs * FMath::Sqrt(FMath::Max(ImpulseNs, 0.0)), MaxCm);
	const double LeftCm = ShakeSec < ShakeLengthSec ? ShakeWay.Size() * FMath::Exp(-TrunkFadePerSec * ShakeSec) : 0.0;
	if (PushCm <= LeftCm)
	{
		// Der stärkere Stoß wackelt noch.
		return;
	}
	ShakeFoot = Foot;
	ShakeWay = Direction.GetSafeNormal() * PushCm;
	ShakeSec = 0.0;
}

FLinearColor FSLPlantMotion::GetPush(int32 Index) const
{
	if (!Pushes.IsValidIndex(Index))
	{
		return FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
	}
	const FPush& Push = Pushes[Index];
	return FLinearColor(static_cast<float>(Push.Shown.X), static_cast<float>(Push.Shown.Y), static_cast<float>(Push.Shown.Z), static_cast<float>(Push.Body.RadiusCm));
}

FLinearColor FSLPlantMotion::GetShake() const
{
	if (ShakeSec >= ShakeLengthSec)
	{
		return FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
	}
	const FVector2D Way = ShakeWay * FMath::Exp(-TrunkFadePerSec * ShakeSec) * FMath::Sin(TrunkRate * ShakeSec);
	return FLinearColor(static_cast<float>(ShakeFoot.X), static_cast<float>(ShakeFoot.Y), static_cast<float>(Way.X), static_cast<float>(Way.Y));
}
