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

/** Wo eine Pflanze aufgewachsen ist. Danach richten sich Krone und Äste. */
UENUM(BlueprintType)
enum class ESLPlantHabit : uint8
{
	/** Frei auf der Wiese. */
	Open,
	/** Zwischen Nachbarn: schlank, mit hoher Krone. */
	Forest,
	/** An der Straße, unten aufgeastet. */
	Street,
	Count UMETA(Hidden)
};

/** Klima einer Gegend. Danach richtet sich, welche Arten es dort gibt. */
UENUM(BlueprintType)
enum class ESLPlantClimate : uint8
{
	/** Küste und Städte: mild, trockene Sommer. */
	Coast,
	/** Nadelwald und Bergwiesen. */
	Mountain,
	Desert,
	/** Sümpfe, Mangroven und Inseln. */
	Swamp,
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

/** Ein einzeln gewachsenes Exemplar einer Art. */
struct FSLPlantVariant
{
	FSoftObjectPath Mesh;
	ESLPlantHabit Habit = ESLPlantHabit::Open;
};

/** Werte einer Art, wie der Verteiler sie braucht. Kommt aus USLVegetationDef. */
struct SLWORLD_API FSLPlantSpecies
{
	/** Stelle in Variants für diesen Standort. Gibt es dafür kein eigenes Exemplar, nimmt sie ein frei gewachsenes. INDEX_NONE ohne Exemplare. */
	int32 ChooseVariant(ESLPlantHabit Habit, double Chance) const;

	bool LivesIn(ESLPlantClimate Climate) const { return (ClimateMask & 1u << static_cast<uint32>(Climate)) != 0u; }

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
	/** Ein dicker Baum steht näher an der Mitte seiner Zelle, sonst wüchsen zwei ineinander. */
	double TrunkCm = 0.0;
	/** Ein Bit je ESLPlantClimate. */
	uint32 ClimateMask = ~0u;
	TArray<FSLPlantVariant> Variants;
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
	ESLPlantClimate Climate = ESLPlantClimate::Coast;
};

/** Eine Pflanze an ihrem Platz. */
struct FSLPlantSpot
{
	FVector Location = FVector::ZeroVector;
	FQuat Rotation = FQuat::Identity;
	/** Breite und Höhe sind verschieden, damit auch dasselbe Exemplar nie zweimal gleich aussieht. */
	FVector Scale = FVector::OneVector;
	/** Stelle in der Artenliste. */
	int32 Species = INDEX_NONE;
	/** Stelle in FSLPlantSpecies::Variants. */
	int32 Variant = INDEX_NONE;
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
	/** Klima der ganzen Karte. Der Boden kann es an jeder Stelle ändern. */
	ESLPlantClimate Climate = ESLPlantClimate::Coast;
	double ForestShare01 = 0.35;
	double ForestPatchCm = 26000.0;
	double MoisturePatchCm = 15000.0;
	/** Größe der Flecken, in denen eine Art überwiegt. Dadurch sieht jede Wiese anders aus. */
	double MixPatchCm = 3500.0;
	/** Mehr Bäume stehen auf keinem Hektar Wald. Wollen die Arten eines Klimas zusammen mehr, teilen sie sich den Platz nach ihren Anteilen. */
	double MaxTreesPerHa = 600.0;
	/** Zusätzlicher Abstand zum Ende von Gehweg oder Standstreifen. */
	double WoodyRoadGapCm = 100.0;
	double GroundRoadGapCm = 30.0;
	double WoodyBlockGapCm = 300.0;
	double GroundBlockGapCm = 30.0;
	double StreetSpacingCm = 1200.0;
	double StreetCornerGapCm = 1000.0;
	/** Breite des Pflanzstreifens am Bordstein. */
	double PlantingStripCm = 100.0;

	/** So viele Lücken liegen zwischen den Bäumen an einem Bordstein. INDEX_NONE, wenn dort keine stehen. */
	int32 GetStreetGapCount(double CurbCm) const
	{
		const double UsableCm = CurbCm - 2.0 * StreetCornerGapCm;
		return StreetSpacingCm > 0.0 && UsableCm >= 0.0 ? FMath::FloorToInt32(UsableCm / StreetSpacingCm) : INDEX_NONE;
	}

	/** Abstand des ersten Baums vom Anfang des Bordsteins. Die Reihe steht mittig. */
	double GetFirstStreetTreeCm(double CurbCm) const { return (CurbCm - GetStreetGapCount(CurbCm) * StreetSpacingCm) / 2.0; }
};
