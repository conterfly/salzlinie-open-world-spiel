#include "SLJunctionShape.h"

namespace
{
	/** Arme mit weniger Winkel dazwischen haben keine brauchbare Ecke. */
	constexpr double MinArmAngleDeg = 35.0;

	/** Ab diesem Winkel zwischen zwei Armen läuft die Kante gerade durch. */
	constexpr double StraightEdgeDeg = 170.0;

	/** So weit dürfen zwei Arme von 180 Grad abweichen und liegen sich noch gegenüber. */
	constexpr double OppositeToleranceDeg = 30.0;

	/** Kleinere Knicke bekommen eine S-Kurve statt eines Bogens. */
	constexpr double MinArcDeg = 8.0;

	constexpr int32 CurvePointCount = 12;

	double GetCross(const FVector& A, const FVector& B)
	{
		return A.X * B.Y - A.Y * B.X;
	}

	/** Winkel von A nach B, 0 bis 360, im Uhrzeigersinn. */
	double GetClockwise(double FromDeg, double ToDeg)
	{
		const double Angle = FRotator::ClampAxis(ToDeg - FromDeg);
		return Angle < UE_DOUBLE_KINDA_SMALL_NUMBER ? 360.0 : Angle;
	}

	/**
	 * Zwei Linien parallel zu ihren Armen, um OffsetA und OffsetB nach rechts versetzt.
	 * Liefert den Abstand ihres Schnittpunkts von der Mitte, entlang jeder Linie gemessen.
	 */
	void Intersect(const FVector& DirectionA, double OffsetA, const FVector& DirectionB, double OffsetB, double& OutAlongA, double& OutAlongB)
	{
		const double Sine = GetCross(DirectionA, DirectionB);
		const double Cosine = FVector::DotProduct(DirectionA, DirectionB);
		OutAlongA = (OffsetA * Cosine - OffsetB) / Sine;
		OutAlongB = (OffsetA - OffsetB * Cosine) / Sine;
	}

	/** Bogen, der beide Geraden berührt. Corner ist ihr Schnittpunkt, TangentCm der Abstand der Berührpunkte davon. */
	void AddArc(TArray<FVector>& Points, const FVector& Corner, const FVector& ToStart, const FVector& ToEnd, double TangentCm, double ChordErrorCm)
	{
		const double Between = FMath::Acos(FMath::Clamp(FVector::DotProduct(ToStart, ToEnd), -1.0, 1.0));
		const double Turn = UE_DOUBLE_PI - Between;
		const double RadiusCm = TangentCm / FMath::Tan(Turn / 2.0);
		const FVector Middle = Corner + (ToStart + ToEnd).GetSafeNormal() * (RadiusCm / FMath::Sin(Between / 2.0));
		const FVector Start = Corner + ToStart * TangentCm - Middle;
		// Vom Start aus geht es zur Ecke hin.
		const double Side = GetCross(ToStart, Start) >= 0.0 ? 1.0 : -1.0;
		const double StepAngle = 2.0 * FMath::Acos(FMath::Clamp(1.0 - ChordErrorCm / RadiusCm, -1.0, 1.0));
		const int32 Count = FMath::Max(2, FMath::CeilToInt32(Turn / StepAngle));
		for (int32 Index = 0; Index <= Count; ++Index)
		{
			const double Angle = Side * Turn * Index / Count;
			const double Cosine = FMath::Cos(Angle);
			const double Sine = FMath::Sin(Angle);
			Points.Add(Middle + FVector(Start.X * Cosine - Start.Y * Sine, Start.X * Sine + Start.Y * Cosine, 0.0));
		}
	}

	bool SegmentsCross(const FVector& A, const FVector& B, const FVector& C, const FVector& D)
	{
		const double SideC = GetCross(B - A, C - A);
		const double SideD = GetCross(B - A, D - A);
		const double SideA = GetCross(D - C, A - C);
		const double SideB = GetCross(D - C, B - C);
		// Null zählt immer zur selben Seite. Sonst fiele ein Schnitt genau in einem Knick bei beiden Nachbarstrecken durch.
		return (SideC < 0.0) != (SideD < 0.0) && (SideA < 0.0) != (SideB < 0.0);
	}

	bool LinesCross(const TArray<FVector>& A, const TArray<FVector>& B)
	{
		for (int32 IndexA = 1; IndexA < A.Num(); ++IndexA)
		{
			for (int32 IndexB = 1; IndexB < B.Num(); ++IndexB)
			{
				if (SegmentsCross(A[IndexA - 1], A[IndexA], B[IndexB - 1], B[IndexB]))
				{
					return true;
				}
			}
		}
		return false;
	}

