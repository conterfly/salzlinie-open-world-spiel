// Mittellinie einer Straße, in Reihen zerlegt. Fahrbahn und Spuren benutzen dieselben Reihen, deshalb passen sie zusammen.

#pragma once

#include "CoreMinimal.h"
#include "SLRoadTypes.h"

struct SLWORLD_API FSLRoadPath
{
	struct FRow
	{
		FVector Position;

		/** Normiert, mit Steigung. */
		FVector Direction;
		double DistanceCm = 0.0;

		/** Waagerecht nach rechts, normiert. */
		FVector GetRight() const { return FVector(-Direction.Y, Direction.X, 0.0).GetSafeNormal(); }
	};

	/** Gleiche Abstände, höchstens Rules.RowCm. In engen Kurven sind es ganze Bruchteile davon. Leer bei weniger als zwei Punkten. */
	static FSLRoadPath Make(TConstArrayView<FSLRoadKnot> Knots, const FSLRoadRules& Rules);

	/** Punkte mit weichen Tangenten durch eine Folge von Orten. */
	static TArray<FSLRoadKnot> MakeKnots(TConstArrayView<FVector> Places);

	double GetLengthCm() const { return Rows.IsEmpty() ? 0.0 : Rows.Last().DistanceCm; }

	/** Reihen einer Linie im Abstand OffsetCm nach rechts, bei bReverse von hinten nach vorn. */
	TArray<FVector> GetLine(double OffsetCm, bool bReverse) const;

	/** Zu enge Kurven und zu steile Stellen. Leer, wenn alles passt. */
	TArray<FString> FindProblems(const FSLRoadProfile& Profile) const;

	TArray<FRow> Rows;

	/** Abstand der Reihen auf gerader Strecke, darin liegen RowsPerUnit Reihen. */
	double UnitCm = 300.0;
	int32 RowsPerUnit = 1;

	double MinRadiusCm = 0.0;

	/** 0,08 sind 8 %. */
	double MaxGrade01 = 0.0;
};
