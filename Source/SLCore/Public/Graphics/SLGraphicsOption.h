// Eine Grafikoption für das Menü, eine Zeile in SourceData/030_Grafikeinstellungen/SLGraphicsOption.csv.

#pragma once

#include "CoreMinimal.h"
#include "Graphics/SLGraphicsTypes.h"
#include "UObject/SoftObjectPtr.h"

#include "SLGraphicsOption.generated.h"

class UTexture2D;

USTRUCT(BlueprintType)
struct SLCORE_API FSLGraphicsOption
{
	GENERATED_BODY()

	/** Steht so in den gespeicherten Einstellungen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics", meta = (SLRequired))
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics", meta = (SLRequired))
	FText DisplayName;

	/** Was die Option im Bild ändert, in einfachen Worten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics", meta = (SLRequired))
	FText Help;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics")
	ESLGraphicsGroup Group = ESLGraphicsGroup::Quality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics")
	ESLGraphicsKind Kind = ESLGraphicsKind::Variables;

	/** Stufe beim ersten Start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics")
	FName DefaultStep;

	/** Stufen für Niedrig, Mittel, Hoch und Ultra. Leer: Diese Option hängt am Geschmack oder am Monitor, keine Stufe ändert sie. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics")
	TArray<FName> PresetSteps;

	/** Anteil der Rechenzeit, der mit der Zahl der Bildpunkte wächst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "0", ClampMax = "1"))
	float PixelShare01 = 0.8f;

	/** true: Es zählen die Bildpunkte des Bildschirms, nicht die kleineren vor dem Hochrechnen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost")
	bool bScreenPixels = false;

	/** Vorschaubild 960 x 540, links die einfachste, rechts die beste Stufe. Zeigt ins Leere, bis sl.Graphics.Previews und Tools/CreateAssets.ps1 gelaufen sind. */
	TSoftObjectPtr<UTexture2D> GetPreview() const;

	/** Asset-Name des Vorschaubildes. */
	static FString GetPreviewName(FName Option);
};
