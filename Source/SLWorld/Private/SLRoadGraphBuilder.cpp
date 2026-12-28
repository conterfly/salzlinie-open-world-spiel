#include "SLRoadGraphBuilder.h"

#include "SLJunctionShape.h"
#include "SLRoadMeshBuilder.h"
#include "SLRoadPath.h"

namespace
{
	/** Kantenlänge der Zellen, in denen passende Enden gesucht werden. Größer als jeder Abstand, der noch verbindet. */
	constexpr double EndCellCm = 200.0;

	/** Größter Knick zwischen zwei Enden, die aneinanderstoßen. */
	constexpr double MaxJoinAngleDeg = 2.0;

	double GetLineLength(TConstArrayView<FVector> Points)
	{
		double LengthCm = 0.0;
		for (int32 Index = 1; Index < Points.Num(); ++Index)
		{
			LengthCm += FVector::Dist(Points[Index - 1], Points[Index]);
		}
		return LengthCm;
	}

	FIntPoint GetEndCell(const FVector& Position)
	{
		return FIntPoint(FMath::FloorToInt32(Position.X / EndCellCm), FMath::FloorToInt32(Position.Y / EndCellCm));
	}

	/** Ein Ende einer Straße im Netz: welche Kante kommt hier an, welche geht hier ab. */
	struct FRoadEnd
	{
		FSLRoadSocket Socket;
		int32 InEdge = INDEX_NONE;
		int32 OutEdge = INDEX_NONE;
		int32 Node = INDEX_NONE;
	};

	class FBuilder
	{
	public:
		FBuilder(const FSLRoadRules& InRules, TArray<FString>& InProblems) : Rules(InRules), Problems(InProblems)
		{
			Data.Rules = InRules;
		}

		void AddRoad(const FSLRoadRecord& Road);
		void AddJunction(const FSLJunctionRecord& Junction);
		void JoinRoads();
		void Finish();

		FSLRoadGraphData Data;

	private:
		int32 AddLane(const TArray<FVector>& Points, double SpeedKmh, const FSLRoadProfile& Profile, double SideWidthCm);
		int32 AddEdge(const FSLRoadRecord& Road, const FSLRoadPath& Path, bool bForward);
		void AddTurn(int32 FromEdge, int32 ToEdge, int32 FromLane, int32 ToLane, int32 Connector, double DelaySec);
		void AddEnd(const FSLRoadSocket& Socket, int32 InEdge, int32 OutEdge);
		void Connect(FRoadEnd& End, int32 Node);

		/** Jede Spur geht in dieselbe Spur der nächsten Straße über. */
		void JoinEdges(int32 FromEdge, int32 ToEdge);

		/** Freies Straßenende, das hier passt. */
		FRoadEnd* FindEnd(const FSLRoadSocket& Socket);

		const FSLRoadRules& Rules;
		TArray<FString>& Problems;
		TArray<FRoadEnd> Ends;
		TMultiMap<FIntPoint, int32> EndsByCell;

		/** Je Kante und je Spur, am Ende lückenlos in die Listen kopiert. */
		TArray<TArray<FSLRoadTurn>> TurnsByEdge;
		TArray<TArray<int32>> NextByLane;
		TArray<TArray<int32>> YieldsByLane;
	};

	FSLRoadSocket MakeArmSocket(const FSLJunctionRecord& Junction, const FSLJunctionShape& Shape, int32 Arm)
	{
		FSLRoadSocket Socket;
		Socket.Position = Shape.GetSocket(Arm);
		Socket.Outward = Shape.Arms[Arm].Direction;
		Socket.Profile = Junction.Arms[Arm].Profile;
		Socket.OwnerId = Junction.Id;
		Socket.Slot = Arm;
		Socket.bIsJunction = true;
		Socket.bReceives = Junction.Arms[Arm].GetInLaneCount() > 0;
		Socket.bSends = Junction.Arms[Arm].GetOutLaneCount() > 0;
		return Socket;
	}

	/** Alles neben der äußersten Spur, was noch zur Straße gehört. */
	double GetSideWidthCm(const FSLRoadProfile& Profile, double EdgeCm)
	{
		return Profile.ParkingWidthCm + Profile.ShoulderWidthCm + EdgeCm;
	}