	/** Abstand einer Einfahrt von der Achse ihres Arms, beim Blick nach außen nach rechts positiv. */
	double GetInOffset(const FSLJunctionArm& Arm, int32 Lane)
	{
		return -Arm.Profile.GetLaneOffsetCm(Lane);
	}

	double GetOutOffset(const FSLJunctionArm& Arm, int32 Lane)
	{
		return Arm.Profile.GetLaneOffsetCm(Lane);
	}
}

ESLTurn FSLJunctionShape::GetTurn(double FromYawDeg, double ToYawDeg)
{
	// Gegenüber sind 180 Grad. Weiter im Uhrzeigersinn liegt links, davor rechts, weil man zur Mitte hin fährt.
	const double Clockwise = GetClockwise(FromYawDeg, ToYawDeg);
	if (FMath::Abs(Clockwise - 180.0) <= OppositeToleranceDeg)
	{
		return ESLTurn::Straight;
	}
	return Clockwise < 180.0 ? ESLTurn::Left : ESLTurn::Right;
}

int32 FSLJunctionShape::AssignPhases(TConstArrayView<FSLJunctionArm> SourceArms, TArray<int32>& OutPhases)
{
	OutPhases.Init(INDEX_NONE, SourceArms.Num());
	int32 Count = 0;
	for (int32 Arm = 0; Arm < SourceArms.Num(); ++Arm)
	{
		if (OutPhases[Arm] != INDEX_NONE)
		{
			continue;
		}
		OutPhases[Arm] = Count;
		for (int32 Other = Arm + 1; Other < SourceArms.Num(); ++Other)
		{
			if (OutPhases[Other] == INDEX_NONE && GetTurn(SourceArms[Arm].YawDeg, SourceArms[Other].YawDeg) == ESLTurn::Straight)
			{
				OutPhases[Other] = Count;
				break;
			}
		}
		++Count;
	}
	return Count;
}

bool FSLJunctionShape::Make(const FSLJunctionRecord& Record, const FSLRoadRules& Rules, FString& OutProblem)
{
	Source = Record;
	SourceRules = Rules;
	Center = Record.Position;
	Arms.Reset();
	Lanes.Reset();
	PhaseCount = 0;

	const int32 Count = Source.Arms.Num();
	if (Count < 2)
	{
		OutProblem = FString::Printf(TEXT("%s hat %d Arme, noetig sind mindestens 2"), *Record.Name, Count);
		return false;
	}
	for (int32 Arm = 0; Arm < Count; ++Arm)
	{
		if (Arm > 0 && Source.Arms[Arm].YawDeg <= Source.Arms[Arm - 1].YawDeg)
		{
			OutProblem = FString::Printf(TEXT("%s: Die Arme sind nicht nach Richtung sortiert"), *Record.Name);
			return false;
		}
		const double Angle = GetClockwise(Source.Arms[Arm].YawDeg, Source.Arms[(Arm + 1) % Count].YawDeg);
		if (Angle < MinArmAngleDeg)
		{
			OutProblem = FString::Printf(TEXT("%s: Zwischen zwei Armen liegen %.0f Grad, noetig sind %.0f"), *Record.Name, Angle, MinArmAngleDeg);
			return false;
		}
	}

	TArray<int32> Phases;
	PhaseCount = AssignPhases(Source.Arms, Phases);
	for (int32 Arm = 0; Arm < Count; ++Arm)
	{
		FArm& New = Arms.AddDefaulted_GetRef();
		New.Direction = Source.Arms[Arm].GetDirection();
		New.Right = FVector(-New.Direction.Y, New.Direction.X, 0.0);
		New.Phase = Phases[Arm];
	}
	MakeDistances();
	for (int32 From = 0; From < Count; ++From)
	{
		for (int32 To = 0; To < Count; ++To)
		{
			if (From != To)
			{
				AddLanes(From, To);
			}
		}
		EnsureExits(From);
	}
	MakeYields();
	return true;
}

