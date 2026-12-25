// Prüfungen, die mehrere Assets vergleichen. Läuft beim Speichern und über „Validate Assets in Folder“.

#pragma once

#include "CoreMinimal.h"
#include "EditorValidatorBase.h"
#include "SLDefinitionIdMap.h"

#include "SLDefinitionValidator.generated.h"

class USLDefinition;
class USLIdRedirects;

/**
 * Doppelte IDs, Verweise auf unbekannte IDs, fehlende Einträge in DefaultGame.ini und zu große harte Referenzen.
 * Data Assets ohne ID (z. B. Einstellungen) prüft er nach den Regeln aus FSLDataRules.
 */
UCLASS()
class SLEDITOR_API USLDefinitionValidator : public UEditorValidatorBase
{
	GENERATED_BODY()

public:
	/** So viel darf ein Data Asset über harte Referenzen mitladen, gemessen an den Dateigrößen im Projekt. */
	static constexpr int64 MaxHardReferenceBytes = 10 * 1024 * 1024;

	/** Leer, wenn das Asset in Ordnung ist. */
	TArray<FString> FindProblems(const UObject& Asset);

protected:
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;

private:
	void CheckDefinition(const USLDefinition& Definition, TArray<FString>& OutProblems);
	void CheckRedirects(const USLIdRedirects& Redirects, TArray<FString>& OutProblems);

	/** Alle FName-Felder mit meta = SLDefinitionId. */
	void CheckReferences(const UObject& Asset, TArray<FString>& OutProblems);

	static void CheckHardReferences(const UObject& Asset, TArray<FString>& OutProblems);

	/** Gilt für einen Frame: Eine Ordnerprüfung läuft in einem Frame, danach können sich Assets ändern. */
	const FSLDefinitionIdMap& GetIdMap();

	FSLDefinitionIdMap IdMap;
	uint64 IdMapFrame = MAX_uint64;
};
