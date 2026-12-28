#include "Perf/SLPerfRouteActor.h"

#include "Components/SplineComponent.h"
#include "Perf/SLPerfRoute.h"
#include "SLLog.h"

ASLPerfRouteActor::ASLPerfRouteActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(Spline);
	Spline->SetClosedLoop(true);
}

bool ASLPerfRouteActor::SetRoute(USLPerfRoute& InRoute)
{
	if (InRoute.Points.Num() < USLPerfRoute::MinPointCount)
	{
		UE_LOG(LogSLCore, Warning, TEXT("%s hat %d Punkte, noetig sind %d"), *InRoute.GetName(), InRoute.Points.Num(), USLPerfRoute::MinPointCount);
		return false;
	}
	Route = &InRoute;
	Spline->SetSplinePoints(InRoute.Points, ESplineCoordinateSpace::World, /*bUpdateSpline*/ false);
	for (int32 Index = 0; Index < InRoute.Points.Num(); ++Index)
	{
		// Gerade Stücke: Kurven würden zwischen ungleich weiten Punkten ausschlagen und durch Häuser führen.
		Spline->SetSplinePointType(Index, ESplinePointType::Linear, /*bUpdateSpline*/ false);
	}
	Spline->UpdateSpline();
	return true;
}

FTransform ASLPerfRouteActor::GetCamera(double Share01) const
{
	const double LengthCm = GetLengthCm();
	const auto GetPoint = [this, LengthCm](double AtShare01)
	{
		return Spline->GetLocationAtDistanceAlongSpline(static_cast<float>(FMath::Frac(AtShare01) * LengthCm), ESplineCoordinateSpace::World);
	};
	const FVector From = GetPoint(Share01);
	const double AheadShare01 = Route != nullptr ? Route->LookAheadSec / FMath::Max(Route->LapSec, 1.0f) : 0.0;
	return FTransform((GetPoint(Share01 + AheadShare01) - From).Rotation(), From);
}

double ASLPerfRouteActor::GetLengthCm() const
{
	return Spline->GetSplineLength();
}

void ASLPerfRouteActor::LoadPoints()
{
	if (Route != nullptr)
	{
		SetRoute(*Route);
	}
}

void ASLPerfRouteActor::SavePoints()
{
	if (Route == nullptr)
	{
		return;
	}
	Route->Modify();
	Route->Points.Reset();
	for (int32 Index = 0; Index < Spline->GetNumberOfSplinePoints(); ++Index)
	{
		Route->Points.Add(Spline->GetLocationAtSplinePoint(Index, ESplineCoordinateSpace::World));
	}
	Route->MarkPackageDirty();
}
