#include "Events/SLEventFilter.h"

#include "GameFramework/Actor.h"

FSLEventFilter FSLEventFilter::At(const FVector& CenterCm, double RadiusCm)
{
	FSLEventFilter Result;
	Result.Center = CenterCm;
	Result.RadiusSquared = FMath::Square(RadiusCm);
	return Result;
}

FSLEventFilter FSLEventFilter::Around(const AActor& Actor, double RadiusCm)
{
	FSLEventFilter Result = At(Actor.GetActorLocation(), RadiusCm);
	Result.Followed = &Actor;
	return Result;
}

bool FSLEventFilter::Accepts(const FVector& LocationCm)
{
	if (const AActor* const Actor = Followed.Get())
	{
		Center = Actor->GetActorLocation();
	}
	return FVector::DistSquared(Center, LocationCm) <= RadiusSquared;
}
