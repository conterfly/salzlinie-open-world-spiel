// Gemeinsame Typen der Vegetation: Arten, Boden und Plätze einzelner Pflanzen.

#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"

#include "SLPlantTypes.generated.h"

/** Schicht, in der eine Art wächst. Jede Schicht hat ihr eigenes Raster. */
UENUM(BlueprintType)
enum class ESLPlantLayer : uint8
{
	Tree,
	Bush,
	Grass,
	Cover,
	Count UMETA(Hidden)
};

/** Was ein PCG-Graph streut. */
UENUM(BlueprintType)
enum class ESLPlantSet : uint8
{
	/** Bäume und Büsche, fertig in der Karte gespeichert. */
	Woody,
	/** Gras und Bodendecker, entstehen im Spiel rund um die Kamera. */
	Ground,
	/** Straßenbäume in Baumscheiben. */
	Street
};

/** Ausgang des PCG-Knotens. Jede Gruppe hat eigene Kollision und Sichtweite. */
UENUM()
enum class ESLPlantGroup : uint8
{
	/** Stamm hält Autos auf. */
	Tree,
	/** Dünner Stamm, bremst nur. */
	ThinTree,
	Bush,
	Grass,
	Cover,
	/** Baumscheibe unter einem Straßenbaum. */
	Pit,
	Count UMETA(Hidden)
};

/** Werte einer Art, wie der Verteiler sie braucht. Kommt aus USLVegetationDef. */
struct FSLPlantSpecies
{
	ESLPlantLayer Layer = ESLPlantLayer::Tree;
	ESLPlantGroup Group = ESLPlantGroup::Tree;
	double ForestPerHa = 0.0;
	double MeadowPerHa = 0.0;
	/** Anteil an den Straßenbäumen, 0 = steht nie an der Straße. */
	double StreetShare = 0.0;
	double MaxSlopeDeg = 90.0;
	double MinHeightCm = -UE_DOUBLE_BIG_NUMBER;
	double MaxHeightCm = UE_DOUBLE_BIG_NUMBER;
	double MinMoisture01 = 0.0;
	double MaxMoisture01 = 1.0;
	double MinScale = 1.0;
	double MaxScale = 1.0;
	FSoftObjectPath Mesh;
};

/** Boden an einer Stelle. */
struct FSLPlantGround
{
	double HeightCm = 0.0;
	FVector Normal = FVector::UpVector;
	/** Anteil von Gras, Erde und Sand. Auf Asphalt, Beton, Pflaster und Schotter wächst nichts. */
	double Soil01 = 1.0;
	/** Davon Sand, dort ist es trocken. */
	double Sand01 = 0.0;
};

/** Eine Pflanze an ihrem Platz. */
struct FSLPlantSpot
{
	FVector Location = FVector::ZeroVector;
	FQuat Rotation = FQuat::Identity;
	double Scale = 1.0;
	/** Stelle in der Artenliste. */
	int32 Species = INDEX_NONE;
};

/** Gerader Bordstein mit Gehweg, an dem Straßenbäume stehen dürfen. */
struct FSLPlantCurb
{
	/** Oberkante an der Fahrbahn. */
	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	/** Waagerecht und normiert, von der Fahrbahn zu den Häusern. */
	FVector Inward = FVector::ForwardVector;
};

/** Regeln, die für alle Arten gelten. Kommt aus USLVegetationSettings. */
struct FSLPlantRules
{
	double ForestShare01 = 0.35;
	double ForestPatchCm = 26000.0;
	double MoisturePatchCm = 15000.0;
	/** Zusätzlicher Abstand zum Ende von Gehweg oder Standstreifen. */
	double WoodyRoadGapCm = 100.0;
	double GroundRoadGapCm = 30.0;
	double WoodyBlockGapCm = 300.0;
	double GroundBlockGapCm = 30.0;
	double StreetSpacingCm = 1200.0;
	double StreetCornerGapCm = 1000.0;
	/** Breite des Pflanzstreifens am Bordstein. */
	double PlantingStripCm = 100.0;
};
