#include "SLRoadPath.h"

namespace
{
	/** Feine Stützstellen je Kurvenstück, aus denen die gleichmäßigen Reihen entstehen. */
	constexpr int32 FineCount = 128;

	/** Mehr Reihen je Einheit bringen nichts mehr, so enge Kurven meldet FindProblems. */
	constexpr int32 MaxRowsPerUnit = 12;

	constexpr double StraightRadiusCm = 1.0e9;

	/** Unter dem Mindestradius um diesen Anteil ist noch Rechengenauigkeit. */
	constexpr double RadiusTolerance01 = 0.005;
	constexpr double GradeTolerance01 = 0.0005;

	FVector GetPosition(const FSLRoadKnot& A, const FSLRoadKnot& B, double T)
	{
		return FMath::CubicInterp(A.Position, A.LeaveTangent, B.Position, B.ArriveTangent, T);
	}

	FVector GetTangent(const FSLRoadKnot& A, const FSLRoadKnot& B, double T)
	{
		return FMath::CubicInterpDerivative(A.Position, A.LeaveTangent, B.Position, B.ArriveTangent, T);
	}

	/** Krümmungsradius in der Ebene. */
	double GetRadius(const FSLRoadKnot& A, const FSLRoadKnot& B, double T)
	{
		const FVector Tangent = GetTangent(A, B, T);
		const FVector Bend = FMath::CubicInterpSecondDerivative(A.Position, A.LeaveTangent, B.Position, B.ArriveTangent, T);
		const double Cross = FMath::Abs(Tangent.X * Bend.Y - Tangent.Y * Bend.X);
		const double Speed = Tangent.Size2D();
		return Cross > UE_DOUBLE_SMALL_NUMBER ? FMath::Min(Speed * Speed * Speed / Cross, StraightRadiusCm) : StraightRadiusCm;
	}
}

FSLRoadPath FSLRoadPath::Make(TConstArrayView<FSLRoadKnot> Knots, const FSLRoadRules& Rules)
{
	FSLRoadPath Path;
	Path.MinRadiusCm = StraightRadiusCm;
	Path.UnitCm = Rules.RowCm;
	if (Knots.Num() < 2)
	{
		return Path;
	}

	// Länge bis zu jeder feinen Stützstelle
	TArray<double> Lengths = { 0.0 };
	FVector Last = Knots[0].Position;
	for (int32 Segment = 0; Segment < Knots.Num() - 1; ++Segment)
	{
		const FSLRoadKnot& A = Knots[Segment];
		const FSLRoadKnot& B = Knots[Segment + 1];
		for (int32 Step = 1; Step <= FineCount; ++Step)
		{
			const double T = static_cast<double>(Step) / FineCount;
			const FVector Next = GetPosition(A, B, T);
			Lengths.Add(Lengths.Last() + FVector::Dist(Last, Next));
			Last = Next;
			Path.MinRadiusCm = FMath::Min(Path.MinRadiusCm, GetRadius(A, B, T - 0.5 / FineCount));
			const FVector Tangent = GetTangent(A, B, T);
			Path.MaxGrade01 = FMath::Max(Path.MaxGrade01, FMath::Abs(Tangent.Z) / FMath::Max(Tangent.Size2D(), 1.0));
		}
	}
	const double LengthCm = Lengths.Last();
	if (LengthCm < 1.0)
	{
		return Path;
	}

	// Eine Sehne der Länge S weicht vom Bogen um S² / 8R ab.
	const double CurveStepCm = FMath::Sqrt(8.0 * Path.MinRadiusCm * Rules.ChordErrorCm);
	Path.RowsPerUnit = FMath::Clamp(FMath::CeilToInt32(Rules.RowCm / CurveStepCm), 1, MaxRowsPerUnit);
	const int32 Count = FMath::Max(1, FMath::RoundToInt32(LengthCm / Rules.RowCm)) * Path.RowsPerUnit;

	Path.Rows.Reserve(Count + 1);
	int32 Fine = 0;
	for (int32 Index = 0; Index <= Count; ++Index)
	{
		const double DistanceCm = LengthCm * Index / Count;
		while (Fine < Lengths.Num() - 2 && Lengths[Fine + 1] < DistanceCm)
		{
			++Fine;
		}
		const double Share01 = (DistanceCm - Lengths[Fine]) / FMath::Max(Lengths[Fine + 1] - Lengths[Fine], UE_DOUBLE_SMALL_NUMBER);
		const double T = FMath::Clamp((Fine % FineCount + Share01) / FineCount, 0.0, 1.0);
		const FSLRoadKnot& A = Knots[Fine / FineCount];
		const FSLRoadKnot& B = Knots[Fine / FineCount + 1];
		FRow& Row = Path.Rows.AddDefaulted_GetRef();
		Row.Position = GetPosition(A, B, T);
		Row.Direction = GetTangent(A, B, T).GetSafeNormal();
		Row.DistanceCm = DistanceCm;
	}
	return Path;
}

TArray<FSLRoadKnot> FSLRoadPath::MakeKnots(TConstArrayView<FVector> Places)
{
	TArray<FSLRoadKnot> Knots;
	for (int32 Index = 0; Index < Places.Num(); ++Index)
	{
		const FVector& Before = Places[FMath::Max(Index - 1, 0)];
		const FVector& After = Places[FMath::Min(Index + 1, Places.Num() - 1)];
		const bool bIsEnd = Index == 0 || Index == Places.Num() - 1;
		FSLRoadKnot& Knot = Knots.AddDefaulted_GetRef();
		Knot.Position = Places[Index];
		Knot.ArriveTangent = (After - Before) * (bIsEnd ? 1.0 : 0.5);
		Knot.LeaveTangent = Knot.ArriveTangent;
	}
	return Knots;
}

TArray<FVector> FSLRoadPath::GetLine(double OffsetCm, bool bReverse) const
{
	TArray<FVector> Line;
	Line.Reserve(Rows.Num());
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FRow& Row = Rows[bReverse ? Rows.Num() - 1 - Index : Index];
		Line.Add(Row.Position + Row.GetRight() * OffsetCm);
	}
	return Line;
}

TArray<FString> FSLRoadPath::FindProblems(const FSLRoadProfile& Profile) const
{
	TArray<FString> Problems;
	if (Rows.IsEmpty())
	{
		Problems.Add(TEXT("Die Strasse hat keine Laenge"));
		return Problems;
	}
	if (MinRadiusCm < Profile.MinRadiusCm * (1.0 - RadiusTolerance01))
	{
		Problems.Add(FString::Printf(TEXT("Kurve mit Radius %.0f m, noetig sind %.0f m"), MinRadiusCm / 100.0, Profile.MinRadiusCm / 100.0));
	}
	if (MaxGrade01 > Profile.MaxGrade01 + GradeTolerance01)
	{
		Problems.Add(FString::Printf(TEXT("Steigung %.1f %%, erlaubt sind %.1f %%"), MaxGrade01 * 100.0, Profile.MaxGrade01 * 100.0));
	}
	return Problems;
}