void FSLJunctionShape::MakeDistances()
{
	const int32 Count = Arms.Num();
	for (int32 Arm = 0; Arm < Count; ++Arm)
	{
		const int32 Next = (Arm + 1) % Count;
		const double Angle = GetClockwise(Source.Arms[Arm].YawDeg, Source.Arms[Next].YawDeg);
		if (Angle >= StraightEdgeDeg)
		{
			continue;
		}
		double AlongArm = 0.0;
		double AlongNext = 0.0;
		Intersect(Arms[Arm].Direction, Source.Arms[Arm].Profile.GetHalfWidthCm(), Arms[Next].Direction, -Source.Arms[Next].Profile.GetHalfWidthCm(), AlongArm, AlongNext);
		const double TangentCm = SourceRules.CornerRadiusCm / FMath::Tan(FMath::DegreesToRadians(Angle) / 2.0);
		Arms[Arm].CornerCm = FMath::Max(Arms[Arm].CornerCm, AlongArm + TangentCm);
		Arms[Next].CornerCm = FMath::Max(Arms[Next].CornerCm, AlongNext + TangentCm);
	}
	for (FArm& Arm : Arms)
	{
		Arm.CornerCm = FMath::Max(Arm.CornerCm, SourceRules.CornerRadiusCm);
		Arm.SocketCm = Arm.CornerCm + SourceRules.ThroatCm;
	}

	// Platz für den kleinsten Bogen jeder Abbiegespur
	for (int32 From = 0; From < Count; ++From)
	{
		for (int32 To = 0; To < Count; ++To)
		{
			const FSLJunctionArm& In = Source.Arms[From];
			const FSLJunctionArm& Out = Source.Arms[To];
			const ESLTurn Turn = GetTurn(In.YawDeg, Out.YawDeg);
			if (From == To || Turn == ESLTurn::Straight || In.GetInLaneCount() == 0 || Out.GetOutLaneCount() == 0)
			{
				continue;
			}
			const int32 InLane = Turn == ESLTurn::Right ? In.GetInLaneCount() - 1 : 0;
			const int32 OutLane = Turn == ESLTurn::Right ? Out.GetOutLaneCount() - 1 : 0;
			double AlongIn = 0.0;
			double AlongOut = 0.0;
			Intersect(Arms[From].Direction, GetInOffset(In, InLane), Arms[To].Direction, GetOutOffset(Out, OutLane), AlongIn, AlongOut);
			const double Between = FMath::Acos(FMath::Clamp(FVector::DotProduct(Arms[From].Direction, Arms[To].Direction), -1.0, 1.0));
			const double TangentCm = SourceRules.MinTurnRadiusCm / FMath::Tan(Between / 2.0);
			Arms[From].SocketCm = FMath::Max(Arms[From].SocketCm, AlongIn + TangentCm);
			Arms[To].SocketCm = FMath::Max(Arms[To].SocketCm, AlongOut + TangentCm);
		}
	}
}

TArray<FVector> FSLJunctionShape::GetCorner(int32 Arm) const
{
	const int32 Next = (Arm + 1) % Arms.Num();
	const double HalfArm = Source.Arms[Arm].Profile.GetHalfWidthCm();
	const double HalfNext = Source.Arms[Next].Profile.GetHalfWidthCm();
	const FVector Start = Center + Arms[Arm].Right * HalfArm + Arms[Arm].Direction * Arms[Arm].CornerCm;
	const FVector End = Center - Arms[Next].Right * HalfNext + Arms[Next].Direction * Arms[Next].CornerCm;
	const double Angle = GetClockwise(Source.Arms[Arm].YawDeg, Source.Arms[Next].YawDeg);
	if (Angle >= StraightEdgeDeg)
	{
		return { Start, End };
	}

	double AlongArm = 0.0;
	double AlongNext = 0.0;
	Intersect(Arms[Arm].Direction, HalfArm, Arms[Next].Direction, -HalfNext, AlongArm, AlongNext);
	const FVector Corner = Center + Arms[Arm].Right * HalfArm + Arms[Arm].Direction * AlongArm;
	const double TangentCm = SourceRules.CornerRadiusCm / FMath::Tan(FMath::DegreesToRadians(Angle) / 2.0);

	TArray<FVector> Points;
	if (Arms[Arm].CornerCm - AlongArm > TangentCm + 1.0)
	{
		Points.Add(Start);
	}
	AddArc(Points, Corner, Arms[Arm].Direction, Arms[Next].Direction, TangentCm, SourceRules.ChordErrorCm);
	if (Arms[Next].CornerCm - AlongNext > TangentCm + 1.0)
	{
		Points.Add(End);
	}
	return Points;
}

