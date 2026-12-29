// Bäume und Büsche: Aus dem gewachsenen Gerüst werden Rinde, Zweige, Blätter, Blüten und Früchte.

#include "SLPlantSource.h"

namespace
{
	/** Blätter sitzen nur an Trieben, die höchstens so alt sind. */
	constexpr int32 LeafAgeCount = 3;

	/** Radius eines Zweigs am Anfang und an der Spitze. */
	constexpr double TwigTipRadiusCm = 0.07;

	/** Höhe der Büsche, bis zu der sie ein Auto bremsen. */
	constexpr double BushHullHeightCm = 120.0;

	/** Der Umfang eines Buschs ist locker, erst weiter innen bremst er. */
	constexpr double BushHullShare = 0.7;
}

FSLPlantMesh FSLPlantSource::GrowWoody()
{
	// Zweige und Blätter kommen oben noch dazu.
	const double WoodCm = FMath::Max(HeightCm - Row.TwigCm * 0.8, HeightCm * 0.6);
	TArray<FSLTreeNode> Nodes = FSLTreeGrowth::Grow(Row.Growth, Habit, Seed, WoodCm, Row.TrunkCm);
	FitWidth(Nodes);
	SwayTopCm = 1.0;
	for (const FSLTreeNode& Node : Nodes)
	{
		SwayTopCm = FMath::Max(SwayTopCm, Node.Place.Z);
	}
	const TArray<int32> LimbOfNode = FindLimbs(Nodes);
	const TArray<double> Shares = GetBranchShares(Nodes, LimbOfNode);
	AddWood(Nodes, LimbOfNode, Shares);
	if (Row.LeafForm == ESLLeafForm::Dagger)
	{
		AddDryLeaves(Nodes, LimbOfNode, Shares);
	}
	else
	{
		AddStubs(Nodes);
	}
	AddStilts(Nodes);
	AddTwigs(Nodes, LimbOfNode, Shares);
	AddWoodHulls(Nodes);
	return MoveTemp(Mesh);
}

void FSLPlantSource::FitWidth(TArray<FSLTreeNode>& Nodes) const
{
	if (Habit == ESLPlantHabit::Forest)
	{
		// Zwischen Nachbarn bestimmt das Licht die Breite.
		return;
	}
	TArray<double> Reaches;
	for (const FSLTreeNode& Node : Nodes)
	{
		Reaches.Add(Node.Place.Size2D());
	}
	Reaches.Sort();
	const double ReachCm = Reaches[(Reaches.Num() - 1) * 97 / 100] + Row.TwigCm * 0.6;
	const double Factor = FMath::Clamp(Row.WidthM * 50.0 / FMath::Max(ReachCm, 1.0), 0.25, 1.8);
	for (FSLTreeNode& Node : Nodes)
	{
		Node.Place.X *= Factor;
		Node.Place.Y *= Factor;
	}
}

TArray<int32> FSLPlantSource::FindLimbs(TConstArrayView<FSLTreeNode> Nodes)
{
	// Ein einzelner Stamm steht fest, seine Äste drehen sich. Bei mehreren Stämmen dreht sich jeder um seinen Fuß.
	const bool bManyStems = Row.Growth.StemCount > 1;
	TArray<int32> LimbOfNode;
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FSLTreeNode& Node = Nodes[Index];
		if (Node.Parent == INDEX_NONE)
		{
			LimbOfNode.Add(bManyStems ? AddLimb(Node.Place) : 0);
		}
		else if (!bManyStems && Node.Order == 1 && Nodes[Node.Parent].Order == 0)
		{
			LimbOfNode.Add(AddLimb(Nodes[Node.Parent].Place));
		}
		else
		{
			LimbOfNode.Add(LimbOfNode[Node.Parent]);
		}
	}
	return LimbOfNode;
}

