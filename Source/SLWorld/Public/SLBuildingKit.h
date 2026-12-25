// Meshes und Materialien aller Bauteile, Asset DA_BuildingKit

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLBuildingKit.generated.h"

class UMaterialInterface;
class UPhysicalMaterial;
class UStaticMesh;

/** Zum Austauschen eines Teils hier ein anderes Mesh eintragen. Pivot unten links, Maße wie in FSLPartCatalog. */
UCLASS(BlueprintType)
class SLWORLD_API USLBuildingKit : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Schlüssel = Name in FSLPartCatalog, z. B. Window_Brick_A. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building")
	TMap<FName, TObjectPtr<UStaticMesh>> Meshes;

	/** Schlüssel = Materialplatz des Meshes. Ground, Wall und Trim gibt es je Stil, z. B. Brick_Wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building")
	TMap<FName, TObjectPtr<UMaterialInterface>> Materials;

	/** Oberfläche der Hauswände für Schritte, Treffer und Reibung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building")
	TObjectPtr<UPhysicalMaterial> WallSurface;
};
