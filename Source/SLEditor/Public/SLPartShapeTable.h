// Maße der Bauteile, die es je Stil gibt. Gefüllt aus SourceData/013_Gebaeude, wird nicht gespeichert.
// EditAnywhere ist nötig, weil der CSV-Import nur solche Felder füllt.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLPartShapeTable.generated.h"

/** Öffnung in einem Fassadenteil von 3 m Breite, mittig. Eine Zeile je Fenster und Tür. */
USTRUCT()
struct FSLOpeningRow
{
	GENERATED_BODY()

	/** Name in FSLPartCatalog, z. B. Window_Brick_A */
	UPROPERTY(EditAnywhere, Category = "SL|Building")
	FName Part;

	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "50", ClampMax = "265"))
	double WidthCm = 120.0;

	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "50", ClampMax = "300"))
	double HeightCm = 160.0;

	/** Unterkante über dem Fußboden. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "200"))
	double SillCm = 80.0;

	/** Flügel nebeneinander. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "1", ClampMax = "8"))
	int32 PaneCount = 2;

	/** Höhe des Querholms über der Unterkante, 0 = keiner. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "250"))
	double TransomCm = 0.0;

	/** Gemauerter Pfeiler in der Mitte, 0 = keiner. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "100"))
	double PillarCm = 0.0;

	/** Breite der Einfassung, 0 = keine. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "20"))
	double SurroundCm = 0.0;

	/** Vorsprung der Fensterbank, 0 = keine. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "20"))
	double LedgeCm = 0.0;

	/** Vorsprung der Verdachung über der Öffnung, 0 = keine. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "60"))
	double HoodCm = 0.0;

	/** Tiefe des Balkons. 0 = kein Balkon. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "150"))
	double BalconyCm = 0.0;

	/** Geländer am Balkon oder direkt vor der Öffnung. */
	UPROPERTY(EditAnywhere, Category = "SL|Building")
	bool bRailing = false;
};

/** Querschnitt eines Gesimses, eine Zeile je Stil und Lage. */
USTRUCT()
struct FSLCorniceRow
{
	GENERATED_BODY()

	/** Name des geraden Teils, z. B. Cornice_Brick_Floor. Das Eckteil heißt gleich mit Corner am Ende. */
	UPROPERTY(EditAnywhere, Category = "SL|Building")
	FName Part;

	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "1", ClampMax = "60"))
	double ProjectionCm = 6.0;

	/** Höhe unter und über der Geschosslinie. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "60"))
	double DropCm = 8.0;

	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "20"))
	double RiseCm = 8.0;

	/** Schräge an der Unterseite. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "40"))
	double BevelCm = 0.0;
};

/** Eine Materialinstanz MI_<Name>. */
USTRUCT()
struct FSLFacadeMaterialRow
{
	GENERATED_BODY()

	/** Materialplatz, bei Ground, Wall und Trim mit Stil davor, z. B. Brick_Wall */
	UPROPERTY(EditAnywhere, Category = "SL|Building")
	FName Name;

	UPROPERTY(EditAnywhere, Category = "SL|Building")
	FLinearColor Color = FLinearColor::Gray;

	/** Zweite Wandfarbe für Color Mix 01 = 1. */
	UPROPERTY(EditAnywhere, Category = "SL|Building")
	FLinearColor SecondColor = FLinearColor::Gray;

	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "1"))
	float RoughnessFactor = 0.8f;

	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "1"))
	float MetallicFactor = 0.0f;

	/** Kantenlänge der Textur in der Welt. Mit 2.048 px ergeben 2 m 1.024 px/m, 4 m ergeben 512 px/m. */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0.1", ClampMax = "20"))
	float TextureSizeM = 2.0f;

	/** 1 = Boden unter freiem Himmel, auf dem Pfützen stehen können (Modul 026). */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "1"))
	float PuddleShare01 = 0.0f;

	/** 1 = Boden, auf dem man Fußabdrücke, Matsch und Reifenspuren sieht (Modul 026). */
	UPROPERTY(EditAnywhere, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "1"))
	float PrintShare01 = 0.0f;

	/** Name aus SLTextureSets.csv (Modul 025). */
	UPROPERTY(EditAnywhere, Category = "SL|Building")
	FName TextureSet;
};

UCLASS(Transient)
class SLEDITOR_API USLPartShapeTable : public UObject
{
	GENERATED_BODY()

public:
	/** nullptr mit Log-Fehler, wenn eine Datei fehlt, einen Fehler hat oder nicht zu FSLPartCatalog passt. */
	static USLPartShapeTable* Load();

	const FSLOpeningRow* FindOpening(FName Part) const;
	const FSLCorniceRow* FindCornice(FName Part) const;

	UPROPERTY()
	TArray<FSLOpeningRow> Openings;

	UPROPERTY()
	TArray<FSLCorniceRow> Cornices;

	UPROPERTY()
	TArray<FSLFacadeMaterialRow> Materials;
};
