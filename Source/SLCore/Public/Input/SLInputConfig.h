// Eingabe-Konfiguration: ordnet Gameplay Tags die Input Actions zu und beschreibt die Kontexte.
// Asset: /Game/SL/Core/003_Eingabe/DA_InputConfig_Default

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Input/SLInputTuning.h"
#include "Input/SLInputTypes.h"
#include "InputCoreTypes.h"
#include "UObject/SoftObjectPtr.h"

#include "SLInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;
class UTexture2D;

USTRUCT(BlueprintType)
struct FSLTaggedInputAction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input", meta = (SLRequired, Categories = "SL.Input"))
	FGameplayTag Tag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input", meta = (SLRequired))
	TObjectPtr<const UInputAction> Action = nullptr;
};

USTRUCT(BlueprintType)
struct FSLInputContextEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input")
	ESLInputContext Context = ESLInputContext::OnFoot;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input", meta = (SLRequired))
	TObjectPtr<UInputMappingContext> MappingContext = nullptr;

	/** Höher liegt weiter oben. Bei gleichem Wert liegt der zuletzt hinzugefügte Kontext oben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input", meta = (ClampMin = "0", ClampMax = "1000"))
	int32 Priority = 0;

	/** Kontexte darunter bekommen keine Eingaben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input")
	bool bBlocksLower = true;
};

UCLASS(BlueprintType)
class SLCORE_API USLInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	/** nullptr, wenn es zum Tag keine Aktion gibt. */
	const UInputAction* FindAction(const FGameplayTag& Tag) const;

	/** Leerer Tag, wenn die Aktion hier nicht vorkommt. */
	FGameplayTag FindTag(const UInputAction* Action) const;

	/** Symbol einer Taste. Tastaturtasten teilen sich KeyCapIcon, die Beschriftung kommt aus FKey::GetDisplayName. */
	TSoftObjectPtr<UTexture2D> FindIcon(const FKey& Key) const;

	/** true, wenn alle Aktionen und Kontexte zugewiesen sind. */
	bool IsComplete() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input", meta = (SLRequired, TitleProperty = "Tag"))
	TArray<FSLTaggedInputAction> Actions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input", meta = (SLRequired, TitleProperty = "Context"))
	TArray<FSLInputContextEntry> Contexts;

	/** Liegt nach dem Start auf dem Stapel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input")
	ESLInputContext DefaultContext = ESLInputContext::OnFoot;

	/** Standardwerte, bis der Spieler eigene speichert. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input")
	FSLInputTuning DefaultTuning;

	/** Aktionen, die kurz zu früh gedrückt werden dürfen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input", meta = (Categories = "SL.Input"))
	FGameplayTagContainer BufferedActions;

	/** So lange gilt ein zu früher Druck noch, in Sekunden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input", meta = (ClampMin = "0.0", ClampMax = "0.5", Units = "s"))
	float BufferTimeSec = 0.15f;

	/** Symbole für Gamepad und Maus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input")
	TMap<FKey, TSoftObjectPtr<UTexture2D>> KeyIcons;

	/** Leere Tastenkappe für alle Tastaturtasten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Input")
	TSoftObjectPtr<UTexture2D> KeyCapIcon;
};
