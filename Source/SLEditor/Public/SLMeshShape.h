// Form eines Bauteils aus Vielecken, noch ohne Engine-Mesh. Einheiten: cm, Texturkoordinaten in m.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLMeshShape
{
	struct FFace
	{
		/** Stellen in Points, reihum in der Richtung, die die Engine für die Außenseite erwartet. */
		TArray<int32> Corners;
		FVector Normal = FVector::ZeroVector;
		FName Slot;

		/** Farbe je Ecke, leer ohne Painter. */
		TArray<FColor> Colors;
	};

	/** Dreieck als Stellen in FFace::Corners. */
	using FTriangle = FIntVector;

	TArray<FVector> Points;
	TArray<FFace> Faces;

	/** Vereinfachte Körper für die Kollision, jeder für sich konvex. */
	TArray<TArray<FVector>> Hulls;

	/** Färbt die Ecken aller folgenden Flächen, z. B. mit Anteilen für den Wind. */
	TFunction<FColor(const FVector& Point)> Painter;

	/** Kanten, die flacher sind als dieser Winkel, wirken rund. 0 = alle Kanten hart. */
	double SmoothDeg = 0.0;

	/** Ebene Fläche. Die Reihenfolge der Ecken ist frei, Outward zeigt grob nach außen. */
	void AddFace(TConstArrayView<FVector> Corners, const FVector& Outward, FName Slot);

	/**
	 * Körper zwischen zwei Vielecken mit gleich vielen Ecken. Seiten verbinden Ecke mit Ecke.
	 * Für NAME_None entfällt die jeweilige Endfläche.
	 */
	void AddLoft(TConstArrayView<FVector> Start, TConstArrayView<FVector> End, FName SideSlot, FName StartSlot, FName EndSlot);

	/** Geschlossener Körper in einem Material. */
	void AddLoft(TConstArrayView<FVector> Start, TConstArrayView<FVector> End, FName Slot) { AddLoft(Start, End, Slot, Slot, Slot); }

	void AddBox(const FBox& Box, FName Slot);

	void AddHull(const FBox& Box);

	/** Texturkoordinate eines Punktes auf einer Fläche. Glas zählt nach oben, alles andere nach unten. */
	static FVector2D GetUv(const FVector& Point, const FFace& Face);

	/** Zerlegt eine Fläche. Leer, wenn sie nicht von einer Ecke aus überschaubar ist. */
	TArray<FTriangle> Triangulate(const FFace& Face) const;

	/** Senkrechte je Ecke einer Fläche, über weiche Kanten gemittelt. Erst alle Ecken der ersten Fläche, dann die der zweiten und so weiter. */
	TArray<FVector> GetCornerNormals() const;

	/** Alle Materialplätze in der Reihenfolge ihres Auftretens. */
	TArray<FName> GetSlots() const;

	FBox GetBounds() const { return FBox(Points); }

	/** Sucht offene Kanten und nicht zerlegbare Flächen. Leer, wenn die Form geschlossen ist. */
	TArray<FString> FindProblems() const;

	/** Schiebt jede Kante eines konvexen Vielecks um InsetCm nach innen. */
	static TArray<FVector> Inset(TConstArrayView<FVector> Polygon, double InsetCm);

	/** Senkrechte auf einem ebenen Vieleck, Länge 1. Null, wenn es keine Fläche hat. */
	static FVector GetNormal(TConstArrayView<FVector> Polygon);

	/** Materialplatz der Fenster. */
	static const FName GlassSlot;

private:
	int32 AddPoint(const FVector& Point);

	/** Gleiche Orte teilen sich einen Punkt, sonst entstünden Haarrisse. */
	TMap<FIntVector, int32> PointsByCell;
};
