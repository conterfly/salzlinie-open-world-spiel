// Das gespeicherte Straßennetz: Knoten, Kanten, Spuren und Vorfahrt als flache Listen.
//
// Eine Kante ist eine Fahrtrichtung einer Straße. Kreuzungen haben eigene Spuren, sie gehören zu keiner Kante.
// Listen mit First und Count zeigen in eine gemeinsame Liste, das spart bei 900 km Straße viel Speicher.

#pragma once

#include "CoreMinimal.h"
#include "SLRoadTypes.h"

#include "SLRoadGraphData.generated.h"

USTRUCT()
struct FSLRoadLane
{
	GENERATED_BODY()

	/** In FSLRoadGraphData::Points. */
	UPROPERTY()
	int32 FirstPoint = 0;

	UPROPERTY()
	int32 PointCount = 0;

	/** INDEX_NONE bei Spuren über eine Kreuzung. */
	UPROPERTY()
	int32 Edge = INDEX_NONE;

	/** Kreuzung, zu der die Spur gehört oder zu der sie führt. */
	UPROPERTY()
	int32 Node = INDEX_NONE;

	/** In FSLRoadGraphData::NextLanes. */
	UPROPERTY()
	int32 FirstNext = 0;

	UPROPERTY()
	int32 NextCount = 0;

	/** In FSLRoadGraphData::YieldLanes: Spuren, denen diese Vorfahrt gibt. */
	UPROPERTY()
	int32 FirstYield = 0;

	UPROPERTY()
	int32 YieldCount = 0;

	UPROPERTY()
	float LengthCm = 0.0f;

	UPROPERTY()
	float SpeedKmh = 0.0f;

	UPROPERTY()
	float WidthCm = 0.0f;

	/** Vom Rand der äußersten Spur bis zum Ende von Parkstreifen, Standstreifen und Gehweg. Dahinter darf etwas wachsen. */
	UPROPERTY()
	float SideWidthCm = 0.0f;

	/** Ampelphase, INDEX_NONE ohne Ampel. */
	UPROPERTY()
	int32 Phase = INDEX_NONE;

	UPROPERTY()
	ESLLaneUse Uses = ESLLaneUse::None;
};

USTRUCT()
struct FSLRoadEdge
{
	GENERATED_BODY()

	UPROPERTY()
	int32 FromNode = INDEX_NONE;

	UPROPERTY()
	int32 ToNode = INDEX_NONE;

	/** Spuren von innen nach außen, lückenlos in FSLRoadGraphData::Lanes. */
	UPROPERTY()
	int32 FirstLane = 0;

	UPROPERTY()
	int32 LaneCount = 0;

	/** In FSLRoadGraphData::Turns. */
	UPROPERTY()
	int32 FirstTurn = 0;

	UPROPERTY()
	int32 TurnCount = 0;

	UPROPERTY()
	float LengthCm = 0.0f;

	UPROPERTY()
	float SpeedKmh = 0.0f;

	/** Gegenrichtung, INDEX_NONE bei Einbahnstraßen. */
	UPROPERTY()
	int32 Reverse = INDEX_NONE;

	UPROPERTY()
	ESLRoadKind Kind = ESLRoadKind::Side;
};

/** Übergang von einer Spur auf eine der nächsten Kante. */
USTRUCT()
struct FSLRoadTurn
{
	GENERATED_BODY()

	UPROPERTY()
	int32 ToEdge = INDEX_NONE;

	UPROPERTY()
	int32 FromLane = INDEX_NONE;

	UPROPERTY()
	int32 ToLane = INDEX_NONE;

	/** Spur über die Kreuzung, INDEX_NONE, wenn die Straßen direkt aneinanderstoßen. */
	UPROPERTY()
	int32 Connector = INDEX_NONE;

	/** Fahrzeit samt mittlerer Wartezeit. */
	UPROPERTY()
	float TimeSec = 0.0f;
};

/** Kreuzung, Stoß zweier Straßen oder offenes Ende. */
USTRUCT()
struct FSLRoadNode
{
	GENERATED_BODY()

	/** Ungültig, wenn es keine Kreuzung ist. */
	UPROPERTY()
	FGuid JunctionId;

	UPROPERTY()
	FVector Position = FVector::ZeroVector;

	/** Ampelphase je Arm, leer ohne Ampel. Reihenfolge wie in FSLJunctionRecord. */
	UPROPERTY()
	TArray<uint8> ArmPhases;

	UPROPERTY()
	int32 PhaseCount = 0;

	UPROPERTY()
	double OffsetSec = 0.0;
};

USTRUCT()
struct FSLRoadGraphData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FSLRoadNode> Nodes;

	UPROPERTY()
	TArray<FSLRoadEdge> Edges;

	UPROPERTY()
	TArray<FSLRoadLane> Lanes;

	UPROPERTY()
	TArray<FSLRoadTurn> Turns;

	/** Spurmitten in Fahrtrichtung, Welt. Auf 10 km Entfernung genau auf 1 mm. */
	UPROPERTY()
	TArray<FVector3f> Points;

	UPROPERTY()
	TArray<int32> NextLanes;

	UPROPERTY()
	TArray<int32> YieldLanes;

	/** Zeiten der Ampeln beim Aufbau des Netzes. */
	UPROPERTY()
	FSLRoadRules Rules;

	/** Ein km/h in cm/s. */
	static constexpr double KmhToCmPerSec = 100.0 / 3.6;

	TConstArrayView<FVector3f> GetPoints(const FSLRoadLane& Lane) const { return MakeArrayView(Points).Slice(Lane.FirstPoint, Lane.PointCount); }

	int64 GetAllocatedSize() const;
};
