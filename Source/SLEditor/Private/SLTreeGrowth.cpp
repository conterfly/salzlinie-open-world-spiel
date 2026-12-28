#include "SLTreeGrowth.h"

#include "SLPlantNoise.h"

namespace
{
	/** Länger wächst kein Baum, auch wenn er seine Höhe nie erreicht. */
	constexpr int32 MaxYearCount = 60;

	/** Schutz vor Ausreißern in der Tabelle. */
	constexpr int32 MaxNodeCount = 60000;

	/** Längster Jahrestrieb. */
	constexpr int32 MaxShootCount = 5;

	/** Schatten eines Triebs in der eigenen Zelle, je Ebene darunter halb so viel. */
	constexpr double ShadeStep = 0.2;
	constexpr double ShadeFade = 0.5;
	constexpr int32 ShadeDepth = 6;

	/** So alt werden Blätter, danach wirft ein Trieb kaum noch Schatten. */
	constexpr int32 LeafYearCount = 3;

	/** Drehung von Knospe zu Knospe, der Goldene Winkel. */
	constexpr double TwistDeg = 137.508;

	/** Freie Durchfahrt unter Straßenbäumen. */
	constexpr double StreetClearanceCm = 280.0;

	/** Knospe oder das, was aus ihr geworden ist. */
	struct FBud
	{
		FVector Direction = FVector::UpVector;
		/** Erster Trieb daraus, INDEX_NONE solange sie schläft. */
		int32 Child = INDEX_NONE;
		/** Nächste Knospe am selben Trieb. */
		int32 Next = INDEX_NONE;
		bool bLeads = false;
		bool bAlive = true;
		double Light = 0.0;
		double Vigor = 0.0;
	};

	struct FShoot
	{
		FVector Place = FVector::ZeroVector;
		FVector Direction = FVector::UpVector;
		int32 Parent = INDEX_NONE;
		int32 FirstBud = INDEX_NONE;
		int32 Order = 0;
		int32 Year = 0;
		/** Zählt entlang des Asts und dreht die Knospen. */
		int32 Turn = 0;
		int32 Size = 0;
		bool bAlive = true;
		double Light = 0.0;
		double Vigor = 0.0;
	};

	/** Schatten in Würfeln von der Länge eines Triebs. */
	class FShadeGrid
	{
	public:
		FShadeGrid(int32 InHalfWidth, int32 InTall)
			: HalfWidth(InHalfWidth)
			, Width(2 * InHalfWidth + 1)
			, Tall(InTall)
		{
			Cells.SetNumZeroed(Width * Width * Tall);
		}

		void Clear() { FMemory::Memzero(Cells.GetData(), Cells.Num() * sizeof(float)); }

		/** Ein Trieb nimmt allem darunter Licht, je tiefer, desto breiter und schwächer. */
		void AddShade(const FVector& Place, double Strength)
		{
			const FIntVector Cell = ToCell(Place);
			double Shade = Strength;
			for (int32 Down = 0; Down < ShadeDepth; ++Down)
			{
				const int32 Z = Cell.Z - Down;
				if (Z >= 0 && Z < Tall)
				{
					for (int32 Y = FMath::Max(Cell.Y - Down, 0); Y <= FMath::Min(Cell.Y + Down, Width - 1); ++Y)
					{
						for (int32 X = FMath::Max(Cell.X - Down, 0); X <= FMath::Min(Cell.X + Down, Width - 1); ++X)
						{
							Cells[GetIndex(X, Y, Z)] += static_cast<float>(Shade);
						}
					}
				}
				Shade *= ShadeFade;
			}
		}

		double GetShade(const FVector& Place) const
		{
			const FIntVector Cell = ToCell(Place);
			const bool bInside = Cell.X >= 0 && Cell.Y >= 0 && Cell.Z >= 0 && Cell.X < Width && Cell.Y < Width && Cell.Z < Tall;
			return bInside ? Cells[GetIndex(Cell.X, Cell.Y, Cell.Z)] : 0.0;
		}

