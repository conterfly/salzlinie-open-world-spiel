// Basisklasse aller Inhalte mit fester ID: Fahrzeuge, Figuren, Gegenstände, Missionen, Läden, Regionen.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"

#include "SLDefinition.generated.h"

/**
 * Im Spiel nur lesen. Werte, die sich ändern (Schaden, Lagerbestand), gehören in das System, das sie benutzt.
 * Große Assets nur als TSoftObjectPtr eintragen, sonst lädt jede Definition ihre Meshes mit.
 *
 * Neue Unterklasse: UCLASS(BlueprintType, meta = (SLIdDomain = "Bereich")) und ein Eintrag
 * PrimaryAssetTypesToScan in Config/DefaultGame.ini. Der Validator meldet, wenn eins davon fehlt.
 */
UCLASS(Abstract, BlueprintType)
class SLCORE_API USLDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Bereich.Name, z. B. Vehicle.Limousine. Steht in Speicherständen. Beim Umbenennen die alte ID in DA_IdRedirects eintragen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, AssetRegistrySearchable, Category = "SL|Definition")
	FName Id;

	/** Name in der Oberfläche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Definition", meta = (SLRequired))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Definition")
	FGameplayTagContainer Tags;

	/** Klasse und ID, unabhängig vom Dateinamen. */
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	/** Prüft alles, was ohne andere Assets prüfbar ist. Den Rest prüft USLDefinitionValidator. */
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
