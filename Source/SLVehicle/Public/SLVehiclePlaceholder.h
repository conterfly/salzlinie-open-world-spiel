// Platzhalter aus einfachen Formen, solange das Fahrzeug kein Skeletal Mesh hat.
// Zeigt den Kollisionskörper und vier Räder, die einfedern, einschlagen und sich drehen.

#pragma once

#include "Components/SceneComponent.h"
#include "CoreMinimal.h"

#include "SLVehiclePlaceholder.generated.h"

class USLVehicleHull;
class USLVehicleMovement;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLVehiclePlaceholder final : public USceneComponent
{
	GENERATED_BODY()

public:
	USLVehiclePlaceholder();

	/** Legt die Teile an. Ein zweiter Aufruf passt sie an neue Maße an. */
	void Show(const USLVehicleHull& Hull, const USLVehicleMovement& InMovement, double TireWidthCm);

	bool IsShown() const { return Movement != nullptr; }

	/** Radmitte in der Welt, so wie sie gerade gezeichnet wird. */
	FVector GetWheelLocation(int32 Wheel) const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UStaticMeshComponent* AddPart(UStaticMesh* Mesh);
	void UpdateWheels();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BodyParts;

	/** Je Rad ein Zylinder und ein Balken. Am Balken sieht man, wie schnell es sich dreht. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Tires;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Spokes;

	UPROPERTY(Transient)
	TObjectPtr<const USLVehicleMovement> Movement;

	/** Grundformen der Engine */
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;
};
