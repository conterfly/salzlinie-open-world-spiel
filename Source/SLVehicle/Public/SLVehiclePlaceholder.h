// Platzhalter aus einfachen Formen, solange das Fahrzeug kein Skeletal Mesh hat.
// Zeigt einen hohlen Aufbau mit Türen, Sitzen und Lenkrad und vier Räder, die einfedern, einschlagen und sich drehen.

#pragma once

#include "Components/SceneComponent.h"
#include "CoreMinimal.h"

#include "SLVehiclePlaceholder.generated.h"

class UInstancedStaticMeshComponent;
class USLVehicleHull;
class USLVehicleMovement;
class USLVehicleSeatComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLVehiclePlaceholder final : public USceneComponent
{
	GENERATED_BODY()

public:
	USLVehiclePlaceholder();

	/** Legt die Teile an. Ein zweiter Aufruf passt sie an neue Maße an. */
	void Show(const USLVehicleHull& Hull, const USLVehicleMovement& InMovement, USLVehicleSeatComponent& InSeats, double TireWidthCm);

	bool IsShown() const { return Movement != nullptr; }

	/** Radmitte in der Welt, so wie sie gerade gezeichnet wird. */
	FVector GetWheelLocation(int32 Wheel) const;

	/** Lage des Türblatts in der Welt, so wie es gerade gezeichnet wird. */
	FTransform GetDoorTransform(int32 Door) const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	template <typename ComponentType>
	ComponentType* AddPart(UStaticMesh* Mesh);

	void UpdateWheels();
	void UpdateSteeringWheel(double WheelDeg);
	void HandleDoorMoved(int32 Door, double AngleDeg);

	/** Alle Quader in einem Zeichenaufruf: zuerst das Lenkrad, dann die Türen, dann der feste Aufbau. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Blocks;

	/** Je Rad ein Zylinder und ein Balken. Am Balken sieht man, wie schnell es sich dreht. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Tires;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Spokes;

	UPROPERTY(Transient)
	TObjectPtr<const USLVehicleMovement> Movement;

	UPROPERTY(Transient)
	TObjectPtr<const USLVehicleSeatComponent> Seats;

	/** So weit ist das gezeichnete Lenkrad gedreht. */
	double DrawnWheelDeg = 0.0;

	/** Grundformen der Engine */
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;
};
