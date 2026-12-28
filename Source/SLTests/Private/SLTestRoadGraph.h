// Straßennetz für Tests: eine einzige endlose gerade Spur durch den Ursprung oder ein Kreis darum.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLRoadGraph.h"
#include "UObject/Object.h"

#include "SLTestRoadGraph.generated.h"

UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLTestRoadGraph final : public UObject, public ISLRoadGraph
{
	GENERATED_BODY()

public:
	virtual FSLLaneInfo GetNearestLane(FVector Location) const override
	{
		FSLLaneInfo Lane;
		Lane.LaneId = 0;
		if (RadiusCm > 0.0)
		{
			const FVector Outward = Location.GetSafeNormal2D();
			Lane.Position = Outward * RadiusCm;
			Lane.Direction = FVector(-Outward.Y, Outward.X, 0.0);
		}
		else
		{
			Lane.Position = Direction * FVector::DotProduct(Location, Direction);
			Lane.Direction = Direction;
		}
		return Lane;
	}

	virtual TArray<FVector> FindRoute(FVector From, FVector To) const override { return { From, To }; }

	FVector Direction = FVector::ForwardVector;

	/** 0 = gerade Straße, sonst fährt man den Kreis von +X nach +Y. */
	double RadiusCm = 0.0;
};
