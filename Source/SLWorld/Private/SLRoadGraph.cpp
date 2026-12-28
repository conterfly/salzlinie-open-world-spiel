#include "SLRoadGraph.h"

#include "Algo/Reverse.h"
#include "SLJunctionShape.h"

namespace
{
	/** Auflösung der Sortierung nach Lage. */
	constexpr double SortCellCm = 500.0;
	constexpr int32 SortOffset = 1 << 15;

	/** Spurwechsel beginnen auf der Mitte einer Kante und dauern so lang wie dieser Weg, kurze Kanten entsprechend kürzer. */
	constexpr double LaneChangeCm = 4000.0;

	/** Setzt zwischen die unteren 16 Bits je eine Null. Zwei solche Zahlen verschränkt ergeben die Ordnung nach Lage. */
	uint32 SpreadBits(uint32 Value)
	{
		Value &= 0x0000ffff;
		Value = (Value | (Value << 8)) & 0x00ff00ff;
		Value = (Value | (Value << 4)) & 0x0f0f0f0f;
		Value = (Value | (Value << 2)) & 0x33333333;
		return (Value | (Value << 1)) & 0x55555555;
	}

	FVector3f GetClosestPoint(const FVector3f& Point, const FVector3f& A, const FVector3f& B, double& OutShare01)
	{
		const FVector3f Way = B - A;
		const double SizeSquared = Way.SizeSquared();
		OutShare01 = SizeSquared > 0.0 ? FMath::Clamp(FVector3f::DotProduct(Point - A, Way) / SizeSquared, 0.0, 1.0) : 0.0;
		return A + Way * static_cast<float>(OutShare01);
	}

	/** Der gefundene Weg dauert höchstens 5 % länger als der schnellste. Dafür sieht die Suche nur einen Bruchteil der Straßen an. */
	constexpr double DetourShare = 1.05;

	/** Fahrzeit zu Kanten, die nicht verbunden sind. */
	constexpr float Unreachable = TNumericLimits<float>::Max();

	/** Offene Kante der Wegsuche. */
	struct FOpenEdge
	{
		int32 Edge = INDEX_NONE;
		double TotalSec = 0.0;

		bool operator<(const FOpenEdge& Other) const { return TotalSec < Other.TotalSec; }
	};

	/** Bisher schnellster Weg zu einer Kante. */
	struct FKnownEdge
	{
		double TimeSec = TNumericLimits<double>::Max();
		int32 Previous = INDEX_NONE;
		bool bDone = false;
	};
}

FSLRoadGraph::FSLRoadGraph(FSLRoadGraphData&& InData)
	: Data(MoveTemp(InData))
{
	for (int32 Node = 0; Node < Data.Nodes.Num(); ++Node)
	{
		if (Data.Nodes[Node].JunctionId.IsValid())
		{
			NodesById.Add(Data.Nodes[Node].JunctionId, Node);
		}
	}
	BuildTree();
	BuildSearchEdges();
}

double FSLRoadGraph::FBounds::GetDistSquared(const FVector3f& Point) const
{
	const FVector3f Outside = FVector3f::Max(FVector3f::Max(Min - Point, Point - Max), FVector3f::ZeroVector);
	return Outside.SizeSquared();
}

