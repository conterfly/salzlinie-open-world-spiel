// Flächen, auf denen nichts wachsen darf: Straßen mit Gehweg und Standstreifen, Gebäude und Baublöcke.

#pragma once

#include "CoreMinimal.h"

class FSLRoadGraph;

class SLWORLD_API FSLPlantClearings
{
public:
	void SetRoads(TSharedPtr<const FSLRoadGraph> InRoads) { Roads = MoveTemp(InRoads); }

	/** Rechteck am Boden. Local liegt in den Achsen von Frame, die Höhe spielt keine Rolle. */
	void AddBlock(const FTransform& Frame, const FBox& Local);

	/** Nur, was höchstens ReachCm neben Area liegt. Macht die vielen Abfragen eines Kartenstücks schnell. */
	FSLPlantClearings Cut(const FBox2D& Area, double ReachCm) const;

	/** RoadGapCm zählt ab dem Ende von Gehweg oder Standstreifen. Unter Brücken ist ebenfalls nichts frei. */
	bool IsFree(const FVector& Place, double RoadGapCm, double BlockGapCm) const;

	int32 GetBlockCount() const { return Blocks.Num(); }
	bool HasRoads() const { return Roads.IsValid(); }

private:
	struct FBlock
	{
		FVector2D Center = FVector2D::ZeroVector;
		/** Normiert, die zweite Achse steht senkrecht darauf. */
		FVector2D AxisX = FVector2D(1.0, 0.0);
		FVector2D HalfSize = FVector2D::ZeroVector;

		double GetDistCm(const FVector2D& Place) const;
	};

	bool IsFreeOfRoads(const FVector& Place, double GapCm) const;

	TSharedPtr<const FSLRoadGraph> Roads;
	TArray<FBlock> Blocks;
};
