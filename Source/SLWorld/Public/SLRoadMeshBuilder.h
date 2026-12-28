// Baut Fahrbahn, Markierung, Gehweg und Leitplanke aus denselben Reihen, aus denen die Spuren entstehen.
//
// Die Formen sind reine Logik und testbar. Nur Write macht daraus im Editor ein Static Mesh mit Nanite.

#pragma once

#include "CoreMinimal.h"
#include "SLRoadPath.h"
#include "SLRoadTypes.h"
#include "UObject/Object.h"

#include "SLRoadMeshBuilder.generated.h"

class UStaticMesh;
class USLRoadSettings;
struct FSLJunctionShape;

/** Dreiecke mit Materialplätzen. Weltkoordinaten, bis Write sie relativ zum Actor macht. */
struct FSLRoadMesh
{
	struct FVertex
	{
		FVector Position;
		FVector Normal;

		/** In Metern. */
		FVector2D Uv;
	};

	struct FTriangle
	{
		int32 Corners[3];
		FName Slot;
	};

	TArray<FVertex> Vertices;
	TArray<FTriangle> Triangles;
};

/** Ein Streifen der Fahrbahn quer zur Richtung. */
struct FSLRoadBand
{
	/** Abstand von der Mittellinie, nach rechts positiv. */
	double LeftCm = 0.0;
	double RightCm = 0.0;

	bool bIsLine = false;

	/** Nur bei Linien: gestrichelt statt durchgezogen. */
	bool bIsDashed = false;
};

UCLASS()
class SLWORLD_API USLRoadMeshBuilder : public UObject
{
	GENERATED_BODY()

public:
	/** Materialplätze außer den Belägen. */
	static const FName MarkingSlot;
	static const FName CurbSlot;
	static const FName SidewalkSlot;
	static const FName RailSlot;

	/** Breite aller Linien wie in Modul 013. */
	static constexpr double LineCm = 12.0;

	/** So weit reicht jede Fahrbahn unter ihre Nachbarin, damit an Zellgrenzen kein Spalt bleibt. */
	static constexpr double OverlapCm = 10.0;

	/** Streifen einer Fahrbahn von links nach rechts, lückenlos. */
	static TArray<FSLRoadBand> MakeBands(const FSLRoadProfile& Profile);

	/** Fahrbahn mit Markierung. */
	static FSLRoadMesh BuildRoadway(const FSLRoadPath& Path, const FSLRoadProfile& Profile);

	/** Gehwege und Leitplanken. Leer, wenn es keine gibt. */
	static FSLRoadMesh BuildEdges(const FSLRoadPath& Path, const FSLRoadProfile& Profile, ESLRoadEdge Left, ESLRoadEdge Right);

	/** Kreuzungsfläche mit Überwegen und Haltelinien. */
	static FSLRoadMesh BuildJunction(const FSLJunctionShape& Shape, const FSLJunctionRecord& Record);

	/** Gehwege an den Ecken einer Kreuzung. Leer, wenn es keine gibt. */
	static FSLRoadMesh BuildCorners(const FSLJunctionShape& Shape, const FSLJunctionRecord& Record);

	/** Breite, die der Rand neben der Fahrbahn einnimmt. */
	static double GetEdgeWidthCm(ESLRoadEdge Edge);

#if WITH_EDITOR
	/**
	 * Schreibt die Form in ein leeres Static Mesh, relativ zu Origin. Kollision ist die Form selbst, damit Räder jede Wölbung spüren.
	 * Der Reibwert kommt vom Component, nicht von hier.
	 * Fehlende Materialien stehen im Log, das Mesh entsteht trotzdem.
	 */
	static void Write(UStaticMesh& Target, const FSLRoadMesh& Mesh, const FTransform& Origin, const USLRoadSettings& Settings);
#endif
};