void FSLRoadGraph::BuildTree()
{
	struct FSorted
	{
		FRun Run;
		FBounds Bounds;
		uint32 Order = 0;
	};
	TArray<FSorted> Sorted;
	for (int32 Lane = 0; Lane < Data.Lanes.Num(); ++Lane)
	{
		const int32 LastPoint = Data.Lanes[Lane].FirstPoint + Data.Lanes[Lane].PointCount - 1;
		for (int32 First = Data.Lanes[Lane].FirstPoint; First < LastPoint; First += RunLength)
		{
			FSorted& Item = Sorted.AddDefaulted_GetRef();
			Item.Run = { Lane, First, FMath::Min(First + RunLength, LastPoint) };
			Item.Bounds = { Data.Points[First], Data.Points[First] };
			for (int32 Point = First + 1; Point <= Item.Run.LastPoint; ++Point)
			{
				Item.Bounds.Min = FVector3f::Min(Item.Bounds.Min, Data.Points[Point]);
				Item.Bounds.Max = FVector3f::Max(Item.Bounds.Max, Data.Points[Point]);
			}
			// Nachbarn im Raum liegen damit auch in der Liste nah beieinander.
			const FVector3f Middle = (Item.Bounds.Min + Item.Bounds.Max) * 0.5f;
			const uint32 X = static_cast<uint32>(FMath::Clamp(FMath::FloorToInt32(Middle.X / SortCellCm) + SortOffset, 0, 2 * SortOffset - 1));
			const uint32 Y = static_cast<uint32>(FMath::Clamp(FMath::FloorToInt32(Middle.Y / SortCellCm) + SortOffset, 0, 2 * SortOffset - 1));
			Item.Order = SpreadBits(X) | (SpreadBits(Y) << 1);
		}
	}
	if (Sorted.IsEmpty())
	{
		return;
	}
	Sorted.StableSort([](const FSorted& A, const FSorted& B) { return A.Order < B.Order; });

	Runs.Reserve(Sorted.Num());
	TArray<FBounds>& Lowest = Levels.AddDefaulted_GetRef();
	Lowest.Reserve(Sorted.Num());
	for (const FSorted& Item : Sorted)
	{
		Runs.Add(Item.Run);
		Lowest.Add(Item.Bounds);
	}
	while (Levels.Last().Num() > 1)
	{
		const TArray<FBounds>& Below = Levels.Last();
		TArray<FBounds> Level;
		for (int32 First = 0; First < Below.Num(); First += Fanout)
		{
			FBounds Sum = Below[First];
			for (int32 Index = First + 1; Index < FMath::Min(First + Fanout, Below.Num()); ++Index)
			{
				Sum.Min = FVector3f::Min(Sum.Min, Below[Index].Min);
				Sum.Max = FVector3f::Max(Sum.Max, Below[Index].Max);
			}
			Level.Add(Sum);
		}
		Levels.Add(MoveTemp(Level));
	}
}

FSLLanePlace FSLRoadGraph::FindNearestLane(const FVector& Location) const
{
	FSLLanePlace Place;
	if (Levels.IsEmpty() || Location.ContainsNaN())
	{
		return Place;
	}
	struct FStep
	{
		int32 Level;
		int32 Index;
		double DistSquared;
	};
	const FVector3f Point(Location);
	double BestSquared = TNumericLimits<double>::Max();
	double BestShare01 = 0.0;
	int32 BestPoint = INDEX_NONE;

	TArray<FStep, TInlineAllocator<64>> Open;
	Open.Add({ Levels.Num() - 1, 0, 0.0 });
	while (!Open.IsEmpty())
	{
		const FStep Step = Open.Pop(EAllowShrinking::No);
		if (Step.DistSquared >= BestSquared)
		{
			continue;
		}
		if (Step.Level == 0)
		{
			const FRun& Run = Runs[Step.Index];
			for (int32 Index = Run.FirstPoint; Index < Run.LastPoint; ++Index)
			{
				double Share01 = 0.0;
				const FVector3f Close = GetClosestPoint(Point, Data.Points[Index], Data.Points[Index + 1], Share01);
				const double DistSquared = FVector3f::DistSquared(Close, Point);
				if (DistSquared < BestSquared)
				{
					BestSquared = DistSquared;
					BestShare01 = Share01;
					BestPoint = Index;
					Place.Lane = Run.Lane;
				}
			}
			continue;
		}
		// Der nächste Quader kommt zuletzt auf den Stapel und damit zuerst dran.
		const TArray<FBounds>& Children = Levels[Step.Level - 1];
		const int32 FirstChild = Step.Index * Fanout;
		const int32 FirstOpen = Open.Num();
		for (int32 Index = FirstChild; Index < FMath::Min(FirstChild + Fanout, Children.Num()); ++Index)
		{
			const double DistSquared = Children[Index].GetDistSquared(Point);
			if (DistSquared >= BestSquared)
			{
				continue;
			}
			int32 Slot = Open.Num();
			while (Slot > FirstOpen && Open[Slot - 1].DistSquared < DistSquared)
			{
				--Slot;
			}
			Open.Insert(FStep{ Step.Level - 1, Index, DistSquared }, Slot);
		}
	}
	if (BestPoint == INDEX_NONE)
	{
		return Place;
	}

	const FVector Start(Data.Points[BestPoint]);
	const FVector Way = FVector(Data.Points[BestPoint + 1]) - Start;
	Place.Position = Start + Way * BestShare01;
	Place.Direction = Way.GetSafeNormal();
	Place.AlongCm = Way.Size() * BestShare01;
	for (int32 Index = Data.Lanes[Place.Lane].FirstPoint; Index < BestPoint; ++Index)
	{
		Place.AlongCm += FVector3f::Dist(Data.Points[Index], Data.Points[Index + 1]);
	}
	return Place;
}