TArray<double> FSLPlantSource::GetBranchShares(TConstArrayView<FSLTreeNode> Nodes, TConstArrayView<int32> LimbOfNode) const
{
	// Weg vom Ansatz des Hauptasts bis zur Stelle, gemessen am längsten Weg.
	TArray<double> Ways;
	TArray<double> Longest;
	Ways.Init(0.0, Nodes.Num());
	Longest.Init(0.0, Mesh.Limbs.Num());
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		const int32 Limb = LimbOfNode[Index];
		if (Nodes[Index].Parent != INDEX_NONE && Limb != 0)
		{
			Ways[Index] = Ways[Nodes[Index].Parent] + FVector::Dist(Nodes[Index].Place, Nodes[Nodes[Index].Parent].Place);
			Longest[Limb] = FMath::Max(Longest[Limb], Ways[Index]);
		}
	}
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		// Kurze Äste wippen weniger als lange.
		Ways[Index] = FMath::Square(Ways[Index] / FMath::Max(Longest[LimbOfNode[Index]], HeightCm * 0.35));
	}
	return Ways;
}

void FSLPlantSource::AddWood(TConstArrayView<FSLTreeNode> Nodes, TConstArrayView<int32> LimbOfNode, TConstArrayView<double> Shares)
{
	const double PhaseA = Random(0.0, UE_DOUBLE_TWO_PI);
	const double PhaseB = Random(0.0, UE_DOUBLE_TWO_PI);
	const double PhaseC = Random(0.0, UE_DOUBLE_TWO_PI);
	const int32 ToeCount = 4 + FMath::FloorToInt32(Dice.Next() * 3.0);
	const int32 FluteCount = 3 + FMath::FloorToInt32(Dice.Next() * 3.0);
	const double TurnPerCm = Random(0.002, 0.006) * (Dice.Next() < 0.5 ? -1.0 : 1.0);
	const double TrunkRadiusCm = Row.TrunkCm / 2.0;
	const auto ShapeTrunk = [this, PhaseA, PhaseB, PhaseC, ToeCount, FluteCount, TurnPerCm, TrunkRadiusCm](double AngleRad, const FVector& Place, double RadiusCm)
	{
		// Unten laufen Wurzeln aus, oben wird der Stamm rund.
		const double Foot = Row.RootFlareFactor * FMath::Exp(-FMath::Max(Place.Z, 0.0) / (TrunkRadiusCm * 2.6));
		const double Toes = 0.6 + 0.4 * FMath::Cos(ToeCount * AngleRad + PhaseA + 0.7 * FMath::Sin(2.0 * AngleRad + PhaseB));
		const double Thick01 = FMath::Clamp(RadiusCm / FMath::Max(TrunkRadiusCm, 0.1), 0.0, 1.0);
		const double Turn = Place.Z * TurnPerCm;
		const double Flutes = 0.6 * FMath::Cos(FluteCount * AngleRad + Turn + PhaseC) + 0.4 * FMath::Cos((FluteCount + 2) * AngleRad - Turn * 0.7 + PhaseB);
		return RadiusCm * (1.0 + Foot * Toes) * (1.0 + Row.FluteShare01 * Thick01 * Flutes);
	};

	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FSLTreeNode& First = Nodes[Index];
		const bool bRoot = First.Parent == INDEX_NONE;
		if (!bRoot && Nodes[First.Parent].Next == Index)
		{
			// Gehört zu einem Ast, der weiter unten angefangen hat.
			continue;
		}
		TArray<FSLTubePoint> Points;
		if (bRoot)
		{
			Points.Add({ First.Place - FVector(0.0, 0.0, Row.IsTree() ? PlantBuriedCm : 6.0), First.RadiusCm * 1.05, 0.0 });
		}
		else
		{
			// Der Ast beginnt in der Mitte des Stamms und ist am Ansatz dicker.
			const FSLTreeNode& Parent = Nodes[First.Parent];
			const FVector Out = (First.Place - Parent.Place).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
			const double CollarCm = FMath::Min(First.RadiusCm * 1.45, Parent.RadiusCm * 0.85);
			Points.Add({ Parent.Place, CollarCm, Shares[First.Parent] });
			const double GapCm = FVector::Dist(First.Place, Parent.Place);
			if (GapCm > Parent.RadiusCm * 1.6)
			{
				Points.Add({ Parent.Place + Out * Parent.RadiusCm * 1.15, FMath::Min(First.RadiusCm * 1.2, CollarCm),
					FMath::Lerp(Shares[First.Parent], Shares[Index], FMath::Min(Parent.RadiusCm / GapCm, 1.0)) });
			}
		}
		for (int32 Node = Index; Node != INDEX_NONE; Node = Nodes[Node].Next)
		{
			Points.Add({ Nodes[Node].Place, Nodes[Node].RadiusCm, Shares[Node] });
		}
		FSLTubeLook Look = MakeBark(LimbOfNode[Index], ToByte(Dice.Next()));
		if (bRoot && Row.IsTree())
		{
			Look.Shape = ShapeTrunk;
		}
		FSLPlantTube::Add(Mesh, FSLPlantTube::Refine(Points), Look, /*bCapEnd*/ false);
	}
}

