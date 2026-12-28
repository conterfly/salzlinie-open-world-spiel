// Raster, Ladeentfernungen, Vorhersage und Speichergrenzen der großen Karte. Asset: /Game/SL/World/010_World-Partition/DA_StreamingSettings
//
// Raster und Fernmodelle wirken erst nach sl.Map.ApplyGrids in der geöffneten Karte. Alles andere gilt beim nächsten Spielstart.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLStreamingSettings.generated.h"

/** Ein Raster: Die Welt zerfällt in Quadrate dieser Größe, die in dieser Entfernung laden. */
USTRUCT(BlueprintType)
struct SLWORLD_API FSLStreamingGrid
{
	GENERATED_BODY()

	/** Steht am Actor unter World Partition > Runtime Grid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Streaming", meta = (SLRequired))
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Streaming", meta = (ClampMin = "1000", ClampMax = "200000", Units = "cm"))
	int32 CellSizeCm = 25600;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Streaming", meta = (ClampMin = "1000", ClampMax = "2000000", Units = "cm"))
	int32 LoadingRangeCm = 150000;

	/** Größere Actors gehören in das nächste Raster, sonst tauchen sie sichtbar auf. Längste Kante des Quaders um den Actor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Streaming", meta = (ClampMin = "10", ClampMax = "200000", Units = "cm"))
	int32 MaxActorSizeCm = 25600;

	/** Bekommt ein Fernmodell. Aus bei Kleinteilen und Innenräumen, die aus der Ferne niemand sieht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Streaming")
	bool bHasDistanceModel = false;
};

/** Eine Stufe der Fernmodelle. */
USTRUCT(BlueprintType)
struct SLWORLD_API FSLDistanceModel
{
	GENERATED_BODY()

	/** Name des Assets HL_* im selben Ordner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Streaming", meta = (SLRequired))
	FName LayerName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Streaming", meta = (ClampMin = "1000", ClampMax = "1600000", Units = "cm"))
	int32 CellSizeCm = 51200;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Streaming", meta = (ClampMin = "1000", ClampMax = "2000000", Units = "cm"))
	int32 LoadingRangeCm = 300000;
};

UCLASS(BlueprintType)
class SLWORLD_API USLStreamingSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	USLStreamingSettings();

	/** Feinstes Raster, in das ein Actor dieser Größe passt. Innenräume zählen nicht mit, die legt nur eine Person fest. */
	const FSLStreamingGrid& FindGridForSize(double SizeCm) const;

	/** nullptr, wenn es das Raster nicht gibt. */
	const FSLStreamingGrid* FindGrid(FName Name) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** Vom groben zum feinen Raster. Das erste gilt für Actors ohne eigenen Eintrag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grid", meta = (SLRequired, TitleProperty = "Name"))
	TArray<FSLStreamingGrid> Grids;

	/** Raster für Innenräume. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grid", meta = (SLRequired))
	FName InteriorGridName;

	/** Von nah nach fern. Die letzte Stufe reicht bis zum Horizont. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grid", meta = (SLRequired, TitleProperty = "LayerName"))
	TArray<FSLDistanceModel> DistanceModels;

	/** Ost-West-Ausdehnung der Karte, gleich weit nach beiden Seiten der Mitte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grid", meta = (ClampMin = "1", ClampMax = "20", Units = "km"))
	float WorldLengthKm = 15.0f;

	/** Nord-Süd-Ausdehnung der Karte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Grid", meta = (ClampMin = "1", ClampMax = "20", Units = "km"))
	float WorldWidthKm = 10.0f;

	/** So weit schaut das Nachladen auf der Fahrstrecke voraus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Predict", meta = (ClampMin = "0", ClampMax = "15", Units = "s"))
	float LookAheadSec = 4.0f;

	/** Darunter reicht der Kreis um die Figur, eine Vorhersage lohnt sich nicht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Predict", meta = (ClampMin = "0", ClampMax = "100", Units = "km/h"))
	float MinSpeedKmh = 30.0f;

	/** Längste Strecke der Vorhersage, auch im Flugzeug. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Predict", meta = (ClampMin = "0", ClampMax = "2000", Units = "m"))
	float MaxDistanceM = 600.0f;

	/** Abstand der Ladekreise auf der Strecke. Höchstens das Doppelte der kleinsten Ladeentfernung, sonst laden Zellen zweimal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Predict", meta = (ClampMin = "10", ClampMax = "500", Units = "m"))
	float StepM = 80.0f;

	/** Zeit, über die Tempo und Kurve gemittelt werden. Kurze Schlenker ändern die Vorhersage nicht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Predict", meta = (ClampMin = "0.05", ClampMax = "2", Units = "s"))
	float SmoothingSec = 0.3f;

	/** Schneller bewegt sich nichts. Darüber war es ein Ortswechsel, und die Vorhersage beginnt von vorn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Predict", meta = (ClampMin = "600", ClampMax = "5000", Units = "km/h"))
	float MaxSpeedKmh = 1500.0f;

	/** Weiter weg von der Fahrspur gilt die eigene Richtung statt der Straße. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Predict", meta = (ClampMin = "0", ClampMax = "50", Units = "m"))
	float MaxLaneDistanceM = 8.0f;

	/** Größter Umkreis, den ein Vorladen bekommt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Preload", meta = (ClampMin = "50", ClampMax = "2000", Units = "m"))
	float MaxPreloadRadiusM = 1200.0f;

	/** Umkreis für die Frage, ob ein Ort geladen ist, wenn ihn niemand vorgeladen hat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Preload", meta = (ClampMin = "10", ClampMax = "500", Units = "m"))
	float ReadyRadiusM = 100.0f;

	/** So lange bleibt ein vorgeladener Ort nach der letzten Anfrage im Speicher. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Preload", meta = (ClampMin = "1", ClampMax = "120", Units = "s"))
	float PreloadHoldSec = 20.0f;

	/** So viele Orte dürfen gleichzeitig vorladen. Danach fällt der älteste weg. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Preload", meta = (ClampMin = "1", ClampMax = "8"))
	int32 MaxPreloadCount = 3;

	/** Grenze der Prüfung sl.Partition.Audit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Memory", meta = (ClampMin = "1", ClampMax = "500", Units = "MB"))
	int32 MaxCellMB = 60;

	/** Arbeitsspeicher aller geladenen Zellen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Memory", meta = (ClampMin = "100", ClampMax = "8000", Units = "MB"))
	int32 MaxCellsRamMB = 1800;

	/** Grafikspeicher aller geladenen Zellen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Memory", meta = (ClampMin = "100", ClampMax = "8000", Units = "MB"))
	int32 MaxCellsVramMB = 800;
};