FSLRoadRoute FSLRoadGraph::FindRoute(const FVector& From, const FVector& To) const
{
	const FSLLanePlace Start = FindNearestLane(From);
	const FSLLanePlace Goal = FindNearestLane(To);
	if (Start.Lane == INDEX_NONE || Goal.Lane == INDEX_NONE)
	{
		return FSLRoadRoute();
	}
	const FSLRoadLane& StartLane = Data.Lanes[Start.Lane];
	const FSLRoadLane& GoalLane = Data.Lanes[Goal.Lane];
	if (Start.Lane == Goal.Lane && StartLane.Edge == INDEX_NONE && Goal.AlongCm >= Start.AlongCm)
	{
		// Beide auf derselben Spur einer Kreuzung
		FSLRoadRoute Short;
		AddLaneTo(Short, Start.Lane, Start.AlongCm, Goal.AlongCm);
		Short.TimeSec = (Goal.AlongCm - Start.AlongCm) / (StartLane.SpeedKmh * FSLRoadGraphData::KmhToCmPerSec);
		return Short;
	}

	// Auf einer Kreuzung beginnt die Suche an der Kante dahinter und endet an der davor.
	const int32 FirstEdge = StartLane.Edge != INDEX_NONE ? StartLane.Edge : Data.Lanes[Data.NextLanes[StartLane.FirstNext]].Edge;
	int32 LastEdge = GoalLane.Edge;
	double GoalCm = Goal.AlongCm;
	for (int32 Edge = 0; LastEdge == INDEX_NONE && Edge < Data.Edges.Num(); ++Edge)
	{
		const TConstArrayView<FSLRoadTurn> Turns = MakeArrayView(Data.Turns).Slice(Data.Edges[Edge].FirstTurn, Data.Edges[Edge].TurnCount);
		if (Turns.ContainsByPredicate([&Goal](const FSLRoadTurn& Turn) { return Turn.Connector == Goal.Lane; }))
		{
			LastEdge = Edge;
			GoalCm = Data.Edges[Edge].LengthCm;
		}
	}
	if (LastEdge == INDEX_NONE)
	{
		return FSLRoadRoute();
	}

	const double StartCm = StartLane.Edge != INDEX_NONE ? Start.AlongCm : 0.0;
	const double LastDriveSec = GetDriveSec(LastEdge, GoalCm);
	const double SkippedSec = SearchEdges[LastEdge].DriveSec - LastDriveSec;
	const auto GetRestSec = [this, SkippedSec, &Last = SearchEdges[LastEdge]](int32 Edge) { return GetMinTimeSec(SearchEdges[Edge], Last) * DetourShare - SkippedSec; };

	TArray<FKnownEdge> Known;
	Known.SetNum(Data.Edges.Num());
	TArray<FOpenEdge> Open;
	int32 VisitedCount = 0;

	// Liegt das Ziel auf der Startkante schon hinter einem, geht es einmal herum.
	const bool bDirect = FirstEdge == LastEdge && GoalCm >= StartCm;
	double BestSec = bDirect ? GetDriveSec(FirstEdge, GoalCm - StartCm) : TNumericLimits<double>::Max();
	int32 BestPrevious = INDEX_NONE;
	if (!bDirect)
	{
		const double LeaveSec = GetDriveSec(FirstEdge, FMath::Max(Data.Edges[FirstEdge].LengthCm - StartCm, 0.0));
		Open.HeapPush({ FirstEdge, LeaveSec + GetRestSec(FirstEdge) });
		Known[FirstEdge].TimeSec = LeaveSec;
	}
	while (!Open.IsEmpty())
	{
		FOpenEdge Next;
		Open.HeapPop(Next, EAllowShrinking::No);
		if (Next.TotalSec >= BestSec)
		{
			break;
		}
		if (Known[Next.Edge].bDone)
		{
			continue;
		}
		Known[Next.Edge].bDone = true;
		++VisitedCount;

		const FSLRoadEdge& Edge = Data.Edges[Next.Edge];
		for (int32 Index = Edge.FirstTurn; Index < Edge.FirstTurn + Edge.TurnCount; ++Index)
		{
			const FSLRoadTurn& Turn = Data.Turns[Index];
			const double EnterSec = Known[Next.Edge].TimeSec + Turn.TimeSec;
			if (Turn.ToEdge == LastEdge && EnterSec + LastDriveSec < BestSec)
			{
				BestSec = EnterSec + LastDriveSec;
				BestPrevious = Next.Edge;
			}
			FKnownEdge& Target = Known[Turn.ToEdge];
			const double LeaveSec = EnterSec + SearchEdges[Turn.ToEdge].DriveSec;
			if (!Target.bDone && LeaveSec < Target.TimeSec)
			{
				Target.TimeSec = LeaveSec;
				Target.Previous = Next.Edge;
				Open.HeapPush({ Turn.ToEdge, LeaveSec + GetRestSec(Turn.ToEdge) });
			}
		}
	}

	FSLRoadRoute Route;
	if (bDirect || BestPrevious != INDEX_NONE)
	{
		TArray<int32> Edges = { LastEdge };
		for (int32 Edge = BestPrevious; Edge != INDEX_NONE; Edge = Edge == FirstEdge ? INDEX_NONE : Known[Edge].Previous)
		{
			Edges.Add(Edge);
		}
		Algo::Reverse(Edges);
		Route = MakeRoute(Edges, Start, Goal);
		Route.TimeSec = BestSec;
	}
	Route.VisitedCount = VisitedCount;
	return Route;
}