void FSLPlantSource::AddStubs(TConstArrayView<FSLTreeNode> Nodes)
{
	if (Row.StubCount == 0)
	{
		return;
	}
	// Zwischen Brusthöhe und den ersten lebenden Ästen
	double CrownCm = HeightCm;
	TArray<int32> Trunk;
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		if (Nodes[Index].Order == 0)
		{
			Trunk.Add(Index);
		}
		else if (Nodes[Index].RadiusCm > 1.5)
		{
			CrownCm = FMath::Min(CrownCm, Nodes[Index].Place.Z);
		}
	}
	for (int32 Stub = 0; Stub < Row.StubCount; ++Stub)
	{
		const FSLTreeNode& Node = Nodes[Trunk[FMath::FloorToInt32(Dice.Next() * Trunk.Num())]];
		if (Node.Place.Z < 130.0 || Node.Place.Z > CrownCm + 150.0)
		{
			continue;
		}
		const double YawRad = Random(0.0, UE_DOUBLE_TWO_PI);
		const FVector Out = FVector(FMath::Cos(YawRad), FMath::Sin(YawRad), Random(-0.35, 0.3)).GetSafeNormal();
		const double LengthCm = Node.RadiusCm + (Dice.Next() < 0.7 ? Random(4.0, 18.0) : Random(25.0, 90.0));
		const double RadiusCm = FMath::Min(Random(0.8, 2.2), Node.RadiusCm * 0.3);
		TArray<FSLTubePoint> Points;
		Points.Add({ Node.Place + Out * Node.RadiusCm * 0.6, RadiusCm * 1.3, 0.0 });
		Points.Add({ Node.Place + Out * (Node.RadiusCm + (LengthCm - Node.RadiusCm) * 0.5), RadiusCm, 0.0 });
		Points.Add({ Node.Place + Out * LengthCm + FVector(0.0, 0.0, -0.12 * LengthCm), RadiusCm * 0.7, 0.0 });
		FSLPlantTube::Add(Mesh, FSLPlantTube::Refine(Points), MakeBark(0, 0), /*bCapEnd*/ true);
	}
}

