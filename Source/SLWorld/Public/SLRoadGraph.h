// Fertiges Straßennetz zum Fragen: nächste Spur und schnellster Weg. Ändert sich nie, deshalb darf jeder Thread fragen.
//
// Heißt FSLRoadGraph, die Schnittstelle für andere Module ist ISLRoadGraph in SLCore.

#pragma once

#include "CoreMinimal.h"
#include "Containers/StaticArray.h"
#include "SLRoadGraphData.h"

/** Stelle auf einer Spur. */
struct FSLLanePlace
{
	int32 Lane = INDEX_NONE;

	/** Entlang der Spur in Fahrtrichtung. */
	double AlongCm = 0.0;

	FVector Position = FVector::ZeroVector;

	/** Normiert. */
	FVector Direction = FVector::ForwardVector;
};

struct FSLRoadRoute
{
	/** Kanten in der Reihenfolge der Fahrt, leer ohne Verbindung. */
	TArray<int32> Edges;

	/** Spuren in der Reihenfolge der Fahrt, auch die über Kreuzungen. */
	TArray<int32> Lanes;

	/** Von Start bis Ziel, auf den Spurmitten. */
	TArray<FVector> Points;

	double TimeSec = 0.0;

	/** So viele Kanten hat die Suche angesehen. */
	int32 VisitedCount = 0;
};

class SLWORLD_API FSLRoadGraph
{
public:
	explicit FSLRoadGraph(FSLRoadGraphData&& InData);

	/** Nächste Stelle auf irgendeiner Spur, räumlich gemessen: Unter einer Brücke gewinnt die untere Straße. Lane ist INDEX_NONE ohne Netz. */
	FSLLanePlace FindNearestLane(const FVector& Location) const;

	/** Schnellster erlaubter Weg, auf höchstens 5 % genau. */
	FSLRoadRoute FindRoute(const FVector& From, const FVector& To) const;

	/** Kreuzung mit dieser Nummer, INDEX_NONE, wenn es sie nicht gibt. */
	int32 FindNode(const FGuid& JunctionId) const;

	/** Zustand der Ampel an einem Arm zu einer Zeit. None ohne Ampel. */
	ESLSignal GetSignal(int32 Node, int32 Arm, double TimeSec) const;

	/** Zeit bis zum nächsten Wechsel an dieser Kreuzung, 0 ohne Ampel. */
	double GetTimeToChangeSec(int32 Node, double TimeSec) const;

	/** Kanten, die von der ersten aus nicht erreichbar sind oder von denen man nicht zurückkommt. Leer bei einem zusammenhängenden Netz. */
	TArray<int32> FindUnreachableEdges() const;

	/** Länge aller Straßen, jede Richtung nur einmal. */
	double GetRoadLengthCm() const;

	const FSLRoadGraphData& GetData() const { return Data; }

	int64 GetAllocatedSize() const;

private:
	/** Quader über vier Nachfolgern, die untersten über einem Stück einer Spur. */
	struct FBounds
	{
		FVector3f Min;
		FVector3f Max;

		double GetDistSquared(const FVector3f& Point) const;
	};

	/** Zusammenhängendes Stück einer Spur. */
	struct FRun
	{
		int32 Lane = 0;
		int32 FirstPoint = 0;
		int32 LastPoint = 0;
	};

	static constexpr int32 Fanout = 4;
	static constexpr int32 RunLength = 8;

	static constexpr int32 LandmarkCount = 8;

	/** Alles, was die Wegsuche über eine Kante wissen muss. Liegt beieinander, denn sie fragt Tausende davon ab. */
	struct FSearchEdge
	{
		/** Fahrzeiten vom Ende jeder Marke zum Ende dieser Kante und zurück. Marken sind weit verteilte Kanten. */
		TStaticArray<float, LandmarkCount> FromMarkSec{ InPlace, 0.0f };
		TStaticArray<float, LandmarkCount> ToMarkSec{ InPlace, 0.0f };

		/** Fahrzeit über die ganze Kante. */
		float DriveSec = 0.0f;
	};

	/** Übergang, von der Zielkante aus gesehen. */
	struct FIncoming
	{
		int32 FromEdge = INDEX_NONE;
		float TimeSec = 0.0f;
	};

	void BuildTree();
	FSLRoadRoute MakeRoute(const TArray<int32>& Edges, const FSLLanePlace& From, const FSLLanePlace& To) const;
	void AddLaneTo(FSLRoadRoute& Route, int32 Lane, double FromCm, double ToCm) const;

	/** Übergang zwischen zwei Kanten, der am nächsten an der bisherigen Spur beginnt. */
	const FSLRoadTurn* FindTurn(int32 FromEdge, int32 ToEdge, int32 CurrentLane) const;

	double GetDriveSec(int32 Edge, double WayCm) const;

	/** Kürzeste Fahrzeit vom Ende einer Kante zum Ende jeder anderen, bei bTowards von jeder anderen zu ihr. */
	TArray<float> MeasureTimes(int32 Start, bool bTowards) const;

	void BuildSearchEdges();

	/** Fahrzeit zwischen den Enden zweier Kanten, nie zu hoch geschätzt. */
	static double GetMinTimeSec(const FSearchEdge& From, const FSearchEdge& To);

	FSLRoadGraphData Data;
	TMap<FGuid, int32> NodesById;

	/** Nach Lage sortiert. */
	TArray<FRun> Runs;

	/** Ebenen des Suchbaums von unten nach oben, die unterste hat einen Quader je Stück in Runs. */
	TArray<TArray<FBounds>> Levels;

	/** Je Kante. Damit weiß die Wegsuche früh, welche Richtung sich lohnt. Ohne das sähe sie auf der ganzen Karte nach. */
	TArray<FSearchEdge> SearchEdges;

	/** Alle Übergänge nach Zielkante sortiert. FirstIncoming hat einen Eintrag mehr als es Kanten gibt. */
	TArray<FIncoming> Incoming;
	TArray<int32> FirstIncoming;
};
