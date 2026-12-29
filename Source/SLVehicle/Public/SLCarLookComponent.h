// Lack und Schmutz eines Autos. So gleicht im Verkehr keins dem anderen.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SLCarNames.h"
#include "SLCarLookComponent.generated.h"

class UMeshComponent;
class USLCarModel;
class USLVehicleMovement;

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLCarLookComponent final : public UActorComponent
{
	GENERATED_BODY()

public:
	USLCarLookComponent();

	/** Seed bestimmt Lack und Schmutz. Gleicher Seed, gleiches Aussehen. */
	void Setup(const USLCarModel& NewModel, const FSLCarParams& NewParams, const USLVehicleMovement& NewMovement, UMeshComponent& NewMesh, uint32 Seed);

	/** Fahren macht schmutzig, Regen und Waschen machen sauber. */
	void Step(double DeltaSec);

	/** Stelle in USLCarPaintSet::Paints. INDEX_NONE lässt den Lack aus dem Paket. */
	void SetPaint(int32 NewPaint);
	int32 GetPaint() const { return Paint; }

	void SetDirt01(double NewDirt01);
	double GetDirt01() const { return Dirt01; }

private:
	UPROPERTY(Transient)
	TObjectPtr<const USLCarModel> Model;

	UPROPERTY(Transient)
	TObjectPtr<const USLVehicleMovement> Movement;

	UPROPERTY(Transient)
	TObjectPtr<UMeshComponent> Mesh;

	FSLCarParams Params;
	int32 Paint = INDEX_NONE;
	double Dirt01 = 0.0;
	/** Zuletzt gezeigter Schmutz. */
	double ShownDirt01 = -1.0;
};