double FSLRoadGraph::GetDriveSec(int32 Edge, double WayCm) const
{
	return WayCm / (Data.Edges[Edge].SpeedKmh * FSLRoadGraphData::KmhToCmPerSec);
}

TArray<float> FSLRoadGraph::MeasureTimes(int32 Start, bool bTowards) const
{
	TArray<float> Times;
	Times.Init(Unreachable, Data.Edges.Num());
	TArray<FOpenEdge> Open;
	const auto Reach = [&Times, &Open](int32 Edge, double TimeSec)
	{
		const float Rounded = static_cast<float>(TimeSec);
		if (Rounded < Times[Edge])
		{
			Times[Edge] = Rounded;
			Open.HeapPush({ Edge, Rounded });
		}
	};
	Reach(Start, 0.0);
	while (!Open.IsEmpty())
	{
		FOpenEdge Next;
		Open.HeapPop(Next, EAllowShrinking::No);
		if (Next.TotalSec > Times[Next.Edge])
		{
			continue;
		}
		if (bTowards)
		{
			const double DriveSec = SearchEdges[Next.Edge].DriveSec;
			for (int32 Index = FirstIncoming[Next.Edge]; Index < FirstIncoming[Next.Edge + 1]; ++Index)
			{
				Reach(Incoming[Index].FromEdge, Next.TotalSec + Incoming[Index].TimeSec + DriveSec);
			}
			continue;
		}
		const FSLRoadEdge& Edge = Data.Edges[Next.Edge];
		for (int32 Index = Edge.FirstTurn; Index < Edge.FirstTurn + Edge.TurnCount; ++Index)
		{
			const FSLRoadTurn& Turn = Data.Turns[Index];
			Reach(Turn.ToEdge, Next.TotalSec + Turn.TimeSec + SearchEdges[Turn.ToEdge].DriveSec);
		}
	}
	return Times;
}