		/** Richtung, in der es am schnellsten heller wird, Länge höchstens 1. */
		FVector GetLightWay(const FVector& Place, TFunctionRef<double(const FVector&)> Surroundings) const
		{
			FVector Way = FVector::ZeroVector;
			for (int32 Z = -1; Z <= 1; ++Z)
			{
				for (int32 Y = -1; Y <= 1; ++Y)
				{
					for (int32 X = -1; X <= 1; ++X)
					{
						const FVector Step(X, Y, Z);
						const FVector There = Place + Step * 1.5;
						Way -= Step.GetSafeNormal() * FMath::Min(GetShade(There) + Surroundings(There), 2.0);
					}
				}
			}
			return Way.GetClampedToMaxSize(1.0);
		}

	private:
		int32 GetIndex(int32 X, int32 Y, int32 Z) const { return (Z * Width + Y) * Width + X; }

		FIntVector ToCell(const FVector& Place) const
		{
			return FIntVector(FMath::FloorToInt32(Place.X + 0.5) + HalfWidth, FMath::FloorToInt32(Place.Y + 0.5) + HalfWidth, FMath::FloorToInt32(Place.Z));
		}

		int32 HalfWidth;
		int32 Width;
		int32 Tall;
		TArray<float> Cells;
	};

	class FGrowth
	{
	public:
		FGrowth(const FSLGrowthRules& InRules, ESLPlantHabit InHabit, int32 Seed)
			: Rules(InRules)
			, Habit(InHabit)
			, Dice(Seed, static_cast<int32>(InHabit), 1542)
			, Grid(FMath::Max(InRules.TallCount, 20), InRules.TallCount + 12)
		{
			// Die Nachbarn stehen verschieden weit weg. Nach der Lücke streckt sich die Krone.
			for (double& GapWidth : GapWidths)
			{
				GapWidth = Rules.TallCount * Random(0.13, 0.32);
			}
			LeanYawDeg = Random(0.0, 360.0);
		}

		TArray<FSLTreeNode> Run(double HeightCm, double TrunkCm);

	private:
		double Random(double Min, double Max) { return FMath::Lerp(Min, Max, Dice.Next()); }
		FVector RandomDirection() { return FVector(Random(-1.0, 1.0), Random(-1.0, 1.0), Random(-1.0, 1.0)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector); }

		void Plant();

		/** Hängt eine Knospe an einen Trieb. */
		void AddBud(int32 Shoot, const FVector& Direction, bool bLeads);

		/** Neuer Trieb mit Spitzenknospe und Seitenknospen. bLastOfYear: dort sitzt bei Kiefern der Quirl. */
		int32 AddShoot(int32 Parent, const FVector& Direction, double Length, int32 Order, int32 Turn, bool bLastOfYear);

		/** Schatten der Nachbarbäume. */
		double GetNeighborShade(const FVector& Place) const;

		void GrowYear();
		void SpreadLight();
		void SpreadVigor();
		void ShedBranches();
		void Kill(int32 Shoot);
		void Sprout(int32 Owner, int32 BudIndex);
		double GetTop() const;

		TArray<FSLTreeNode> Harvest(double HeightCm, double TrunkCm) const;
		static void Smooth(TArray<FSLTreeNode>& Nodes);
		static void Thicken(TArray<FSLTreeNode>& Nodes, double TrunkCm, double TipCm);
		/** Macht den Stamm bis zu dieser Höhe frei. */
		static void LiftCrown(TArray<FSLTreeNode>& Nodes, double ClearanceCm);
		/** Nimmt lange kahle Ruten aus der Krone. Im Freien brechen sie von selbst ab. */
		static void Prune(TArray<FSLTreeNode>& Nodes);
		static void Keep(TArray<FSLTreeNode>& Nodes, TConstArrayView<bool> Kept);
		/** Zählt nach dem Schneiden neu, welcher Trieb einen Ast fortsetzt. */
		static void Reorder(TArray<FSLTreeNode>& Nodes);
		/** Größe jedes Teilbaums und sein stärkster Trieb. */
		static void Measure(TConstArrayView<FSLTreeNode> Nodes, TArray<int32>& OutSizes, TArray<int32>& OutHeaviest);
		/** Kürzt den jüngsten Trieb der Spitze, an ihm sitzt noch kein Laub. */
		void TrimLeaders();