void FSLPlantSource::AddDryLeaves(TConstArrayView<FSLTreeNode> Nodes, TConstArrayView<int32> LimbOfNode, TConstArrayView<double> Shares)
{
	if (Row.StubCount == 0)
	{
		return;
	}
	// Am dicken Stamm sind sie längst abgefallen.
	const double MaxRadiusCm = Row.Growth.TipCm * 0.75;
	const FSLOrganSlots Slots = GetOneSlot(Row.Core);
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FSLTreeNode& Node = Nodes[Index];
		if (Node.Parent == INDEX_NONE || Node.RadiusCm > MaxRadiusCm)
		{
			continue;
		}
		const FVector& Before = Nodes[Node.Parent].Place;
		const FVector Axis = (Node.Place - Before).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		const double TurnStart = Random(0.0, 360.0);
		for (int32 Number = 0; Number < Row.StubCount; ++Number)
		{
			const FVector Out = Spread(Axis, 90.0, TurnStart + GoldenTurnDeg * Number);
			FSLOrganPlace Leaf;
			Leaf.Stalk = FMath::Lerp(Before, Node.Place, (Number + Dice.Next()) / Row.StubCount) + Out * Node.RadiusCm * 0.8;
			// Junge trockene Blätter stehen noch ab, alte liegen am Arm an.
			Leaf.Direction = (Out * Random(0.25, 0.9) - Axis - FVector(0.0, 0.0, Random(0.1, 0.7))).GetSafeNormal(UE_SMALL_NUMBER, Out);
			Leaf.Up = Out;
			Leaf.LengthCm = Row.LeafCm * Random(0.55, 0.95);
			Leaf.Limb = LimbOfNode[Index];
			Leaf.Motion = FColor(ToByte(GetTrunkShare(Leaf.Stalk)), ToByte(Shares[Index]), 0, ToByte(Dice.Next()));
			Leaf.Flutter01 = 0.1;
			Leaf.Tone01 = Dice.Next();
			FSLOrganStamp::Add(Mesh, Leaves[Number % Leaves.Num()], Leaf, Slots);
		}
	}
}

void FSLPlantSource::AddStilts(TConstArrayView<FSLTreeNode> Nodes)
{
	// Die Wurzeln springen im Bogen vom Stamm ab und stecken im Schlamm, dickere teilen sich noch einmal.
	const double ReachCm = HeightCm * 0.32;
	for (int32 Stilt = 0; Stilt < Row.StiltCount; ++Stilt)
	{
		const double High01 = FMath::Sqrt((Stilt + Random(0.2, 0.8)) / Row.StiltCount);
		const double StartCm = FMath::Lerp(25.0, HeightCm * 0.34, High01);
		const FSLTreeNode* Node = &Nodes[0];
		for (const FSLTreeNode& Candidate : Nodes)
		{
			Node = Candidate.Order == 0 && FMath::Abs(Candidate.Place.Z - StartCm) < FMath::Abs(Node->Place.Z - StartCm) ? &Candidate : Node;
		}
		const double YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Stilt + Random(-20.0, 20.0));
		const FVector Out(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0);
		const double SpanCm = ReachCm * High01 * Random(0.7, 1.15) + 15.0;
		const double RadiusCm = FMath::Lerp(1.4, 3.2, Dice.Next()) * FMath::Lerp(1.0, 0.75, High01);
		const auto GetPoint = [&](double Along01, double Wide)
		{
			return FVector(Node->Place.X, Node->Place.Y, 0.0) + Out * SpanCm * Along01 * Wide
				+ FVector(0.0, 0.0, StartCm + SpanCm * 0.35 * Along01 - (StartCm + SpanCm * 0.35 + PlantBuriedCm) * FMath::Pow(Along01, 2.6));
		};
		TArray<FSLTubePoint> Points;
		for (const double Along01 : { 0.0, 0.2, 0.45, 0.7, 0.88, 1.0 })
		{
			Points.Add({ GetPoint(Along01, 1.0) + RandomDirection() * RadiusCm * Along01, RadiusCm * FMath::Lerp(1.25, 0.8, Along01), 0.0 });
		}
		FSLPlantTube::Add(Mesh, FSLPlantTube::Refine(Points), MakeBark(0, 0), /*bCapEnd*/ false);
		if (Dice.Next() < 0.6)
		{
			const FVector Aside(-Out.Y, Out.X, 0.0);
			const double Way = SpanCm * Random(0.25, 0.5) * (Dice.Next() < 0.5 ? -1.0 : 1.0);
			TArray<FSLTubePoint> Fork;
			const FVector Start = Points[2].Place;
			for (const double Along01 : { 0.0, 0.35, 0.7, 1.0 })
			{
				Fork.Add({ Start + Aside * Way * Along01 + Out * SpanCm * 0.3 * Along01 + FVector(0.0, 0.0, -(Start.Z + PlantBuriedCm) * FMath::Pow(Along01, 1.8)), RadiusCm * 0.7, 0.0 });
			}
			FSLPlantTube::Add(Mesh, FSLPlantTube::Refine(Fork), MakeBark(0, 0), /*bCapEnd*/ false);
		}
	}
}