void FSLRoadGraph::BuildSearchEdges()
{
	const int32 EdgeCount = Data.Edges.Num();
	FirstIncoming.Init(0, EdgeCount + 1);
	for (const FSLRoadTurn& Turn : Data.Turns)
	{
		++FirstIncoming[Turn.ToEdge + 1];
	}
	for (int32 Edge = 0; Edge < EdgeCount; ++Edge)
	{
		FirstIncoming[Edge + 1] += FirstIncoming[Edge];
	}
	TArray<int32> Next = FirstIncoming;
	Incoming.SetNum(Data.Turns.Num());
	for (int32 Edge = 0; Edge < EdgeCount; ++Edge)
	{
		for (int32 Index = Data.Edges[Edge].FirstTurn; Index < Data.Edges[Edge].FirstTurn + Data.Edges[Edge].TurnCount; ++Index)
		{
			Incoming[Next[Data.Turns[Index].ToEdge]++] = { Edge, Data.Turns[Index].TimeSec };
		}
	}
	SearchEdges.SetNum(EdgeCount);
	for (int32 Edge = 0; Edge < EdgeCount; ++Edge)
	{
		SearchEdges[Edge].DriveSec = static_cast<float>(GetDriveSec(Edge, Data.Edges[Edge].LengthCm));
	}
	if (EdgeCount == 0)
	{
		return;
	}

	// Jede weitere Marke liegt so weit wie möglich von allen bisherigen entfernt.
	TArray<float> Nearest = MeasureTimes(0, /*bTowards*/ false);
	for (int32 Mark = 0; Mark < LandmarkCount; ++Mark)
	{
		int32 Farthest = INDEX_NONE;
		for (int32 Edge = 0; Edge < EdgeCount; ++Edge)
		{
			if (Nearest[Edge] > 0.0f && Nearest[Edge] < Unreachable && (Farthest == INDEX_NONE || Nearest[Edge] > Nearest[Farthest]))
			{
				Farthest = Edge;
			}
		}
		if (Farthest == INDEX_NONE)
		{
			break;
		}
		const TArray<float> FromMark = MeasureTimes(Farthest, /*bTowards*/ false);
		const TArray<float> ToMark = MeasureTimes(Farthest, /*bTowards*/ true);
		for (int32 Edge = 0; Edge < EdgeCount; ++Edge)
		{
			SearchEdges[Edge].FromMarkSec[Mark] = FromMark[Edge];
			SearchEdges[Edge].ToMarkSec[Mark] = ToMark[Edge];
			Nearest[Edge] = FMath::Min(Nearest[Edge], FromMark[Edge]);
		}
	}
}

double FSLRoadGraph::GetMinTimeSec(const FSearchEdge& From, const FSearchEdge& To)
{
	float TimeSec = 0.0f;
	for (int32 Mark = 0; Mark < LandmarkCount; ++Mark)
	{
		// Über das Ziel zur Marke dauert es nie kürzer als direkt zur Marke. Dasselbe gilt andersherum.
		if (From.ToMarkSec[Mark] < Unreachable && To.ToMarkSec[Mark] < Unreachable)
		{
			TimeSec = FMath::Max(TimeSec, From.ToMarkSec[Mark] - To.ToMarkSec[Mark]);
		}
		if (From.FromMarkSec[Mark] < Unreachable && To.FromMarkSec[Mark] < Unreachable)
		{
			TimeSec = FMath::Max(TimeSec, To.FromMarkSec[Mark] - From.FromMarkSec[Mark]);
		}
	}
	return TimeSec;
}