	int32 FBuilder::AddLane(const TArray<FVector>& Points, double SpeedKmh, const FSLRoadProfile& Profile, double SideWidthCm)
	{
		FSLRoadLane& Lane = Data.Lanes.AddDefaulted_GetRef();
		const TArray<FVector> Simple = FSLRoadGraphBuilder::Simplify(Points, Rules.LaneErrorCm);
		Lane.FirstPoint = Data.Points.Num();
		Lane.PointCount = Simple.Num();
		for (const FVector& Point : Simple)
		{
			Data.Points.Add(FVector3f(Point));
		}
		Lane.LengthCm = static_cast<float>(GetLineLength(Simple));
		Lane.SpeedKmh = static_cast<float>(SpeedKmh);
		Lane.WidthCm = static_cast<float>(Profile.LaneWidthCm);
		Lane.SideWidthCm = static_cast<float>(SideWidthCm);
		Lane.Uses = Profile.Uses;
		NextByLane.AddDefaulted();
		YieldsByLane.AddDefaulted();
		return Data.Lanes.Num() - 1;
	}

	int32 FBuilder::AddEdge(const FSLRoadRecord& Road, const FSLRoadPath& Path, bool bForward)
	{
		const int32 Edge = Data.Edges.AddDefaulted();
		TurnsByEdge.AddDefaulted();
		const int32 FirstLane = Data.Lanes.Num();
		const double EdgeCm = FMath::Max(USLRoadMeshBuilder::GetEdgeWidthCm(Road.LeftEdge), USLRoadMeshBuilder::GetEdgeWidthCm(Road.RightEdge));
		for (int32 Index = 0; Index < Road.Profile.LaneCount; ++Index)
		{
			const int32 ProfileLane = bForward ? Index : Road.Profile.LaneCount + Index;
			const int32 Lane = AddLane(Path.GetLine(Road.Profile.GetLaneOffsetCm(ProfileLane), !bForward), Road.Profile.SpeedKmh, Road.Profile, GetSideWidthCm(Road.Profile, EdgeCm));
			Data.Lanes[Lane].Edge = Edge;
		}
		FSLRoadEdge& New = Data.Edges[Edge];
		New.FirstLane = FirstLane;
		New.LaneCount = Road.Profile.LaneCount;
		New.LengthCm = static_cast<float>(Path.GetLengthCm());
		New.SpeedKmh = static_cast<float>(Road.Profile.SpeedKmh);
		New.Kind = Road.Profile.Kind;
		return Edge;
	}

	void FBuilder::AddRoad(const FSLRoadRecord& Road)
	{
		const FSLRoadPath Path = FSLRoadPath::Make(Road.Knots, Rules);
		for (const FString& Problem : Path.FindProblems(Road.Profile))
		{
			Problems.Add(FString::Printf(TEXT("%s: %s"), *Road.Name, *Problem));
		}
		if (Path.Rows.IsEmpty())
		{
			return;
		}
		const int32 Forward = AddEdge(Road, Path, /*bForward*/ true);
		const int32 Backward = Road.Profile.bOneWay ? INDEX_NONE : AddEdge(Road, Path, /*bForward*/ false);
		if (Backward != INDEX_NONE)
		{
			Data.Edges[Forward].Reverse = Backward;
			Data.Edges[Backward].Reverse = Forward;
		}
		AddEnd(FSLRoadGraphBuilder::MakeRoadSocket(Road, /*bIsEnd*/ false), Backward, Forward);
		AddEnd(FSLRoadGraphBuilder::MakeRoadSocket(Road, /*bIsEnd*/ true), Forward, Backward);
	}

	void FBuilder::AddEnd(const FSLRoadSocket& Socket, int32 InEdge, int32 OutEdge)
	{
		EndsByCell.Add(GetEndCell(Socket.Position), Ends.Num());
		Ends.Add({ Socket, InEdge, OutEdge });
	}