		const FSLGrowthRules& Rules;
		ESLPlantHabit Habit;
		FSLPlantDice Dice;
		FShadeGrid Grid;
		TArray<FShoot> Shoots;
		TArray<FBud> Buds;
		TArray<int32> Roots;
		double GapWidths[8] = {};
		double LeanYawDeg = 0.0;
		double Lead01 = 0.5;
		/** Freier Stamm in Trieben. */
		double BareTall = 0.0;
		int32 Year = 0;
	};

	void FGrowth::AddBud(int32 Shoot, const FVector& Direction, bool bLeads)
	{
		FBud& Bud = Buds.AddDefaulted_GetRef();
		Bud.Direction = Direction;
		Bud.bLeads = bLeads;
		Bud.Next = Shoots[Shoot].FirstBud;
		Shoots[Shoot].FirstBud = Buds.Num() - 1;
	}

	int32 FGrowth::AddShoot(int32 Parent, const FVector& Direction, double Length, int32 Order, int32 Turn, bool bLastOfYear)
	{
		const int32 Index = Shoots.Num();
		FShoot& Shoot = Shoots.AddDefaulted_GetRef();
		Shoot.Place = Shoots[Parent].Place + Direction * Length;
		Shoot.Direction = Direction;
		Shoot.Parent = Parent;
		Shoot.Order = Order;
		Shoot.Year = Year;
		Shoot.Turn = Turn;

		// Unten bleibt der Stamm frei. Die Kraft geht von Anfang an in die Krone, statt später abgesägt zu werden.
		const bool bBare = Shoot.Place.Z < BareTall;
		const bool bWhorls = Rules.BudCount >= 3;
		if (!bBare && (!bWhorls || bLastOfYear))
		{
			FVector Side;
			FVector Up;
			Direction.FindBestAxisVectors(Side, Up);
			for (int32 Number = 0; Number < Rules.BudCount; ++Number)
			{
				const double AngleRad = FMath::DegreesToRadians(TwistDeg * Turn + 360.0 * Number / Rules.BudCount + Random(-15.0, 15.0));
				const double OpenRad = FMath::DegreesToRadians(Rules.BranchDeg * Random(0.8, 1.2));
				const FVector Out = Side * FMath::Cos(AngleRad) + Up * FMath::Sin(AngleRad);
				AddBud(Index, Direction * FMath::Cos(OpenRad) + Out * FMath::Sin(OpenRad), /*bLeads*/ false);
			}
		}
		if (bLastOfYear)
		{
			AddBud(Index, Direction, /*bLeads*/ true);
		}
		return Index;
	}

	void FGrowth::Plant()
	{
		for (int32 Stem = 0; Stem < Rules.StemCount; ++Stem)
		{
			const int32 Root = Shoots.Num();
			Shoots.AddDefaulted();
			Roots.Add(Root);
			const double YawRad = FMath::DegreesToRadians(TwistDeg * Stem + LeanYawDeg);
			const double LeanRad = FMath::DegreesToRadians(Rules.StemCount > 1 ? Rules.StemDeg * FMath::Sqrt((Stem + 0.3) / Rules.StemCount) * Random(0.7, 1.2) : Random(0.0, 4.0));
			const FVector Out(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0);
			// Mehrere Stämme stehen nicht im selben Punkt.
			Shoots[Root].Place = Rules.StemCount > 1 ? Out * FMath::Sqrt(static_cast<double>(Stem)) * 0.25 : FVector::ZeroVector;
			AddBud(Root, Out * FMath::Sin(LeanRad) + FVector(0.0, 0.0, FMath::Cos(LeanRad)), /*bLeads*/ true);
		}
	}

