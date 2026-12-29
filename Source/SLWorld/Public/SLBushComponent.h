// Büsche: Figuren kämpfen sich langsam hindurch, Autos verlieren je Pflanze einen Teil ihres Tempos. Die Zweige weichen aus (siehe FSLPlantMotion).
//
// Der Static Mesh Spawner von PCG legt alle Pflanzen einer Art in eine solche Komponente (Component Class im Mesh Selector).

#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"

#include "SLBushComponent.generated.h"

UCLASS(ClassGroup = "SL", meta = (BlueprintSpawnableComponent))
class SLWORLD_API USLBushComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	/** Collision Preset aus DefaultEngine.ini: überlappt mit Figuren und Fahrzeugen. */
	static const FName ProfileName;

	USLBushComponent();

	virtual void OnRegister() override;

private:
	/** Nummer der Pflanze, die diesem Ort am nächsten steht. */
	int32 FindNearest(const FVector& Place) const;

	/** Kommt je Pflanze einmal, solange das Auto sie nicht wieder verlassen hat. */
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