void FSLJunctionShape::AddLanes(int32 From, int32 To)
{
	const int32 InCount = Source.Arms[From].GetInLaneCount();
	const int32 OutCount = Source.Arms[To].GetOutLaneCount();
	if (InCount == 0 || OutCount == 0)
	{
		return;
	}
	const ESLTurn Turn = GetTurn(Source.Arms[From].YawDeg, Source.Arms[To].YawDeg);
	if (Turn == ESLTurn::Straight)
	{
		// Ungleich viele Spuren: Die äußeren laufen zusammen oder teilen sich.
		for (int32 Lane = 0; Lane < FMath::Max(InCount, OutCount); ++Lane)
		{
			AddLane(From, To, FMath::Min(Lane, InCount - 1), FMath::Min(Lane, OutCount - 1), Turn);
		}
	}
	else
	{
		// Rechts von außen nach außen, links von innen nach innen
		const bool bRight = Turn == ESLTurn::Right;
		AddLane(From, To, bRight ? InCount - 1 : 0, bRight ? OutCount - 1 : 0, Turn);
	}
}

void FSLJunctionShape::EnsureExits(int32 From)
{
	const int32 InCount = Source.Arms[From].GetInLaneCount();
	for (int32 Lane = 0; Lane < InCount; ++Lane)
	{
		const bool bHasExit = Lanes.ContainsByPredicate([From, Lane](const FSLJunctionLane& Item) { return Item.FromArm == From && Item.FromLane == Lane; });
		if (bHasExit)
		{
			continue;
		}
		// Ohne Geradeaus folgt die Spur ihrer Nachbarin in dieselbe Straße.
		const FSLJunctionLane* Best = nullptr;
		for (const FSLJunctionLane& Item : Lanes)
		{
			if (Item.FromArm == From && (Best == nullptr || FMath::Abs(Item.FromLane - Lane) < FMath::Abs(Best->FromLane - Lane)))
			{
				Best = &Item;
			}
		}
		if (Best != nullptr)
		{
			const int32 To = Best->ToArm;
			const int32 ToLane = FMath::Min(Lane, Source.Arms[To].GetOutLaneCount() - 1);
			const ESLTurn Turn = Best->Turn;
			AddLane(From, To, Lane, ToLane, Turn);
		}
	}
}

void FSLJunctionShape::AddLane(int32 From, int32 To, int32 FromLane, int32 ToLane, ESLTurn Turn)
{
	const FArm& In = Arms[From];
	const FArm& Out = Arms[To];
	const double InOffset = GetInOffset(Source.Arms[From], FromLane);
	const double OutOffset = GetOutOffset(Source.Arms[To], ToLane);
	const FVector Start = GetSocket(From) + In.Right * InOffset;
	const FVector End = GetSocket(To) + Out.Right * OutOffset;

	FSLJunctionLane Lane;
	Lane.FromArm = From;
	Lane.ToArm = To;
	Lane.FromLane = FromLane;
	Lane.ToLane = ToLane;
	Lane.Turn = Turn;

	const double Between = FMath::Acos(FMath::Clamp(FVector::DotProduct(In.Direction, Out.Direction), -1.0, 1.0));
	double AlongIn = 0.0;
	double AlongOut = 0.0;
	double TangentCm = 0.0;
	if (UE_DOUBLE_PI - Between > FMath::DegreesToRadians(MinArcDeg))
	{
		Intersect(In.Direction, InOffset, Out.Direction, OutOffset, AlongIn, AlongOut);
		TangentCm = FMath::Min(In.SocketCm - AlongIn, Out.SocketCm - AlongOut);
	}
	if (TangentCm > 1.0)
	{
		if (In.SocketCm - AlongIn > TangentCm + 1.0)
		{
			Lane.Points.Add(Start);
		}
		const FVector Corner = Center + In.Right * InOffset + In.Direction * AlongIn;
		AddArc(Lane.Points, Corner, In.Direction, Out.Direction, TangentCm, SourceRules.ChordErrorCm);
		if (Out.SocketCm - AlongOut > TangentCm + 1.0)
		{
			Lane.Points.Add(End);
		}
		// Der Bogen endet auf Rechengenauigkeit am Anschluss, hier soll es genau derselbe Punkt sein.
		Lane.Points[0] = Start;
		Lane.Points.Last() = End;
		Lane.RadiusCm = TangentCm * FMath::Tan(Between / 2.0);
	}
	else
	{
		const double LengthCm = FVector::Dist(Start, End);
		for (int32 Index = 0; Index <= CurvePointCount; ++Index)
		{
			Lane.Points.Add(FMath::CubicInterp(Start, -In.Direction * LengthCm, End, Out.Direction * LengthCm, static_cast<double>(Index) / CurvePointCount));
		}
		Lane.RadiusCm = LengthCm;
	}
	Lanes.Add(MoveTemp(Lane));
}

