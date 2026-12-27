// Verbindet FSLVehicleDynamics mit dem Physik-Schritt von Chaos: Lage lesen, Boden suchen, Kräfte geben.
// Gehört zu USLVehicleMovement. Sonst bindet niemand diesen Header ein.

#pragma once

#include "ChaosWheeledVehicleMovementComponent.h"
#include "CollisionQueryParams.h"
#include "CoreMinimal.h"
#include "SLVehicleDynamics.h"
#include "SLVehicleExchange.h"
#include "SLVehicleSpec.h"

/** Läuft im Physik-Thread, viele Fahrzeuge gleichzeitig. Greift nur auf eigene Daten, FSLVehicleExchange und Strahltests zu. */
class FSLVehicleSimulation final : public UChaosWheeledVehicleSimulation
{
public:
	/** Vehicle wird vom Strahltest übersehen. */
	FSLVehicleSimulation(const FSLVehicleSpec& InSpec, const TSharedRef<FSLVehicleExchange>& InExchange, const AActor* Vehicle);

	virtual void UpdateState(float DeltaTime, const FChaosVehicleAsyncInput& InputData, Chaos::FRigidBodyHandle_Internal* Handle) override;
	virtual void ApplyInput(const FControlInputs& ControlInputs, float DeltaTime) override;
	virtual void UpdateSimulation(float DeltaTime, const FChaosVehicleAsyncInput& InputData, Chaos::FRigidBodyHandle_Internal* Handle) override;
	virtual void FillOutputState(FChaosVehicleAsyncOutput& Output) override;

private:
	/** Boden unter einem Rad in Weltkoordinaten, in cm. */
	struct FContact
	{
		FVector PointCm = FVector::ZeroVector;
		FVector Normal = FVector::UpVector;
		TWeakObjectPtr<UPhysicalMaterial> Material;
		bool bHit = false;
	};

	void FindGround();
	TArray<FSLWheelGround, TInlineAllocator<4>> MakeGround(const FSLVehicleOrders& Orders) const;
	void Publish() const;

	FVector GetMassCenterCm() const;

	FSLVehicleSpec Spec;
	TSharedRef<FSLVehicleExchange> Exchange;
	FSLVehicleDynamics Dynamics;
	TArray<FContact, TInlineAllocator<4>> Contacts;
	FCollisionQueryParams TraceParams;
	uint32 ResetCount = 0;
	int32 StepsSinceTrace = 0;
};