const FSLRoadTurn* FSLRoadGraph::FindTurn(int32 FromEdge, int32 ToEdge, int32 CurrentLane) const
{
	const FSLRoadEdge& Edge = Data.Edges[FromEdge];
	const FSLRoadTurn* Best = nullptr;
	for (int32 Index = Edge.FirstTurn; Index < Edge.FirstTurn + Edge.TurnCount; ++Index)
	{
		const FSLRoadTurn& Turn = Data.Turns[Index];
		if (Turn.ToEdge == ToEdge && (Best == nullptr || FMath::Abs(Turn.FromLane - CurrentLane) < FMath::Abs(Best->FromLane - CurrentLane)))
		{
			Best = &Turn;
		}
	}
	return Best;
}

void FSLRoadGraph::AddLaneTo(FSLRoadRoute& Route, int32 Lane, double FromCm, double ToCm) const
{
	if (Route.Lanes.IsEmpty() || Route.Lanes.Last() != Lane)
	{
		Route.Lanes.Add(Lane);
	}
	const TConstArrayView<FVector3f> Points = Data.GetPoints(Data.Lanes[Lane]);
	const auto Add = [&Route](const FVector3f& Point)
	{
		const FVector Place(Point);
		if (Route.Points.IsEmpty() || !Route.Points.Last().Equals(Place, 1.0))
		{
			Route.Points.Add(Place);
		}
	};
	double PassedCm = 0.0;
	// Das erste Stück immer, auch wenn Anfang und Ende zusammenfallen.
	for (int32 Index = 1; Index < Points.Num() && (Index == 1 || PassedCm < ToCm); ++Index)
	{
		const double SizeCm = FMath::Max<double>(FVector3f::Dist(Points[Index - 1], Points[Index]), UE_KINDA_SMALL_NUMBER);
		if (PassedCm + SizeCm >= FromCm)
		{
			Add(FMath::Lerp(Points[Index - 1], Points[Index], static_cast<float>(FMath::Max(FromCm - PassedCm, 0.0) / SizeCm)));
			Add(FMath::Lerp(Points[Index - 1], Points[Index], static_cast<float>(FMath::Min((ToCm - PassedCm) / SizeCm, 1.0))));
		}
		PassedCm += SizeCm;
	}
}

FSLRoadRoute FSLRoadGraph::MakeRoute(const TArray<int32>& Edges, const FSLLanePlace& From, const FSLLanePlace& To) const
{
	constexpr double WholeLane = TNumericLimits<double>::Max();
	FSLRoadRoute Route;
	Route.Edges = Edges;

	const bool bStartsOnEdge = Data.Lanes[From.Lane].Edge != INDEX_NONE;
	const bool bEndsOnEdge = Data.Lanes[To.Lane].Edge != INDEX_NONE;
	int32 Lane = From.Lane;
	double AlongCm = From.AlongCm;
	if (!bStartsOnEdge)
	{
		AddLaneTo(Route, From.Lane, From.AlongCm, WholeLane);
		Lane = Data.NextLanes[Data.Lanes[From.Lane].FirstNext];
		AlongCm = 0.0;
	}
	for (int32 Index = 0; Index < Edges.Num(); ++Index)
	{
		const bool bIsLast = Index == Edges.Num() - 1;
		const FSLRoadTurn* Turn = nullptr;
		int32 WantedLane = To.Lane;
		double EndCm = To.AlongCm;
		if (!bIsLast)
		{
			Turn = FindTurn(Edges[Index], Edges[Index + 1], Lane);
			WantedLane = Turn->FromLane;
			EndCm = WholeLane;
		}
		else if (!bEndsOnEdge)
		{
			// Das Ziel liegt auf der Kreuzung am Ende dieser Kante.
			const FSLRoadEdge& Edge = Data.Edges[Edges[Index]];
			Turn = MakeArrayView(Data.Turns).Slice(Edge.FirstTurn, Edge.TurnCount).FindByPredicate([&To](const FSLRoadTurn& Item) { return Item.Connector == To.Lane; });
			WantedLane = Turn->FromLane;
			EndCm = WholeLane;
		}

		if (WantedLane == Lane)
		{
			AddLaneTo(Route, Lane, AlongCm, EndCm);
		}
		else
		{
			// Spurwechsel um die Mitte der restlichen Strecke
			const double RestEndCm = FMath::Min<double>(EndCm, Data.Lanes[WantedLane].LengthCm);
			const double MiddleCm = (AlongCm + RestEndCm) / 2.0;
			const double HalfChangeCm = FMath::Min(LaneChangeCm, FMath::Max(RestEndCm - AlongCm, 0.0)) / 2.0;
			AddLaneTo(Route, Lane, AlongCm, MiddleCm - HalfChangeCm);
			AddLaneTo(Route, WantedLane, MiddleCm + HalfChangeCm, EndCm);
		}
		if (Turn != nullptr && Turn->Connector != INDEX_NONE)
		{
			AddLaneTo(Route, Turn->Connector, 0.0, bIsLast ? To.AlongCm : WholeLane);
		}
		Lane = Turn != nullptr ? Turn->ToLane : Lane;
		AlongCm = 0.0;
	}
	return Route;
}

