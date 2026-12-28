// Eine Straße entlang eines Splines. Fahrbahn, Markierung, Ränder, Spuren und Netz entstehen aus denselben Punkten.
//
// BP_RoadSpline in die Karte ziehen, Punkte mit Alt+Ziehen verlängern. Ein Ende rastet an Kreuzungen und offenen Straßenenden ein.
// Farbe der Linie: grün = beide Enden verbunden, gelb = ein Ende offen, rot = Kurve zu eng oder zu steil (Grund im Log).

#pragma once

#include "CoreMinimal.h"
#include "SLRoadPiece.h"

#include "SLRoadSpline.generated.h"

class USLRoadType;
class USplineComponent;
struct FSLRoadPath;
struct FSLRoadSocket;

UCLASS()
class SLWORLD_API ASLRoadSpline : public ASLRoadPiece
{
	GENERATED_BODY()

public:
	ASLRoadSpline();

	const USplineComponent& GetSpline() const { return *Spline; }

	/** Mitte der Fahrbahn auf Höhe der Oberfläche, Weltkoordinaten. */
	FSLRoadRecord MakeRecord(const USLRoadSettings& Settings) const;

#if WITH_EDITOR
	/** Für Werkzeuge: ersetzt Typ, Ränder und alle Punkte. Danach Rebuild aufrufen. */
	void SetUp(USLRoadType& Type, TConstArrayView<FSLRoadKnot> Knots, ESLRoadEdge Left, ESLRoadEdge Right);

	/** Legt ein Ende genau auf einen Anschluss, in dessen Richtung. */
	void AttachEnd(bool bIsEnd, const FSLRoadSocket& Socket);

protected:
	virtual uint32 Build(ASLRoadNetwork& Network, const USLRoadSettings& Settings) override;
	virtual uint32 MakeKey(const USLRoadSettings& Settings) const override;
#endif

private:
#if WITH_EDITOR
	/** Sucht für beide Enden einen passenden Anschluss. Liefert die Zahl der verbundenen Enden. */
	int32 SnapEnds(const ASLRoadNetwork& Network, const USLRoadSettings& Settings);

	void ShowState(const FSLRoadPath& Path, const FSLRoadProfile& Profile, int32 ConnectedCount);
#endif

	UPROPERTY(VisibleAnywhere, Category = "SL|Road")
	TObjectPtr<USplineComponent> Spline;

	/** Leer gilt DefaultType aus DA_RoadSettings. */
	UPROPERTY(EditAnywhere, Category = "SL|Road")
	TObjectPtr<USLRoadType> RoadType;

	/** Sonst gilt der Rand des Straßentyps. */
	UPROPERTY(EditAnywhere, Category = "SL|Road")
	bool bOwnEdges = false;

	/** In Richtung des Splines gesehen. */
	UPROPERTY(EditAnywhere, Category = "SL|Road", meta = (EditCondition = "bOwnEdges"))
	ESLRoadEdge LeftEdge = ESLRoadEdge::Open;

	UPROPERTY(EditAnywhere, Category = "SL|Road", meta = (EditCondition = "bOwnEdges"))
	ESLRoadEdge RightEdge = ESLRoadEdge::Open;
};
