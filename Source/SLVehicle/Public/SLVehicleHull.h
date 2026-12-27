// Kollisionskörper eines Fahrzeugs aus Quadern, zugleich seine Wurzel und sein Körper in der Physik.
// Der Nullpunkt liegt auf der Straße unter der Mitte des Radstands. X zeigt nach vorn.

#pragma once

#include "Components/PrimitiveComponent.h"
#include "CoreMinimal.h"

#include "SLVehicleHull.generated.h"

class UBodySetup;
class UPhysicalMaterial;

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLVehicleHull final : public UPrimitiveComponent
{
	GENERATED_BODY()

public:
	USLVehicleHull();

	/** Maße in cm. Ein schon vorhandener Körper wird neu gebaut. */
	void SetShape(TConstArrayView<FBox> InBoxes, float Friction);

	TConstArrayView<FBox> GetBoxes() const { return Boxes; }

	virtual UBodySetup* GetBodySetup() override;
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UBodySetup> Shape;

	UPROPERTY(Transient)
	TObjectPtr<UPhysicalMaterial> Material;

	TArray<FBox> Boxes;
};