	double FGrowth::GetNeighborShade(const FVector& Place) const
	{
		if (Habit != ESLPlantHabit::Forest)
		{
			return 0.0;
		}
		const double Position = (FMath::Atan2(Place.Y, Place.X) / UE_DOUBLE_TWO_PI + 1.0) * 8.0;
		const int32 Sector = FMath::FloorToInt32(Position);
		const double GapWidth = FMath::Lerp(GapWidths[Sector % 8], GapWidths[(Sector + 1) % 8], FMath::SmoothStep(0.0, 1.0, Position - Sector));
		// Die Nachbarn sind gleich alt und wachsen mit. Ganz oben ist es für alle hell.
		const double CanopyTop = GetTop();
		const double Depth01 = FMath::Clamp((CanopyTop - Place.Z) / FMath::Max(0.45 * CanopyTop, 4.0), 0.0, 1.0);
		const double Aside01 = FMath::SmoothStep(GapWidth * 0.6, GapWidth * 1.3, Place.Size2D());
		// Tief unten ist es auch in der Mitte dunkel.
		return Depth01 * (0.35 * Depth01 + 0.9 * Aside01);
	}

	double FGrowth::GetTop() const
	{
		double Top = 0.0;
		for (const FShoot& Shoot : Shoots)
		{
			Top = Shoot.bAlive ? FMath::Max(Top, Shoot.Place.Z) : Top;
		}
		return Top;
	}

	void FGrowth::SpreadLight()
	{
		Grid.Clear();
		for (const FShoot& Shoot : Shoots)
		{
			if (Shoot.bAlive)
			{
				Grid.AddShade(Shoot.Place, Year - Shoot.Year <= LeafYearCount ? ShadeStep : ShadeStep * 0.15);
			}
		}
		// Von den Spitzen zur Wurzel: Jeder Ast sammelt das Licht seiner Knospen.
		for (int32 Index = Shoots.Num() - 1; Index >= 0; --Index)
		{
			FShoot& Shoot = Shoots[Index];
			if (!Shoot.bAlive)
			{
				continue;
			}
			const double Bright = FMath::Clamp(1.0 + ShadeStep - Grid.GetShade(Shoot.Place) - GetNeighborShade(Shoot.Place), 0.0, 1.0);
			Shoot.Light = 0.0;
			Shoot.Size = 1;
			for (int32 Index2 = Shoot.FirstBud; Index2 != INDEX_NONE; Index2 = Buds[Index2].Next)
			{
				FBud& Bud = Buds[Index2];
				if (!Bud.bAlive)
				{
					continue;
				}
				Bud.Light = Bud.Child != INDEX_NONE ? Shoots[Bud.Child].Light : Bright;
				Shoot.Light += Bud.Light;
				Shoot.Size += Bud.Child != INDEX_NONE ? Shoots[Bud.Child].Size : 0;
			}
		}
	}

	void FGrowth::SpreadVigor()
	{
		for (const int32 Root : Roots)
		{
			Shoots[Root].Vigor = Rules.VigorFactor * Shoots[Root].Light;
		}
		// Von der Wurzel zu den Spitzen: Die Spitze bekommt mehr, wenn sie das Licht auch nutzen kann.
		for (FShoot& Shoot : Shoots)
		{
			if (!Shoot.bAlive)
			{
				continue;
			}
			double LeadLight = 0.0;
			double SideLight = 0.0;
			for (int32 Index = Shoot.FirstBud; Index != INDEX_NONE; Index = Buds[Index].Next)
			{
				const FBud& Bud = Buds[Index];
				(Bud.bLeads ? LeadLight : SideLight) += Bud.bAlive ? Bud.Light : 0.0;
			}
			const double Total = Lead01 * LeadLight + (1.0 - Lead01) * SideLight;
			for (int32 Index = Shoot.FirstBud; Index != INDEX_NONE; Index = Buds[Index].Next)
			{
				FBud& Bud = Buds[Index];
				Bud.Vigor = Bud.bAlive && Total > 0.0 ? Shoot.Vigor * (Bud.bLeads ? Lead01 : 1.0 - Lead01) * Bud.Light / Total : 0.0;
				if (Bud.Child != INDEX_NONE)
				{
					Shoots[Bud.Child].Vigor = Bud.Vigor;
				}
			}
		}
	}