	void FBuilder::Connect(FRoadEnd& End, int32 Node)
	{
		End.Node = Node;
		if (End.InEdge != INDEX_NONE)
		{
			FSLRoadEdge& Edge = Data.Edges[End.InEdge];
			Edge.ToNode = Node;
			for (int32 Lane = Edge.FirstLane; Lane < Edge.FirstLane + Edge.LaneCount; ++Lane)
			{
				Data.Lanes[Lane].Node = Node;
			}
		}
		if (End.OutEdge != INDEX_NONE)
		{
			Data.Edges[End.OutEdge].FromNode = Node;
		}
	}

	FRoadEnd* FBuilder::FindEnd(const FSLRoadSocket& Socket)
	{
		const FIntPoint Middle = GetEndCell(Socket.Position);
		TArray<int32, TInlineAllocator<8>> Found;
		for (int32 X = Middle.X - 1; X <= Middle.X + 1; ++X)
		{
			for (int32 Y = Middle.Y - 1; Y <= Middle.Y + 1; ++Y)
			{
				EndsByCell.MultiFind(FIntPoint(X, Y), Found);
				for (const int32 Index : Found)
				{
					FRoadEnd& End = Ends[Index];
					if (End.Node == INDEX_NONE && FSLRoadGraphBuilder::Fits(End.Socket, Socket, Rules))
					{
						return &End;
					}
				}
				Found.Reset();
			}
		}
		return nullptr;
	}

	void FBuilder::AddTurn(int32 FromEdge, int32 ToEdge, int32 FromLane, int32 ToLane, int32 Connector, double DelaySec)
	{
		FSLRoadTurn& Turn = TurnsByEdge[FromEdge].AddDefaulted_GetRef();
		Turn.ToEdge = ToEdge;
		Turn.FromLane = FromLane;
		Turn.ToLane = ToLane;
		Turn.Connector = Connector;
		Turn.TimeSec = static_cast<float>(DelaySec);
		if (Connector != INDEX_NONE)
		{
			Turn.TimeSec += static_cast<float>(Data.Lanes[Connector].LengthCm / (Data.Lanes[Connector].SpeedKmh * FSLRoadGraphData::KmhToCmPerSec));
			NextByLane[FromLane].Add(Connector);
			NextByLane[Connector].Add(ToLane);
		}
		else
		{
			NextByLane[FromLane].Add(ToLane);
		}
	}

