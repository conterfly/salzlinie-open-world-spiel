// PCG-Knoten „SL Plants“: verteilt die Pflanzen von DA_VegetationSettings auf dem Gelände oder an Straßen.
//
// Jede Gruppe hat einen eigenen Ausgang. Das Attribut SLPlantPins::Mesh nennt das Mesh für den Static Mesh Spawner.
// Straßen, Baublöcke und Gebäude spart der Knoten selbst aus, dafür braucht der Graph nichts.

#pragma once

#include "CoreMinimal.h"
#include "PCGElement.h"
#include "PCGSettings.h"
#include "SLPlantTypes.h"

#include "SLPlantScatterSettings.generated.h"

class USLVegetationSettings;

namespace SLPlantPins
{
	/** Eingang: Gelände aus Get Landscape Data. */
	inline const FName Surface(TEXT("Surface"));

	/** Attribut je Punkt mit dem Pfad des Meshes. */
	inline const FName Mesh(TEXT("Mesh"));

	/** Name des Ausgangs einer Gruppe. */
	SLWORLD_API FName GetOutput(ESLPlantGroup Group);

	/** Gruppen, die bei dieser Auswahl entstehen. */
	SLWORLD_API TArray<ESLPlantGroup> GetGroups(ESLPlantSet Set);

	/** Schichten, die bei dieser Auswahl entstehen. Leer bei Straßenbäumen. */
	SLWORLD_API TArray<ESLPlantLayer> GetLayers(ESLPlantSet Set);
}

UCLASS(BlueprintType, ClassGroup = (Procedural))
class SLWORLD_API USLPlantScatterSettings : public UPCGSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return FName(TEXT("SLPlants")); }
	virtual FText GetDefaultNodeTitle() const override;
	virtual FText GetNodeTooltipText() const override;
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Sampler; }
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation", meta = (SLRequired))
	TObjectPtr<USLVegetationSettings> Vegetation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation")
	ESLPlantSet Set = ESLPlantSet::Woody;

protected:
	virtual TArray<FPCGPinProperties> InputPinProperties() const override;
	virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
	virtual FPCGElementPtr CreateElement() const override;
};
