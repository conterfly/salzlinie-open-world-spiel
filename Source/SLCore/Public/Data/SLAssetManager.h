// Asset Manager des Projekts, eingetragen in Config/DefaultEngine.ini (AssetManagerClassName).

#pragma once

#include "CoreMinimal.h"
#include "Engine/AssetManager.h"
#include "Templates/Function.h"

#include "SLAssetManager.generated.h"

/** Kennt alle Definitionen aus den Klassen unter PrimaryAssetTypesToScan in Config/DefaultGame.ini. */
UCLASS()
class SLCORE_API USLAssetManager : public UAssetManager
{
	GENERATED_BODY()

public:
	/** nullptr, wenn in DefaultEngine.ini eine andere Klasse steht. */
	static USLAssetManager* GetActive();

	/** Besucht jede gefundene Definition, ohne sie zu laden. */
	void VisitDefinitions(TFunctionRef<void(const FPrimaryAssetId&, const FSoftObjectPath&)> Visitor) const;

	/** true, wenn die Klasse in DefaultGame.ini steht. Sonst findet das Spiel ihre Assets nicht. */
	bool ScansClass(const UClass& DefinitionClass) const;
};