	void FBuilder::AddJunction(const FSLJunctionRecord& Junction)
	{
		FSLJunctionShape Shape;
		FString Problem;
		if (!Shape.Make(Junction, Rules, Problem))
		{
			Problems.Add(Problem);
			return;
		}
		const int32 Node = Data.Nodes.AddDefaulted();
		Data.Nodes[Node].JunctionId = Junction.Id;
		Data.Nodes[Node].Position = Junction.Position;
		if (Junction.bHasLights)
		{
			Data.Nodes[Node].PhaseCount = Shape.PhaseCount;
			Data.Nodes[Node].OffsetSec = Junction.OffsetSec;
			for (const FSLJunctionShape::FArm& Arm : Shape.Arms)
			{
				Data.Nodes[Node].ArmPhases.Add(static_cast<uint8>(Arm.Phase));
			}
		}

		// Kanten je Arm, INDEX_NONE ohne Straße
		TArray<int32> InEdges;
		TArray<int32> OutEdges;
		for (int32 Arm = 0; Arm < Shape.Arms.Num(); ++Arm)
		{
			FRoadEnd* const End = FindEnd(MakeArmSocket(Junction, Shape, Arm));
			InEdges.Add(End != nullptr ? End->InEdge : INDEX_NONE);
			OutEdges.Add(End != nullptr ? End->OutEdge : INDEX_NONE);
			if (End == nullptr)
			{
				Problems.Add(FString::Printf(TEXT("%s: Am Arm mit %.0f Grad liegt keine passende Strasse"), *Junction.Name, Junction.Arms[Arm].YawDeg));
				continue;
			}
			Connect(*End, Node);
		}

		// Stelle in Shape.Lanes -> Stelle in Data.Lanes
		TArray<int32> LaneNumbers;
		LaneNumbers.Init(INDEX_NONE, Shape.Lanes.Num());
		for (int32 Index = 0; Index < Shape.Lanes.Num(); ++Index)
		{
			const FSLJunctionLane& Lane = Shape.Lanes[Index];
			const int32 InEdge = InEdges[Lane.FromArm];
			const int32 OutEdge = OutEdges[Lane.ToArm];
			if (InEdge == INDEX_NONE || OutEdge == INDEX_NONE)
			{
				continue;
			}
			const FSLRoadProfile& Profile = Junction.Arms[Lane.FromArm].Profile;
			const bool bStraight = Lane.Turn == ESLTurn::Straight;
			const double SpeedKmh = FMath::Min(Profile.SpeedKmh, bStraight ? Junction.Arms[Lane.ToArm].Profile.SpeedKmh : Rules.TurnSpeedKmh);
			// An den Ecken liegt fast immer ein Gehweg, einzeln nachzusehen lohnt sich nicht.
			const int32 Connector = AddLane(Lane.Points, SpeedKmh, Profile, GetSideWidthCm(Profile, USLRoadMeshBuilder::GetEdgeWidthCm(ESLRoadEdge::Sidewalk)));
			Data.Lanes[Connector].Node = Node;
			Data.Lanes[Connector].Phase = Junction.bHasLights ? Shape.Arms[Lane.FromArm].Phase : INDEX_NONE;
			LaneNumbers[Index] = Connector;
			const double DelaySec = Junction.bHasLights ? Rules.LightDelaySec : bStraight ? 0.0 : Rules.TurnDelaySec;
			AddTurn(InEdge, OutEdge, Data.Edges[InEdge].FirstLane + Lane.FromLane, Data.Edges[OutEdge].FirstLane + Lane.ToLane, Connector, DelaySec);
		}
		for (int32 Index = 0; Index < Shape.Lanes.Num(); ++Index)
		{
			for (const int32 Yield : Shape.Lanes[Index].Yields)
			{
				if (LaneNumbers[Index] != INDEX_NONE && LaneNumbers[Yield] != INDEX_NONE)
				{
					YieldsByLane[LaneNumbers[Index]].Add(LaneNumbers[Yield]);
				}
			}
		}
	}

	void FBuilder::JoinRoads()
	{
		for (FRoadEnd& A : Ends)
		{
			if (A.Node != INDEX_NONE)
			{
				continue;
			}
			const int32 Node = Data.Nodes.AddDefaulted();
			Data.Nodes[Node].Position = A.Socket.Position;
			Connect(A, Node);
			FRoadEnd* const B = FindEnd(A.Socket);
			if (B == nullptr)
			{
				continue;
			}
			Connect(*B, Node);
			JoinEdges(A.InEdge, B->OutEdge);
			JoinEdges(B->InEdge, A.OutEdge);
		}
	}

	void FBuilder::JoinEdges(int32 FromEdge, int32 ToEdge)
	{
		for (int32 Lane = 0; FromEdge != INDEX_NONE && Lane < Data.Edges[FromEdge].LaneCount; ++Lane)
		{
			AddTurn(FromEdge, ToEdge, Data.Edges[FromEdge].FirstLane + Lane, Data.Edges[ToEdge].FirstLane + Lane, /*Connector*/ INDEX_NONE, /*DelaySec*/ 0.0);
		}
	}

	void FBuilder::Finish()
	{
		for (int32 Edge = 0; Edge < Data.Edges.Num(); ++Edge)
		{
			Data.Edges[Edge].FirstTurn = Data.Turns.Num();
			Data.Edges[Edge].TurnCount = TurnsByEdge[Edge].Num();
			Data.Turns.Append(TurnsByEdge[Edge]);
		}
		for (int32 Lane = 0; Lane < Data.Lanes.Num(); ++Lane)
		{
			Data.Lanes[Lane].FirstNext = Data.NextLanes.Num();
			Data.Lanes[Lane].NextCount = NextByLane[Lane].Num();
			Data.NextLanes.Append(NextByLane[Lane]);
			Data.Lanes[Lane].FirstYield = Data.YieldLanes.Num();
			Data.Lanes[Lane].YieldCount = YieldsByLane[Lane].Num();
			Data.YieldLanes.Append(YieldsByLane[Lane]);
		}
	}
}