int32 FSLRoadGraph::FindNode(const FGuid& JunctionId) const
{
	const int32* const Node = NodesById.Find(JunctionId);
	return Node != nullptr ? *Node : INDEX_NONE;
}

ESLSignal FSLRoadGraph::GetSignal(int32 Node, int32 Arm, double TimeSec) const
{
	if (!Data.Nodes.IsValidIndex(Node) || !Data.Nodes[Node].ArmPhases.IsValidIndex(Arm))
	{
		return ESLSignal::None;
	}
	const FSLRoadNode& Item = Data.Nodes[Node];
	return FSLJunctionShape::GetSignal(Item.ArmPhases[Arm], Item.PhaseCount, TimeSec + Item.OffsetSec, Data.Rules);
}

double FSLRoadGraph::GetTimeToChangeSec(int32 Node, double TimeSec) const
{
	if (!Data.Nodes.IsValidIndex(Node) || Data.Nodes[Node].PhaseCount == 0)
	{
		return 0.0;
	}
	return FSLJunctionShape::GetTimeToChangeSec(TimeSec + Data.Nodes[Node].OffsetSec, Data.Rules);
}

TArray<int32> FSLRoadGraph::FindUnreachableEdges() const
{
	TArray<int32> Result;
	if (Data.Edges.IsEmpty())
	{
		return Result;
	}
	const TArray<float> There = MeasureTimes(0, /*bTowards*/ false);
	const TArray<float> Back = MeasureTimes(0, /*bTowards*/ true);
	for (int32 Edge = 0; Edge < Data.Edges.Num(); ++Edge)
	{
		if (There[Edge] == Unreachable || Back[Edge] == Unreachable)
		{
			Result.Add(Edge);
		}
	}
	return Result;
}

double FSLRoadGraph::GetRoadLengthCm() const
{
	double LengthCm = 0.0;
	for (int32 Edge = 0; Edge < Data.Edges.Num(); ++Edge)
	{
		// Die Gegenrichtung ist dieselbe Straße.
		if (Data.Edges[Edge].Reverse == INDEX_NONE || Edge < Data.Edges[Edge].Reverse)
		{
			LengthCm += Data.Edges[Edge].LengthCm;
		}
	}
	return LengthCm;
}

int64 FSLRoadGraph::GetAllocatedSize() const
{
	int64 Size = Data.GetAllocatedSize() + Runs.GetAllocatedSize() + NodesById.GetAllocatedSize() + Incoming.GetAllocatedSize() + FirstIncoming.GetAllocatedSize();
	Size += SearchEdges.GetAllocatedSize();
	for (const TArray<FBounds>& Level : Levels)
	{
		Size += Level.GetAllocatedSize();
	}
	return Size;
}
