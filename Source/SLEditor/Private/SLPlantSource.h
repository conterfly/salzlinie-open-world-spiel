// Was jede Bauanleitung für Pflanzen braucht: Tabellenzeile, Standort, Zufall und Rinde.

#pragma once

#include "CoreMinimal.h"
#include "SLPlantMesh.h"
#include "SLPlantNoise.h"
#include "SLPlantOrgans.h"
#include "SLPlantShapeTable.h"

/** Bäume stecken so tief im Boden, damit sie am Hang nicht schweben. */
constexpr double PlantBuriedCm = 40.0;

/** Goldener Winkel: So dreht sich an den meisten Pflanzen jedes Blatt gegen das vorige. */
constexpr double GoldenTurnDeg = 137.508;

/** Bis hierher kommt man mit der Nase ans Laub. Darüber reichen Blätter aus weniger Flächen. */
constexpr double NearLeafCm = 450.0;

/** Ein Palmwedel. */
struct FSLFrond
{
	FVector Base = FVector::ZeroVector;
	double YawRad = 0.0;
	/** Steigung am Ansatz und wie weit er sich bis zur Spitze neigt. */
	double RiseDeg = 45.0;
	double DroopDeg = 60.0;
	double LengthCm = 300.0;
	/** 0 = noch gefaltet, 1 = ganz offen. */
	double Open01 = 1.0;
	FName Look;
	bool bDry = false;
};

class FSLPlantSource
{
public:
	FSLPlantSource(const USLPlantShapeTable& Table, const FSLPlantShapeRow& InRow, int32 InVariant);

	/** Holz: Kriechende Zwergsträucher bis große Bäume. */
	FSLPlantMesh GrowWoody();
	FSLPlantMesh GrowPalm();
	FSLPlantMesh GrowCactus();
	FSLPlantMesh GrowPads();
	FSLPlantMesh GrowGrass();
	FSLPlantMesh GrowRosette();

private:
	double Random(double Min, double Max) { return FMath::Lerp(Min, Max, Dice.Next()); }
	FVector RandomDirection() { return FVector(Random(-1.0, 1.0), Random(-1.0, 1.0), Random(-1.0, 1.0)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector); }
	static uint8 ToByte(double Value01) { return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value01, 0.0, 1.0) * 255.0)); }

	/** Ein Stamm biegt sich unten kaum und oben am meisten, wie ein eingespannter Stab. */
	double GetTrunkShare(const FVector& Point) const { return FMath::Square(FMath::Clamp(Point.Z / SwayTopCm, 0.0, 1.0)); }

	/** Richtung, die um OpenDeg von Axis absteht, gedreht um TurnDeg. */
	static FVector Spread(const FVector& Axis, double OpenDeg, double TurnDeg);

	/** Rinde mit Relief für einen Ast. */
	FSLTubeLook MakeBark(int32 Limb, uint8 Beat);

	/** Glatter Stiel ohne Rinde. */
	FSLTubeLook MakeStalk(FName Look, int32 Limb, uint8 Beat);

	/** Dünner gerader oder gebogener Stiel. */
	void AddStalk(const FSLTubeLook& Look, TConstArrayView<FVector> Places, double StartRadiusCm, double EndRadiusCm, double BranchShare01);

	/** Materialien für Organe, wie sie in der Tabelle stehen. */
	FSLOrganSlots GetSlots();

	/** Alle Teile eines Organs aus einem Material. */
	FSLOrganSlots GetOneSlot(FName Look);

	/** Hauptast mit eigenem Drehpunkt. */
	int32 AddLimb(const FVector& Base);

	/** Säulen entlang eines Stamms, denn kaum einer ist gerade. */
	void AddTrunkHulls(TConstArrayView<FSLTubePoint> Points);

	/** Geschlossene Haut aus Ringen mit je CornerCount Ecken. Middles sind die Mitten der Ringe samt Anteil für den Wind. */
	void AddSkin(TConstArrayView<FVector> Places, TConstArrayView<FSLTubePoint> Middles, int32 CornerCount, const FVector2D& UvSpan, const FSLTubeLook& Look);

	/** Mehrere Formen des Blatts, damit nicht jedes gleich aussieht. bFar: mit weniger Flächen für hohe Kronen. */
	TArray<FSLPlantOrgan> MakeLeaves(bool bFar);
	TArray<FSLPlantOrgan> MakeFlowers(bool bFar);

	/** Teile des Holzes. */
	void FitWidth(TArray<FSLTreeNode>& Nodes) const;
	TArray<int32> FindLimbs(TConstArrayView<FSLTreeNode> Nodes);
	TArray<double> GetBranchShares(TConstArrayView<FSLTreeNode> Nodes, TConstArrayView<int32> LimbOfNode) const;
	void AddWood(TConstArrayView<FSLTreeNode> Nodes, TConstArrayView<int32> LimbOfNode, TConstArrayView<double> Shares);
	void AddStubs(TConstArrayView<FSLTreeNode> Nodes);
	/** Trockene Blätter, die an den Armen von Yuccas hängen bleiben. */
	void AddDryLeaves(TConstArrayView<FSLTreeNode> Nodes, TConstArrayView<int32> LimbOfNode, TConstArrayView<double> Shares);
	void AddStilts(TConstArrayView<FSLTreeNode> Nodes);
	void AddTwigs(TConstArrayView<FSLTreeNode> Nodes, TConstArrayView<int32> LimbOfNode, TConstArrayView<double> Shares);
	void AddTwig(const FVector& Start, const FVector& Direction, double LengthCm, int32 Limb, double BranchShare01, double Light01, const FVector& Outward);
	void AddWoodHulls(TConstArrayView<FSLTreeNode> Nodes);

	/** Teile der Palmen. */
	void AddBoots(TConstArrayView<FSLTubePoint> Trunk);
	void AddFrond(const FSLFrond& Frond);
	void AddFan(const FSLFrond& Frond);
	void AddBunch(const FVector& Base, double YawRad);

	/** Teile der Kakteen. */
	void AddRibbedStem(TConstArrayView<FSLTubePoint> Points, int32 Limb, uint8 Beat);
	void AddPad(const FVector& Base, const FVector& Direction, const FVector& Face, double LengthCm, int32 Limb, double BranchShare01, uint8 Beat);

	const FSLPlantShapeRow& Row;
	const FSLTextureSetRow* Bark = nullptr;
	double BarkSizeCm = 100.0;
	int32 Variant;
	ESLPlantHabit Habit;
	int32 Seed;
	FSLPlantDice Dice;
	double HeightCm;
	/** Ab hier schwingt der Stamm mit vollem Ausschlag. */
	double SwayTopCm = 100.0;
	FSLPlantMesh Mesh;

	/** Vorlagen, aus denen AddTwig stempelt. */
	TArray<FSLPlantOrgan> Leaves;
	TArray<FSLPlantOrgan> FarLeaves;
	TArray<FSLPlantOrgan> Flowers;
	TArray<FSLPlantOrgan> FarFlowers;
};