	void FGrowth::Kill(int32 Shoot)
	{
		TArray<int32> Open = { Shoot };
		while (!Open.IsEmpty())
		{
			FShoot& Dead = Shoots[Open.Pop()];
			Dead.bAlive = false;
			for (int32 Index = Dead.FirstBud; Index != INDEX_NONE; Index = Buds[Index].Next)
			{
				Buds[Index].bAlive = false;
				if (Buds[Index].Child != INDEX_NONE)
				{
					Open.Add(Buds[Index].Child);
				}
			}
		}
	}

	void FGrowth::ShedBranches()
	{
		for (int32 Index = 0; Index < Shoots.Num(); ++Index)
		{
			if (!Shoots[Index].bAlive)
			{
				continue;
			}
			for (int32 BudIndex = Shoots[Index].FirstBud; BudIndex != INDEX_NONE; BudIndex = Buds[BudIndex].Next)
			{
				FBud& Bud = Buds[BudIndex];
				if (!Bud.bAlive || Bud.bLeads || Bud.Child == INDEX_NONE)
				{
					continue;
				}
				const FShoot& Branch = Shoots[Bud.Child];
				if (Year - Branch.Year > LeafYearCount && Branch.Light / Branch.Size < Rules.ShedLevel01)
				{
					Kill(Bud.Child);
					Bud.bAlive = false;
				}
			}
		}
	}

	void FGrowth::Sprout(int32 Owner, int32 BudIndex)
	{
		const FBud Bud = Buds[BudIndex];
		const int32 ShootCount = FMath::Min(FMath::FloorToInt32(Bud.Vigor), MaxShootCount);
		const double Length = FMath::Min(Bud.Vigor / ShootCount, 1.4);
		const int32 Order = Shoots[Owner].Order + (Bud.bLeads ? 0 : 1);
		const double UpPull = Order == 0 ? Rules.StemUpFactor : Rules.SideUpFactor;
		FVector Direction = Bud.Direction;
		int32 Last = Owner;
		int32 First = INDEX_NONE;
		for (int32 Number = 0; Number < ShootCount; ++Number)
		{
			const FVector LightWay = Grid.GetLightWay(Shoots[Last].Place, [this](const FVector& Place) { return GetNeighborShade(Place); });
			const double Gnarl = FMath::Tan(FMath::DegreesToRadians(Rules.GnarlDeg)) * (Shoots[Last].Place.Z < BareTall ? 0.5 : 1.0);
			Direction = (Direction + LightWay * Rules.LightPullFactor + FVector(0.0, 0.0, UpPull) + RandomDirection() * Gnarl).GetSafeNormal(UE_SMALL_NUMBER, Direction);
			// Nichts wächst in den Boden.
			if (Shoots[Last].Place.Z + Direction.Z * Length < 0.3)
			{
				Direction.Z = FMath::Max(Direction.Z, 0.15);
				Direction.Normalize();
			}
			const int32 Turn = Bud.bLeads || Number > 0 ? Shoots[Last].Turn + 1 : FMath::FloorToInt32(Dice.Next() * 97.0);
			Last = AddShoot(Last, Direction, Length, Order, Turn, Number + 1 == ShootCount);
			if (Number > 0)
			{
				// Der vorige Trieb setzt sich fort, seine Spitze ist damit vergeben.
				AddBud(Shoots[Last].Parent, Direction, /*bLeads*/ true);
				Buds.Last().Child = Last;
			}
			First = Number == 0 ? Last : First;
		}
		Buds[BudIndex].Child = First;
	}