void FSLPlantSource::AddTwigs(TConstArrayView<FSLTreeNode> Nodes, TConstArrayView<int32> LimbOfNode, TConstArrayView<double> Shares)
{
	const bool bOnlyTips = Row.LeafForm == ESLLeafForm::Dagger;
	TArray<int32> Places;
	TArray<double> Sums;
	double Sum = 0.0;
	double LowCm = HeightCm;
	double TopCm = 0.0;
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		const FSLTreeNode& Node = Nodes[Index];
		const bool bTip = Node.Next == INDEX_NONE;
		if (Node.Parent == INDEX_NONE || (bOnlyTips ? !bTip : Node.Age > LeafAgeCount && !bTip))
		{
			continue;
		}
		Sum += 0.12 + Node.Light01;
		Places.Add(Index);
		Sums.Add(Sum);
		LowCm = FMath::Min(LowCm, Node.Place.Z);
		TopCm = FMath::Max(TopCm, Node.Place.Z);
	}
	if (Places.IsEmpty())
	{
		return;
	}

	// Waldbäume tragen nur oben Laub.
	const double LeafShare = Habit == ESLPlantHabit::Forest ? 0.75 : 1.0;
	const int32 TwigCount = bOnlyTips ? Places.Num() : FMath::Max(FMath::RoundToInt32(Row.LeafCount * LeafShare / Row.TwigLeafCount), 1);
	const FVector Middle(0.0, 0.0, FMath::Lerp(LowCm, TopCm, 0.35));
	int32 Place = 0;
	int32 LastNode = INDEX_NONE;
	for (int32 Index = 0; Index < TwigCount; ++Index)
	{
		if (bOnlyTips)
		{
			Place = Index;
		}
		else
		{
			// Gleichmäßig über die Krone, helle Stellen bekommen mehr.
			const double Target = Sum * (Index + Dice.Next()) / TwigCount;
			while (Place + 1 < Sums.Num() && Sums[Place] < Target)
			{
				++Place;
			}
		}
		const int32 NodeIndex = Places[Place];
		const FSLTreeNode& Node = Nodes[NodeIndex];
		const FVector& Before = Nodes[Node.Parent].Place;
		const FVector Axis = (Node.Place - Before).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		const bool bTip = Node.Next == INDEX_NONE && NodeIndex != LastNode;
		LastNode = NodeIndex;
		const FVector Start = bTip ? Node.Place : FMath::Lerp(Before, Node.Place, Dice.Next());
		const FVector Outward = (Start - Middle).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		FVector Direction = bTip ? Axis + RandomDirection() * 0.15 : Spread(Axis, Row.Growth.BranchDeg * Random(0.75, 1.15), GoldenTurnDeg * Index);
		if (!bOnlyTips)
		{
			// Zweige suchen das Licht außen und oben, hängende Arten nicht.
			Direction += Outward * 0.3 + FVector(0.0, 0.0, 0.15 + Row.Growth.SideUpFactor);
		}
		AddTwig(Start, Direction.GetSafeNormal(UE_SMALL_NUMBER, Axis), Row.TwigCm * Random(0.6, 1.15), LimbOfNode[NodeIndex], Shares[NodeIndex], Node.Light01, Outward);
	}
}

