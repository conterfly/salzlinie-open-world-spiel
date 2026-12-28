// Bauplan der Platzhalter-Pflanzen. Gefüllt aus SourceData/015_Vegetation, wird nicht gespeichert.
// EditAnywhere ist nötig, weil der CSV-Import nur solche Felder füllt.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLPlantShapeTable.generated.h"

UENUM()
enum class ESLPlantForm : uint8
{
	/** Stamm, schräge Äste, runde Krone. */
	Broadleaf,
	/** Stamm bis zur Spitze, Äste in Etagen. */
	Conifer,
	/** Stamm ohne Äste, oben ein Schopf aus Wedeln. */
	Palm,
	/** Mehrere Triebe aus dem Boden. */
	Bush,
	/** Büschel aus Halmen. */
	Blades,
	/** Blätter knapp über dem Boden. */
	Mat
};

/** Eine Pflanze, das Mesh heißt SM_Veg_<Name>. */
USTRUCT()
struct FSLPlantShapeRow
{
	GENERATED_BODY()

	/** Zweiter Teil der ID in SLVegetationDef.csv. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Name;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	ESLPlantForm Form = ESLPlantForm::Broadleaf;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.02", ClampMax = "40"))
	float HeightM = 1.0f;

	/** Dicke in Brusthöhe, bei Büschen die eines Triebs. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "300"))
	float TrunkCm = 0.0f;

	/** Durchmesser von Krone, Busch oder Büschel. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.05", ClampMax = "40"))
	float WidthM = 1.0f;

	/** Höhe des untersten Asts als Anteil der Gesamthöhe. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "0.95"))
	float CrownStart01 = 0.0f;

	/** Äste, Wedel oder Triebe. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "64"))
	int32 BranchCount = 0;

	/** Blätter oder Halme insgesamt. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "1", ClampMax = "4000"))
	int32 LeafCount = 1;

	/** Länge eines Blatts oder Blattbüschels. Halme sind so lang wie die Pflanze hoch ist. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.5", ClampMax = "300"))
	float LeafCm = 10.0f;

	/** Breite im Verhältnis zur Länge. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.005", ClampMax = "1"))
	float LeafWidthFactor = 0.4f;

	/** Zeile in SLPlantLooks.csv, leer ohne Holz. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Wood;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Leaf;

	/** Anteil der Blätter mit dem Aussehen aus Flower. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "1"))
	float FlowerShare01 = 0.0f;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Flower;
};

/** Material MI_Veg_<Name>, eine Instanz von M_Foliage. */
USTRUCT()
struct FSLPlantLookRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName Name;

	/** Ein Name aus SLTextureSets.csv. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FName TextureSet;

	/** Kantenlänge der Textur in der Welt. Mit 2.048 px ergeben 2 m 1.024 px/m. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.1", ClampMax = "20"))
	float TextureSizeM = 1.0f;

	/** Jeder Kanal zwischen 45 und 240, das ist der erlaubte Bereich für Grundfarben. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FLinearColor Color = FLinearColor::White;

	/** Licht, das von hinten durch das Blatt scheint. Holz ist fast schwarz. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	FLinearColor LeafLight = FLinearColor::Black;

	/** Bewegung im Wind im Vergleich zu einem Baum. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "1"))
	float SwayShare01 = 1.0f;

	/** Weicht Figuren und Autos aus. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	bool bBendsUnderFeet = false;
};

UCLASS()
class SLEDITOR_API USLPlantShapeTable : public UObject
{
	GENERATED_BODY()

public:
	/** nullptr mit Log-Fehler, wenn eine Datei fehlt oder ein Aussehen unbekannt ist. */
	static USLPlantShapeTable* Load();

	const FSLPlantShapeRow* FindPlant(FName Name) const;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	TArray<FSLPlantShapeRow> Plants;

	UPROPERTY(EditAnywhere, Category = "SL|Vegetation")
	TArray<FSLPlantLookRow> Looks;
};