	void FGrowth::GrowYear()
	{
		++Year;
		const double Age01 = FMath::Clamp(GetTop() / Rules.TallCount, 0.0, 1.0);
		Lead01 = FMath::Lerp(static_cast<double>(Rules.Lead01), static_cast<double>(Rules.OldLead01), FMath::SmoothStep(0.3, 0.9, Age01));
		SpreadLight();
		SpreadVigor();
		const int32 OldCount = Shoots.Num();
		for (int32 Index = 0; Index < OldCount && Shoots.Num() < MaxNodeCount; ++Index)
		{
			if (!Shoots[Index].bAlive)
			{
				continue;
			}
			// Neue Knospen stehen vorn in der Liste, deshalb die nächste vorher merken.
			for (int32 BudIndex = Shoots[Index].FirstBud, Next = INDEX_NONE; BudIndex != INDEX_NONE; BudIndex = Next)
			{
				Next = Buds[BudIndex].Next;
				if (Buds[BudIndex].bAlive && Buds[BudIndex].Child == INDEX_NONE && Buds[BudIndex].Vigor >= 1.0)
				{
					Sprout(Index, BudIndex);
				}
			}
		}
		SpreadLight();
		ShedBranches();
	}

	TArray<FSLTreeNode> FGrowth::Run(double HeightCm, double TrunkCm)
	{
		const double ClearanceCm = FMath::Max(Habit == ESLPlantHabit::Street ? StreetClearanceCm : 0.0, Rules.BareM * 100.0);
		BareTall = ClearanceCm / FMath::Max(HeightCm, 1.0) * Rules.TallCount;
		Plant();
		while (Year < MaxYearCount && GetTop() < Rules.TallCount && Shoots.Num() < MaxNodeCount)
		{
			GrowYear();
		}
		TrimLeaders();
		TArray<FSLTreeNode> Nodes = Harvest(HeightCm, TrunkCm);
		Prune(Nodes);
		if (ClearanceCm > 0.0)
		{
			LiftCrown(Nodes, ClearanceCm);
		}
		Thicken(Nodes, TrunkCm, Rules.TipCm);
		return Nodes;
	}

	TArray<FSLTreeNode> FGrowth::Harvest(double HeightCm, double TrunkCm) const
	{
		TArray<FSLTreeNode> Nodes;
		TArray<int32> NewIndices;
		NewIndices.Init(INDEX_NONE, Shoots.Num());
		const double Scale = HeightCm / FMath::Max(GetTop(), 1.0);
		for (int32 Index = 0; Index < Shoots.Num(); ++Index)
		{
			const FShoot& Shoot = Shoots[Index];
			if (!Shoot.bAlive)
			{
				continue;
			}
			NewIndices[Index] = Nodes.Num();
			FSLTreeNode& Node = Nodes.AddDefaulted_GetRef();
			Node.Place = Shoot.Place * Scale;
			Node.Parent = Shoot.Parent == INDEX_NONE ? INDEX_NONE : NewIndices[Shoot.Parent];
			Node.Order = Shoot.Order;
			Node.Age = Year - Shoot.Year;
			Node.Light01 = FMath::Clamp(1.0 + ShadeStep - Grid.GetShade(Shoot.Place) - GetNeighborShade(Shoot.Place), 0.0, 1.0);
		}
		for (int32 Index = 0; Index < Nodes.Num(); ++Index)
		{
			const int32 Parent = Nodes[Index].Parent;
			if (Parent != INDEX_NONE && Nodes[Parent].Order == Nodes[Index].Order)
			{
				Nodes[Parent].Next = Index;
			}
		}
		Smooth(Nodes);
		return Nodes;
	}

	void FGrowth::TrimLeaders()
	{
		constexpr int32 BareCount = 2;
		for (int32 Index = 0; Index < Shoots.Num(); ++Index)
		{
			int32 Length = 0;
			for (int32 Below = Index; Below != INDEX_NONE && Shoots[Below].Year == Year; Below = Shoots[Below].Parent)
			{
				++Length;
			}
			if (Shoots[Index].bAlive && Shoots[Index].Order == 0 && Length > BareCount && Year > LeafYearCount)
			{
				Kill(Index);
			}
		}
	}

