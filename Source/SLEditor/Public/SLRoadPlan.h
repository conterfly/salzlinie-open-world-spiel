// Bauplan der Straßen von L_Veyara aus SourceData/011_Strassennetz, erzeugt von SourceArt/011_Strassennetz/make_veyara.py.
// EditAnywhere ist nötig, weil der CSV-Import nur solche Felder füllt.

#pragma once

#include "CoreMinimal.h"
#include "SLRoadTypes.h"
#include "UObject/Object.h"

#include "SLRoadPlan.generated.h"

USTRUCT()
struct FSLPlannedJunction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	FName Name;

	/** Mitte der Kreuzung auf Höhe der Fahrbahn. */
	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double XM = 0.0;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double YM = 0.0;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double ZM = 0.0;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	bool bHasLights = false;

	UPROPERTY(EditAnywhere, Category = "SL|Road", meta = (ClampMin = "0", ClampMax = "600"))
	double LightOffsetSec = 0.0;

	FVector GetPlace() const { return FVector(XM, YM, ZM) * 100.0; }
};

/** Eine Zeile je Arm. */
USTRUCT()
struct FSLPlannedArm
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	FName Junction;

	/** 0 ist Osten, 90 ist Süden. */
	UPROPERTY(EditAnywhere, Category = "SL|Road", meta = (ClampMin = "0", ClampMax = "360"))
	double YawDeg = 0.0;

	/** Endung von DA_RoadType_* */
	UPROPERTY(EditAnywhere, Category = "SL|Road")
	FName RoadType;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	bool bInbound = false;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	bool bSidewalk = false;
};

USTRUCT()
struct FSLPlannedRoad
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	FName Name;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	FName RoadType;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	ESLRoadEdge LeftEdge = ESLRoadEdge::Open;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	ESLRoadEdge RightEdge = ESLRoadEdge::Open;
};

/** Eine Zeile je Punkt, die Reihenfolge der Zeilen ist die der Straße. */
USTRUCT()
struct FSLPlannedPoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	FName Road;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double XM = 0.0;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double YM = 0.0;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double ZM = 0.0;

	/** Tangente wie bei USplineComponent. */
	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double TangentXM = 0.0;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double TangentYM = 0.0;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double TangentZM = 0.0;
};

/** Baublock von Modul 013 zwischen vier Straßen. */
USTRUCT()
struct FSLPlannedBlock
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	FName Name;

	/** Mitte des Blocks. */
	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double XM = 0.0;

	UPROPERTY(EditAnywhere, Category = "SL|Road")
	double YM = 0.0;
};

UCLASS(Transient)
class SLEDITOR_API USLRoadPlan : public UObject
{
	GENERATED_BODY()

public:
	/** nullptr mit Log-Fehler, wenn eine Datei fehlt oder eine Zeile auf etwas verweist, das es nicht gibt. */
	static USLRoadPlan* Load();

	/** Punkte einer Straße in cm. */
	TArray<FSLRoadKnot> GetKnots(FName Road) const;

	UPROPERTY()
	TArray<FSLPlannedJunction> Junctions;

	UPROPERTY()
	TArray<FSLPlannedArm> Arms;

	UPROPERTY()
	TArray<FSLPlannedRoad> Roads;

	UPROPERTY()
	TArray<FSLPlannedPoint> Points;

	UPROPERTY()
	TArray<FSLPlannedBlock> Blocks;
};
