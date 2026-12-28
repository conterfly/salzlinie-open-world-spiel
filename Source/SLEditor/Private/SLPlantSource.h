// Was jede Bauanleitung für Pflanzen braucht: Tabellenzeile, Standort, Zufall und Rinde.

#pragma once

#include "CoreMinimal.h"
#include "SLPlantMesh.h"
#include "SLPlantNoise.h"
#include "SLPlantOrgans.h"
#include "SLPlantShapeTable.h"

/** Bäume stecken so tief im Boden, damit sie am Hang nicht schweben. */
constexpr double PlantBuriedCm = 40.0;

class FSLPlantSource
{
public:
	FSLPlantSource(const USLPlantShapeTable& Table, const FSLPlantShapeRow& InRow, int32 InVariant);

	/** Holz: Kriechende Zwergsträucher bis große Bäume. */
	FSLPlantMesh GrowWoody();
	FSLPlantMesh GrowPalm();
	FSLPlantMesh GrowGrass();
	FSLPlantMesh GrowRosette();

private:
	double Random(double Min, double Max) { return FMath::Lerp(Min, Max, Dice.Next()); }
	FVector RandomDirection() { return FVector(Random(-1.0, 1.0), Random(-1.0, 1.0), Random(-1.0, 1.0)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector); }
	static uint8 ToByte(double Value01) { return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value01, 0.0, 1.0) * 255.0)); }

	/** Ein Stamm biegt sich unten kaum und oben am meisten, wie ein eingespannter Stab. */
	double GetTrunkShare(const FVector& Point) const { return FMath::Square(FMath::Clamp(Point.Z / HeightCm, 0.0, 1.0)); }

	/** Rinde mit Relief für einen Ast. */
	FSLTubeLook MakeBark(int32 Limb, uint8 Beat);

	/** Dünner Stiel in der Farbe der Blätter. */
	FSLTubeLook MakeStalk(int32 Limb, uint8 Beat);

	/** Materialien für Organe. Leaf ist das Aussehen der Blätter, sonst wie in der Tabelle. */
	FSLOrganSlots GetSlots();

	/** Mehrere Formen des Blatts, damit nicht jedes gleich aussieht. */
	TArray<FSLPlantOrgan> MakeLeaves();
	TArray<FSLPlantOrgan> MakeFlowers();

	const FSLPlantShapeRow& Row;
	const FSLTextureSetRow* Bark = nullptr;
	double BarkSizeCm = 100.0;
	int32 Variant;
	ESLPlantHabit Habit;
	int32 Seed;
	FSLPlantDice Dice;
	double HeightCm;
	FSLPlantMesh Mesh;
};