	void FGrowth::Measure(TConstArrayView<FSLTreeNode> Nodes, TArray<int32>& OutSizes, TArray<int32>& OutHeaviest)
	{
		OutSizes.Init(1, Nodes.Num());
		OutHeaviest.Init(INDEX_NONE, Nodes.Num());
		for (int32 Index = Nodes.Num() - 1; Index >= 0; --Index)
		{
			const int32 Parent = Nodes[Index].Parent;
			if (Parent != INDEX_NONE)
			{
				OutSizes[Parent] += OutSizes[Index];
				OutHeaviest[Parent] = OutHeaviest[Parent] == INDEX_NONE || OutSizes[Index] > OutSizes[OutHeaviest[Parent]] ? Index : OutHeaviest[Parent];
			}
		}
	}

	void FGrowth::Reorder(TArray<FSLTreeNode>& Nodes)
	{
		for (int32 Index = 0; Index < Nodes.Num(); ++Index)
		{
			const int32 Parent = Nodes[Index].Parent;
			Nodes[Index].Order = Parent == INDEX_NONE ? 0 : Nodes[Parent].Order + (Nodes[Parent].Next == Index ? 0 : 1);
		}
	}

	void FGrowth::Prune(TArray<FSLTreeNode>& Nodes)
	{
		// So viele Triebe ohne Seitenzweig fallen als kahle Rute auf, wenn der Ast daneben viel stärker ist.
		constexpr int32 WhipCount = 5;
		constexpr int32 WeakFactor = 15;
		TArray<int32> Sizes;
		TArray<int32> Heaviest;
		Measure(Nodes, Sizes, Heaviest);
		// Triebe bis zur ersten Gabel
		TArray<int32> BareCounts;
		BareCounts.Init(1, Nodes.Num());
		for (int32 Index = Nodes.Num() - 1; Index >= 0; --Index)
		{
			const int32 Only = Heaviest[Index];
			if (Only != INDEX_NONE && Sizes[Index] == Sizes[Only] + 1)
			{
				BareCounts[Index] = BareCounts[Only] + 1;
			}
		}
		TArray<bool> Kept;
		Kept.Init(true, Nodes.Num());
		for (int32 Index = 0; Index < Nodes.Num(); ++Index)
		{
			const int32 Parent = Nodes[Index].Parent;
			if (Parent == INDEX_NONE)
			{
				continue;
			}
			const bool bWhip = Heaviest[Parent] != Index && BareCounts[Index] >= WhipCount && Sizes[Index] * WeakFactor < Sizes[Heaviest[Parent]];
			Kept[Index] = Kept[Parent] && !bWhip;
			if (bWhip && Nodes[Parent].Next == Index)
			{
				// Der stärkste Seitentrieb wird zur neuen Spitze.
				Nodes[Parent].Next = Heaviest[Parent];
			}
		}
		Keep(Nodes, Kept);
		Reorder(Nodes);
	}

	void FGrowth::Smooth(TArray<FSLTreeNode>& Nodes)
	{
		// Holz gleicht Knicke mit den Jahren aus. Spitzen und Abzweige bleiben, wo sie sind.
		constexpr int32 PassCount = 3;
		TArray<FVector> Shifts;
		for (int32 Pass = 0; Pass < PassCount; ++Pass)
		{
			Shifts.Init(FVector::ZeroVector, Nodes.Num());
			for (int32 Index = 0; Index < Nodes.Num(); ++Index)
			{
				const FSLTreeNode& Node = Nodes[Index];
				const bool bMiddle = Node.Parent != INDEX_NONE && Node.Next != INDEX_NONE;
				Shifts[Index] = bMiddle ? ((Nodes[Node.Parent].Place + Nodes[Node.Next].Place) / 2.0 - Node.Place) * 0.5 : FVector::ZeroVector;
			}
			for (int32 Index = 0; Index < Nodes.Num(); ++Index)
			{
				Nodes[Index].Place += Shifts[Index];
			}
		}
	}