FSLRoadGraphData FSLRoadGraphBuilder::Build(TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions, const FSLRoadRules& Rules, TArray<FString>& OutProblems)
{
	FBuilder Builder(Rules, OutProblems);
	for (const FSLRoadRecord& Road : Roads)
	{
		Builder.AddRoad(Road);
	}
	for (const FSLJunctionRecord& Junction : Junctions)
	{
		Builder.AddJunction(Junction);
	}
	Builder.JoinRoads();
	Builder.Finish();
	return MoveTemp(Builder.Data);
}

TArray<FSLRoadSocket> FSLRoadGraphBuilder::FindSockets(TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions, const FSLRoadRules& Rules)
{
	TArray<FSLRoadSocket> Sockets;
	for (const FSLJunctionRecord& Junction : Junctions)
	{
		FSLJunctionShape Shape;
		FString Problem;
		if (Shape.Make(Junction, Rules, Problem))
		{
			for (int32 Arm = 0; Arm < Shape.Arms.Num(); ++Arm)
			{
				Sockets.Add(MakeArmSocket(Junction, Shape, Arm));
			}
		}
	}
	for (const FSLRoadRecord& Road : Roads)
	{
		if (Road.Knots.Num() >= 2)
		{
			Sockets.Add(MakeRoadSocket(Road, /*bIsEnd*/ false));
			Sockets.Add(MakeRoadSocket(Road, /*bIsEnd*/ true));
		}
	}
	return Sockets;
}

FSLRoadSocket FSLRoadGraphBuilder::MakeRoadSocket(const FSLRoadRecord& Road, bool bIsEnd)
{
	const FSLRoadKnot& Knot = bIsEnd ? Road.Knots.Last() : Road.Knots[0];
	FSLRoadSocket Socket;
	Socket.Position = Knot.Position;
	Socket.Outward = (bIsEnd ? Knot.ArriveTangent : -Knot.LeaveTangent).GetSafeNormal2D();
	Socket.Profile = Road.Profile;
	Socket.OwnerId = Road.Id;
	Socket.Slot = bIsEnd ? 1 : 0;
	// Eine Einbahnstraße nimmt nur am Anfang Verkehr auf und gibt ihn nur am Ende ab.
	Socket.bReceives = !Road.Profile.bOneWay || !bIsEnd;
	Socket.bSends = !Road.Profile.bOneWay || bIsEnd;
	return Socket;
}

bool FSLRoadGraphBuilder::HasSameLanes(const FSLRoadSocket& A, const FSLRoadSocket& B)
{
	return A.Profile.Matches(B.Profile) && A.bReceives == B.bSends && A.bSends == B.bReceives;
}

bool FSLRoadGraphBuilder::Fits(const FSLRoadSocket& A, const FSLRoadSocket& B, const FSLRoadRules& Rules)
{
	return FVector::DistSquared(A.Position, B.Position) <= FMath::Square(Rules.JoinCm)
		&& FVector::DotProduct(A.Outward, B.Outward) < -FMath::Cos(FMath::DegreesToRadians(MaxJoinAngleDeg))
		&& HasSameLanes(A, B);
}

TArray<FVector> FSLRoadGraphBuilder::Simplify(const TArray<FVector>& Points, double ErrorCm)
{
	if (Points.Num() < 3)
	{
		return Points;
	}
	TArray<FVector> Result = { Points[0] };
	int32 Start = 0;
	for (int32 End = 2; End < Points.Num(); ++End)
	{
		bool bStraight = true;
		for (int32 Index = Start + 1; Index < End && bStraight; ++Index)
		{
			bStraight = FMath::PointDistToSegmentSquared(Points[Index], Points[Start], Points[End]) <= FMath::Square(ErrorCm);
		}
		if (!bStraight)
		{
			Start = End - 1;
			Result.Add(Points[Start]);
		}
	}
	Result.Add(Points.Last());
	return Result;
}
