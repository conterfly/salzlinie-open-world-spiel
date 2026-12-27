// Prüfstrecke für L_Test_041: 1 km Gerade mit Marken alle 100 m und eine Fläche mit einem Kreis von 50 m Radius.
// Baut sich selbst aus einfachen Formen. Der Nullpunkt liegt am Start der Geraden auf der Fahrbahn, X zeigt die Strecke entlang.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/SoftObjectPtr.h"

#include "SLTestTrack.generated.h"

class UPhysicalMaterial;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class SLVEHICLE_API ASLTestTrack : public AActor
{
	GENERATED_BODY()

public:
	ASLTestTrack();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Start der Geraden und Punkt auf dem Kreis, jeweils in Fahrtrichtung. */
	FTransform GetStraightStart() const;
	FTransform GetCircleStart() const;

private:
	/** Quader mit der Mitte seiner Oberseite an diesem Ort. */
	void AddBlock(const FVector& Top, const FRotator& Rotation, const FVector& SizeCm, bool bSolid);

	/** Untergrund der ganzen Strecke, z. B. PM_Gravel zum Vergleich. */
	UPROPERTY(EditAnywhere, Category = "SL|Track")
	TSoftObjectPtr<UPhysicalMaterial> Surface;

	UPROPERTY(Transient)
	TObjectPtr<UPhysicalMaterial> LoadedSurface;

	UPROPERTY(Transient, DuplicateTransient)
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;
};
