// Gewachsene Pflanze aus Dreiecken mit weichen Kanten, noch ohne Engine-Mesh. Einheiten: cm.
//
// FSLMeshShape ist für Gebäude mit harten Kanten gedacht. Ein Baum hat Hunderttausende Dreiecke, gemeinsame Ecken
// und zu jeder Ecke Werte für Wind und eigene Form, deshalb ein eigener, einfacher Behälter.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct FSLPlantVertex
{
	FVector3f Place = FVector3f::ZeroVector;
	FVector3f Normal = FVector3f::UpVector;
	/** Holz: Meter auf der Rinde. Blatt: quer und längs von 0 bis 1. */
	FVector2f Uv = FVector2f::ZeroVector;
	/** Anteile für den Wind: Rot Stamm, Grün Ast, Blau Blatt, Alpha Takt. */
	FColor Motion = FColor(0, 0, 0, 0);
	/** Stelle in FSLPlantMesh::Limbs. */
	int32 Limb = 0;
	/** Eigener Farbton des Blatts, 0 bis 1. */
	float Tone01 = 0.5f;
};

/** Hauptast, Agavenblatt oder Kaktusscheibe: ein Teil, das man einzeln abschneiden kann. */
struct FSLPlantLimb
{
	/** Ansatz, dort liegt nach einem Schnitt die Wunde. */
	FVector3f Base = FVector3f::ZeroVector;
	/** Nummer geteilt durch die Zahl der Teile. 0 beim Stamm, sonst bei jedem Teil anders. */
	float Seed01 = 0.0f;
};

struct SLEDITOR_API FSLPlantMesh
{
	struct FTriangle
	{
		/** Reihum in der Richtung, die die Engine für die Vorderseite erwartet. */
		FIntVector Corners = FIntVector::ZeroValue;
		int32 Slot = 0;
	};

	TArray<FSLPlantVertex> Vertices;
	TArray<FTriangle> Triangles;
	TArray<FName> Slots;
	/** Der erste Eintrag ist der Stamm. */
	TArray<FSLPlantLimb> Limbs = { FSLPlantLimb() };

	/** Vereinfachte Körper für die Kollision, jeder für sich konvex. */
	TArray<TArray<FVector>> Hulls;

	/** Stelle eines Materials in Slots, legt es bei Bedarf an. */
	int32 GetSlot(FName Name);

	/** Dreieck, dessen Vorderseite grob nach Outward zeigt. */
	void AddTriangle(int32 A, int32 B, int32 C, const FVector3f& Outward, int32 Slot);

	void AddHull(const FBox& Box);

	/** Säule von einer Stelle zur anderen, darf schief stehen. */
	void AddColumnHull(const FVector& Bottom, const FVector& Top, double RadiusCm);

	/** Entfernt Materialien ohne Flächen, zum Beispiel wenn ein Exemplar gerade nicht blüht. Jedes wäre ein leerer Zeichenaufruf. */
	void DropEmptySlots();

	FBox GetBounds() const;

	/** Sucht ungültige Ecken, Normalen und Flächen. Leer, wenn alles stimmt. */
	TArray<FString> FindProblems() const;
};

/** Stelle auf der Mittellinie eines Asts. */
struct FSLTubePoint
{
	FVector Place = FVector::ZeroVector;
	double RadiusCm = 1.0;
	/** Anteil für den Wind im grünen Kanal. */
	double BranchShare01 = 0.0;
};

/** Rinde eines Asts. */
struct FSLTubeLook
{
	int32 Slot = 0;
	int32 Limb = 0;
	uint8 Beat = 0;
	/** Kantenlänge der Rindentextur. */
	double TextureSizeCm = 100.0;
	/** Versatz auf der Rinde, damit nicht alle Äste gleich anfangen. */
	double OffsetCm = 0.0;
	/** Höhe der Rinde in cm an einer Stelle der Textur, U und V von 0 bis 1. Leer bei glatter Rinde. */
	TFunction<double(double U, double V)> Relief;
	/** Zusätzliche Verformung des Radius: Winkel, Stelle auf der Achse, Radius. Leer ohne. */
	TFunction<double(double AngleRad, const FVector& Place, double RadiusCm)> Shape;
	/** Anteil für den Wind im roten Kanal. */
	TFunction<double(const FVector& Place)> TrunkShare;
};

struct SLEDITOR_API FSLPlantTube
{
	/** Runder Ast entlang einer Linie. Dicke Stellen bekommen mehr Ecken, dünne weniger. */
	static void Add(FSLPlantMesh& Mesh, TConstArrayView<FSLTubePoint> Points, const FSLTubeLook& Look, bool bCapEnd);

	/** Weiche Linie durch alle Punkte, dichter an dicken Stellen. */
	static TArray<FSLTubePoint> Refine(TConstArrayView<FSLTubePoint> Points);
};
