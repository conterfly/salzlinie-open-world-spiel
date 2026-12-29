// Anzeigen im Cockpit: Tacho, Drehzahl und Tank. Bewegt die Nadeln des Automodells oder schreibt in seine Materialien.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SLCarAnimInstance.h"
#include "SLCarNames.h"
#include "SLCarDashboard.generated.h"

class UMeshComponent;
class USLCarModel;
class USLCarPartsComponent;
struct FSLVehicleState;

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLCarDashboard final : public UActorComponent
{
	GENERATED_BODY()

public:
	USLCarDashboard();

	void Setup(const USLCarModel& NewModel, const FSLCarBones& NewBones, const FSLCarParams& NewParams, UMeshComponent& NewMesh);

	/** Zeigt den Zustand aus ISLVehicleSim. Ohne Zündung fallen Drehzahl und Tank auf null, der Tacho nicht. */
	void Step(double DeltaSec, const FSLVehicleState& State, bool bIgnition);

	/** Drehung der Nadeln mit eigenem Knochen. */
	void AddMoves(const USLCarPartsComponent& Parts, TArray<FSLBoneMove>& OutMoves) const;

	double GetShownKmh() const { return ShownKmh; }
	double GetShownRpm() const { return ShownRpm; }
	double GetShownFuel01() const { return ShownFuel01; }

private:
	UPROPERTY(Transient)
	TObjectPtr<const USLCarModel> Model;

	UPROPERTY(Transient)
	TObjectPtr<UMeshComponent> Mesh;

	FSLCarBones Bones;
	FSLCarParams Params;
	double ShownKmh = 0.0;
	double ShownRpm = 0.0;
	double ShownFuel01 = 0.0;
};
