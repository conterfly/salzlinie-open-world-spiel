// Werte je Untergrund. Asset: /Game/SL/World/009_Terrain/DA_SurfaceTable

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "UObject/SoftObjectPtr.h"

#include "SLSurfaceTable.generated.h"

class USoundBase;

/** Eigenschaften eines Untergrunds. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLSurfaceRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface", meta = (SLRequired, Categories = "SL.Surface"))
	FGameplayTag Type;

	/** Reibwert, 1,0 entspricht trockenem Asphalt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface", meta = (ClampMin = "0.05", ClampMax = "1.5"))
	float FrictionFactor = 1.0f;

	/** Rollwiderstand als Anteil der Gewichtskraft. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface", meta = (ClampMin = "0", ClampMax = "1"))
	float RollingResistanceFactor = 0.0f;

	/** Farbe von Staub und Spritzern, zugleich Grundfarbe in M_Landscape, solange die Textur fehlt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface")
	FLinearColor DustColor = FLinearColor::White;

	/** Farbe in der Anzeige von sl.Surface.Debug. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface")
	FLinearColor DebugColor = FLinearColor::White;

	/** Schrittklang. Bleibt leer, bis die Klänge aus Modul 092 da sind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface")
	TSoftObjectPtr<USoundBase> FootstepSound;
};

/** Liegt in SLCore, damit auch Effekte und Klang die Werte lesen können, ohne SLWorld zu kennen. */
UCLASS(BlueprintType)
class SLCORE_API USLSurfaceTable : public UDataAsset
{
	GENERATED_BODY()

public:
	/** nullptr, wenn es für den Untergrund keine Zeile gibt. */
	const FSLSurfaceRow* FindRow(const FGameplayTag& Type) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** Je Untergrund genau eine Zeile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface", meta = (SLRequired, TitleProperty = "Type"))
	TArray<FSLSurfaceRow> Rows;

	/** So weit über dem abgefragten Ort beginnt die Suche nach dem Boden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Query", meta = (ClampMin = "1", ClampMax = "200"))
	float TraceUpCm = 50.0f;

	/** So weit unter dem abgefragten Ort endet die Suche nach dem Boden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Query", meta = (ClampMin = "1", ClampMax = "1000"))
	float TraceDownCm = 200.0f;

	/** Kantenlänge einer Zelle im Zwischenspeicher. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Query", meta = (ClampMin = "5", ClampMax = "200"))
	float CellSizeCm = 25.0f;

	/** So lange gilt ein Ergebnis im Zwischenspeicher. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Query", meta = (ClampMin = "0", ClampMax = "10"))
	float CacheTimeSec = 0.5f;
};