void FSLPlantSource::AddTwig(const FVector& Start, const FVector& Direction, double LengthCm, int32 Limb, double BranchShare01, double Light01, const FVector& Outward)
{
	const uint8 Beat = ToByte(Dice.Next());
	const double Tone01 = Dice.Next();
	const double SagRad = FMath::DegreesToRadians(Row.LeafSagDeg);

	const bool bNear = !Row.IsTree() || Start.Z < NearLeafCm;
	const TArray<FSLPlantOrgan>& Organs = bNear ? Leaves : FarLeaves;

	// Ein leichter Bogen, der mit der Länge nach unten zieht.
	constexpr int32 MaxPieceCount = 3;
	const int32 PieceCount = bNear ? MaxPieceCount : 2;
	FVector Places[MaxPieceCount + 1] = { Start };
	FVector Axes[MaxPieceCount + 1] = { Direction };
	for (int32 Piece = 1; Piece <= PieceCount; ++Piece)
	{
		const FVector Pull = RandomDirection() * 0.12 - FVector(0.0, 0.0, 0.35 * FMath::Sin(SagRad));
		Axes[Piece] = (Axes[Piece - 1] + Pull).GetSafeNormal(UE_SMALL_NUMBER, Direction);
		Places[Piece] = Places[Piece - 1] + Axes[Piece] * LengthCm / PieceCount;
	}
	if (LengthCm > 1.0)
	{
		AddStalk(MakeStalk(Row.Wood, Limb, Beat), MakeArrayView(Places, PieceCount + 1), FMath::Clamp(LengthCm * 0.012, TwigTipRadiusCm * 1.5, 1.2), TwigTipRadiusCm, BranchShare01);
	}

	const auto GetPoint = [&Places, PieceCount](double Along01)
	{
		const double At = FMath::Clamp(Along01, 0.0, 1.0) * PieceCount;
		const int32 Piece = FMath::Min(FMath::FloorToInt32(At), PieceCount - 1);
		return FMath::Lerp(Places[Piece], Places[Piece + 1], At - Piece);
	};
	const auto GetAxis = [&Axes, PieceCount](double Along01) { return Axes[FMath::Min(FMath::FloorToInt32(Along01 * PieceCount) + 1, PieceCount)]; };

	FSLOrganPlace Leaf;
	Leaf.Limb = Limb;
	Leaf.Outward = Outward;
	Leaf.Round01 = 0.3;
	const FSLOrganSlots Slots = GetSlots();
	const bool bBunch = Row.LeafForm == ESLLeafForm::Needles;
	const bool bDagger = Row.LeafForm == ESLLeafForm::Dagger;
	const int32 PerKnot = bBunch ? 1 : Row.KnotLeafCount;
	const int32 KnotCount = FMath::Max(FMath::CeilToInt32(static_cast<double>(Row.TwigLeafCount) / PerKnot), 1);
	const double TurnStart = Random(0.0, 360.0);
	for (int32 Knot = 0; Knot < KnotCount; ++Knot)
	{
		const double Along01 = KnotCount == 1 ? 1.0 : FMath::Lerp(bDagger || bBunch ? 0.05 : 0.22, 1.0, static_cast<double>(Knot) / (KnotCount - 1));
		const FVector Axis = GetAxis(Along01);
		for (int32 Number = 0; Number < PerKnot; ++Number)
		{
			const double TurnDeg = TurnStart + Row.KnotTwistDeg * Knot + 360.0 * Number / PerKnot + Random(-12.0, 12.0);
			// Das letzte Blatt setzt den Zweig fort. Bei Yuccas stehen junge Blätter auf und alte hängen.
			const bool bLast = Knot + 1 == KnotCount && Number == 0 && PerKnot == 1;
			const double OpenDeg = bBunch ? 0.0 : bDagger ? FMath::Lerp(125.0, 8.0, FMath::Pow(Along01, 0.8)) * Random(0.9, 1.1) : Row.LeafOpenDeg * (bLast ? 0.3 : Random(0.8, 1.2));
			FVector Way = Spread(Axis, OpenDeg, TurnDeg);
			Way = (Way - FVector(0.0, 0.0, FMath::Sin(SagRad) * Random(0.5, 1.3))).GetSafeNormal(UE_SMALL_NUMBER, Way);
			Leaf.Stalk = GetPoint(Along01);
			Leaf.Direction = Way;
			// Laub dreht seine Oberseite zum Licht.
			Leaf.Up = bDagger ? (Axis - Way * FVector::DotProduct(Axis, Way)).GetSafeNormal(UE_SMALL_NUMBER, Outward)
				: FMath::Lerp((FVector::UpVector + Outward * 0.45).GetSafeNormal(), RandomDirection(), static_cast<double>(Row.LeafMess01)).GetSafeNormal(UE_SMALL_NUMBER, Outward);
			// Schattenblätter sind größer als Sonnenblätter.
			Leaf.LengthCm = Row.LeafCm * Random(0.72, 1.08) * FMath::Lerp(1.12, 0.92, Light01) * (bDagger ? FMath::Lerp(0.75, 1.0, FMath::Sin(UE_DOUBLE_PI * Along01)) : 1.0);
			Leaf.Motion = FColor(ToByte(GetTrunkShare(Leaf.Stalk)), ToByte(BranchShare01), 0, Beat);
			Leaf.Flutter01 = bDagger ? 0.1 : 1.0;
			Leaf.Tone01 = FMath::Clamp(FMath::Lerp(Tone01, Dice.Next(), 0.5), 0.0, 1.0);
			FSLOrganStamp::Add(Mesh, Organs[FMath::FloorToInt32(Dice.Next() * Organs.Num())], Leaf, Slots);
		}
	}

	if (Flowers.IsEmpty() || Dice.Next() >= Row.FlowerShare01 * FMath::Lerp(0.4, 1.0, Light01))
	{
		return;
	}
	for (int32 Number = 0; Number < Row.FlowerCount; ++Number)
	{
		// Eine Blüte sitzt an der Spitze, mehrere bilden einen Strauß oder reihen sich am Zweig.
		const double Along01 = Row.bFlowersHang ? Random(0.3, 1.0) : FMath::Lerp(1.0, Random(0.55, 1.0), Row.FlowerCount > 1 ? 0.7 : 0.0);
		const FVector Axis = GetAxis(Along01);
		const FVector Base = GetPoint(Along01);
		const FVector Way = Row.bFlowersHang ? (RandomDirection() * 0.25 - FVector::UpVector).GetSafeNormal()
			: Spread(Axis, Row.FlowerCount > 1 ? Random(15.0, 80.0) : Random(0.0, 25.0), GoldenTurnDeg * Number + TurnStart);
		FSLOrganPlace Flower = Leaf;
		Flower.LengthCm = Row.FlowerCm * Random(0.85, 1.12);
		const double StalkCm = Row.bFlowersHang ? Random(1.0, 1.8) * Row.FlowerCm : Row.FlowerCount > 1 ? Row.FlowerCm * 0.6 : 0.5;
		const FVector Ends[] = { Base, Base + Way * StalkCm };
		AddStalk(MakeStalk(Row.Leaf, Limb, Beat), Ends, 0.1, 0.08, BranchShare01);
		Flower.Stalk = Ends[1];
		Flower.Direction = Way;
		Flower.Up = RandomDirection();
		Flower.Motion = FColor(ToByte(GetTrunkShare(Base)), ToByte(BranchShare01), 0, Beat);
		Flower.Flutter01 = 0.6;
		Flower.Tone01 = Dice.Next();
		Flower.Round01 = 0.1;
		FSLOrganStamp::Add(Mesh, (bNear ? Flowers : FarFlowers)[Number % Flowers.Num()], Flower, Slots);
	}
}

void FSLPlantSource::AddWoodHulls(TConstArrayView<FSLTreeNode> Nodes)
{
	if (!Row.IsTree())
	{
		const double HalfCm = Row.WidthM * 50.0 * BushHullShare;
		Mesh.AddHull(FBox(FVector(-HalfCm, -HalfCm, -10.0), FVector(HalfCm, HalfCm, FMath::Min(HeightCm, BushHullHeightCm))));
		return;
	}
	for (int32 Root = 0; Root < Nodes.Num(); ++Root)
	{
		if (Nodes[Root].Parent != INDEX_NONE)
		{
			continue;
		}
		TArray<FSLTubePoint> Points;
		for (int32 Index = Root; Index != INDEX_NONE; Index = Nodes[Index].Next)
		{
			Points.Add({ Nodes[Index].Place, Nodes[Index].RadiusCm, 0.0 });
		}
		AddTrunkHulls(Points);
	}
}
