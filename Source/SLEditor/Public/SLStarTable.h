// Sternkatalog aus SourceData/022_Himmel-und-Wolken/SLStarCatalog.csv, wird nicht gespeichert.
// EditAnywhere ist nötig, weil der CSV-Import nur solche Felder füllt.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLStarTable.generated.h"

/** Ein Stern, Ort für das Jahr 2000. */
USTRUCT()
struct FSLStarRow
{
	GENERATED_BODY()

	/** Nummer im Yale Bright Star Catalogue. */
	UPROPERTY(EditAnywhere, Category = "SL|Sky")
	int32 CatalogNumber = 0;

	/** Rektaszension: Winkel am Himmelsäquator, vom Frühlingspunkt nach Osten. */
	UPROPERTY(EditAnywhere, Category = "SL|Sky", meta = (ClampMin = "0", ClampMax = "360"))
	float AscensionDeg = 0.0f;

	/** Winkel über dem Himmelsäquator, nördlich positiv. */
	UPROPERTY(EditAnywhere, Category = "SL|Sky", meta = (ClampMin = "-90", ClampMax = "90"))
	float DeclinationDeg = 0.0f;

	/** Größenklasse. Je kleiner, desto heller, 5 Klassen sind das 100-Fache. */
	UPROPERTY(EditAnywhere, Category = "SL|Sky", meta = (ClampMin = "-1.5", ClampMax = "7.9"))
	float Magnitude = 6.0f;

	/** Farbe: rote Sterne sind kühl, blaue heiß. */
	UPROPERTY(EditAnywhere, Category = "SL|Sky", meta = (ClampMin = "1000", ClampMax = "50000"))
	float TemperatureK = 6000.0f;
};

UCLASS()
class SLEDITOR_API USLStarTable : public UObject
{
	GENERATED_BODY()

public:
	/** nullptr mit Log-Fehler, wenn die Datei fehlt oder fehlerhaft ist. */
	static USLStarTable* Load();

	UPROPERTY(EditAnywhere, Category = "SL|Sky")
	TArray<FSLStarRow> Stars;
};