	void FGrowth::Thicken(TArray<FSLTreeNode>& Nodes, double TrunkCm, double TipCm)
	{
		// Jede Spitze braucht ihre eigene Wasserleitung bis zur Wurzel. Ein Ast ist so dick wie alle Leitungen darin.
		TArray<double> Pipes;
		Pipes.Init(0.0, Nodes.Num());
		double RootPipes = 0.0;
		for (int32 Index = Nodes.Num() - 1; Index >= 0; --Index)
		{
			// Auch das Holz selbst zählt ein wenig, sonst wären lange Äste ohne Seitenzweige überall gleich dick.
			Pipes[Index] += Pipes[Index] > 0.0 ? 0.12 : 1.0;
			if (Nodes[Index].Parent != INDEX_NONE)
			{
				Pipes[Nodes[Index].Parent] += Pipes[Index];
			}
			else
			{
				RootPipes = FMath::Max(RootPipes, Pipes[Index]);
			}
		}
		// Der Exponent verbindet die feinste Spitze mit dem gemessenen Stamm.
		const double TipRadiusCm = TipCm / 2.0;
		const double TrunkRadiusCm = FMath::Max(TrunkCm / 2.0, TipRadiusCm * 2.0);
		const double Exponent = FMath::Loge(TrunkRadiusCm / TipRadiusCm) / FMath::Max(FMath::Loge(RootPipes), 1.0);
		for (int32 Index = 0; Index < Nodes.Num(); ++Index)
		{
			Nodes[Index].RadiusCm = TipRadiusCm * FMath::Pow(Pipes[Index], Exponent);
		}
	}

	void FGrowth::Keep(TArray<FSLTreeNode>& Nodes, TConstArrayView<bool> Kept)
	{
		TArray<FSLTreeNode> Result;
		TArray<int32> NewIndices;
		NewIndices.Init(INDEX_NONE, Nodes.Num());
		for (int32 Index = 0; Index < Nodes.Num(); ++Index)
		{
			if (Kept[Index])
			{
				NewIndices[Index] = Result.Add(Nodes[Index]);
			}
		}
		for (FSLTreeNode& Node : Result)
		{
			Node.Parent = Node.Parent == INDEX_NONE ? INDEX_NONE : NewIndices[Node.Parent];
			Node.Next = Node.Next == INDEX_NONE ? INDEX_NONE : NewIndices[Node.Next];
		}
		Nodes = MoveTemp(Result);
	}

	void FGrowth::LiftCrown(TArray<FSLTreeNode>& Nodes, double ClearanceCm)
	{
		TArray<int32> Sizes;
		TArray<int32> Heaviest;
		Measure(Nodes, Sizes, Heaviest);
		// Unten bleibt an jeder Gabel nur der stärkste Trieb stehen, er wird zum Stamm. In der Stadt fällt der Rest der
		// Säge zum Opfer, draußen fressen ihn Tiere ab. Was von oben zu tief hängt, geht den gleichen Weg.
		TArray<bool> Kept;
		TArray<bool> Trunk;
		Kept.Init(true, Nodes.Num());
		Trunk.Init(true, Nodes.Num());
		for (int32 Index = 0; Index < Nodes.Num(); ++Index)
		{
			const int32 Parent = Nodes[Index].Parent;
			if (Parent == INDEX_NONE)
			{
				continue;
			}
			const bool bLowFork = Trunk[Parent] && Nodes[Parent].Place.Z < ClearanceCm;
			Trunk[Index] = bLowFork && Heaviest[Parent] == Index;
			Kept[Index] = Trunk[Index] || (Kept[Parent] && !bLowFork && Nodes[Index].Place.Z > ClearanceCm);
			if (Trunk[Index])
			{
				Nodes[Parent].Next = Index;
			}
		}
		Keep(Nodes, Kept);
		Reorder(Nodes);
	}
}

TArray<FSLTreeNode> FSLTreeGrowth::Grow(const FSLGrowthRules& Rules, ESLPlantHabit Habit, int32 Seed, double HeightCm, double TrunkCm)
{
	return FGrowth(Rules, Habit, Seed).Run(HeightCm, TrunkCm);
}