void FSLJunctionShape::MakeYields()
{
	for (int32 IndexA = 0; IndexA < Lanes.Num(); ++IndexA)
	{
		FSLJunctionLane& A = Lanes[IndexA];
		for (int32 IndexB = 0; IndexB < Lanes.Num(); ++IndexB)
		{
			const FSLJunctionLane& B = Lanes[IndexB];
			if (A.FromArm == B.FromArm || (Source.bHasLights && Arms[A.FromArm].Phase != Arms[B.FromArm].Phase))
			{
				continue;
			}
			const bool bSameExit = A.ToArm == B.ToArm && A.ToLane == B.ToLane;
			if ((bSameExit || LinesCross(A.Points, B.Points)) && HasPriority(B, A))
			{
				A.Yields.Add(IndexB);
			}
		}
	}
}

bool FSLJunctionShape::HasPriority(const FSLJunctionLane& B, const FSLJunctionLane& A) const
{
	const FSLJunctionArm& ArmA = Source.Arms[A.FromArm];
	const FSLJunctionArm& ArmB = Source.Arms[B.FromArm];
	if (!Source.bHasLights && ArmA.Profile.Kind != ArmB.Profile.Kind)
	{
		return ArmB.Profile.Kind < ArmA.Profile.Kind;
	}
	const ESLTurn Side = GetTurn(ArmA.YawDeg, ArmB.YawDeg);
	if (Side == ESLTurn::Straight)
	{
		// Gegenverkehr: Wer nach links abbiegt, wartet. Zwei Linksabbieger kreuzen sich nur an schiefen Kreuzungen, dort fährt immer derselbe Arm zuerst.
		const bool bLeftA = A.Turn == ESLTurn::Left;
		const bool bLeftB = B.Turn == ESLTurn::Left;
		return bLeftA != bLeftB ? bLeftA : B.FromArm < A.FromArm;
	}
	// Rechts vor links
	return Side == ESLTurn::Right;
}

ESLSignal FSLJunctionShape::GetSignal(int32 Phase, int32 InPhaseCount, double TimeSec, const FSLRoadRules& Rules)
{
	const double PhaseSec = Rules.GreenSec + Rules.YellowSec + Rules.AllRedSec;
	const double CycleSec = GetCycleSec(InPhaseCount, Rules);
	if (CycleSec <= 0.0)
	{
		return ESLSignal::None;
	}
	double InCycleSec = FMath::Fmod(TimeSec, CycleSec);
	InCycleSec += InCycleSec < 0.0 ? CycleSec : 0.0;
	const double InPhaseSec = InCycleSec - Phase * PhaseSec;
	if (InPhaseSec < 0.0 || InPhaseSec >= Rules.GreenSec + Rules.YellowSec)
	{
		return ESLSignal::Red;
	}
	return InPhaseSec < Rules.GreenSec ? ESLSignal::Green : ESLSignal::Yellow;
}

FVector FSLJunctionShape::GetLightPlace(int32 Arm) const
{
	/** Abstand vom Bordstein, damit kein Spiegel den Mast streift. */
	constexpr double KerbGapCm = 45.0;

	// Beim Blick nach außen kommen die Autos links entgegen.
	const FArm& Place = Arms[Arm];
	return Center + Place.Direction * Place.CornerCm - Place.Right * (Source.Arms[Arm].Profile.GetHalfWidthCm() + KerbGapCm);
}

ESLSignal FSLJunctionShape::GetSignal(int32 Arm, double TimeSec) const
{
	return Source.bHasLights ? GetSignal(Arms[Arm].Phase, PhaseCount, TimeSec + Source.OffsetSec, SourceRules) : ESLSignal::None;
}

double FSLJunctionShape::GetTimeToChangeSec(double TimeSec, const FSLRoadRules& Rules)
{
	const double PhaseSec = Rules.GreenSec + Rules.YellowSec + Rules.AllRedSec;
	double InPhaseSec = FMath::Fmod(TimeSec, PhaseSec);
	InPhaseSec += InPhaseSec < 0.0 ? PhaseSec : 0.0;
	if (InPhaseSec < Rules.GreenSec)
	{
		return Rules.GreenSec - InPhaseSec;
	}
	return (InPhaseSec < Rules.GreenSec + Rules.YellowSec ? Rules.GreenSec + Rules.YellowSec : PhaseSec) - InPhaseSec;
}
