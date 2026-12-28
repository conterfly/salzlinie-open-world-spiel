#include "SLPlantShapes.h"

#include "Misc/Crc.h"
#include "SLMeshShape.h"
#include "SLPlantNoise.h"
#include "SLPlantShapeTable.h"

const FName FSLPlantShapes::PitFrameSlot(TEXT("PitFrame"));
const FName FSLPlantShapes::PitSoilSlot(TEXT("PitSoil"));

namespace
{
	constexpr int32 TrunkCornerCount = 8;
	constexpr int32 TrunkPieceCount = 4;
	constexpr int32 BranchCornerCount = 4;

	/** So tief steckt ein Stamm im Boden, damit er am Hang nicht schwebt. */
	constexpr double BuriedCm = 40.0;

	/** Höhe der Büsche, bis zu der sie ein Auto bremsen. */
	constexpr double BushHullHeightCm = 120.0;

	/** Der Umfang eines Buschs ist locker, erst weiter innen bremst er. */
	constexpr double BushHullShare = 0.7;

	/** Ast oder Trieb, an dem Blätter hängen. */
	struct FBranch
	{
		FVector Start = FVector::ZeroVector;
		FVector End = FVector::ZeroVector;
		uint8 Beat = 0;
	};

	/** Baut eine Pflanze. Der Zufall hängt nur am Namen, jede Ausführung liefert dieselbe Form. */
	class FGrower
	{
	public:
		explicit FGrower(const FSLPlantShapeRow& InRow)
			: Row(InRow)
			, HeightCm(InRow.HeightM * 100.0)
			, HalfWidthCm(InRow.WidthM * 50.0)
			, Dice(static_cast<int32>(FCrc::StrCrc32(*InRow.Name.ToString())), 0, 1541)
		{
		}

		FSLMeshShape Grow();

	private:
		double Random(double Min, double Max) { return FMath::Lerp(Min, Max, Dice.Next()); }
		FVector RandomDirection() { return FVector(Random(-1.0, 1.0), Random(-1.0, 1.0), Random(-1.0, 1.0)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector); }

		static uint8 ToShare(double Value01) { return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value01, 0.0, 1.0) * 255.0)); }

		/** Ein Stamm biegt sich unten kaum und oben am meisten, wie ein eingespannter Stab. */
		double GetTrunkShare(const FVector& Point) const { return FMath::Square(FMath::Clamp(Point.Z / HeightCm, 0.0, 1.0)); }

		/** Färbt alles Folgende als Stamm. */
		void PaintTrunk();

		/** Färbt nach dem Abstand vom Anfang des Asts, bei Blättern zusätzlich nach dem Abstand vom Stiel. */
		void PaintBranch(const FBranch& Branch);
		void PaintLeaf(double BranchShare01, uint8 Beat, const FVector& Stalk, double LengthCm);

		/** Verjüngter Stab mit rundem Querschnitt. */
		void AddRod(const FVector& Start, const FVector& End, double StartRadiusCm, double EndRadiusCm, int32 CornerCount, FName Slot);
		void AddTrunk(double TopCm);

		/** Gefaltetes Blatt aus vier Flächen: unten der Stiel, oben die Spitze. */
		void AddLeaf(const FVector& Stalk, const FVector& Direction, double LengthCm, double WidthCm, FName Slot);

		void AddLeaves(TConstArrayView<FBranch> Branches, double SpreadCm);
		FName PickSlot() { return Dice.Next() < Row.FlowerShare01 ? Row.Flower : Row.Leaf; }

		void GrowBroadleaf();
		void GrowConifer();
		void GrowPalm();
		void GrowBush();
		void GrowBlades();
		void GrowMat();

		/** Säule um den Stamm. */
		void AddTrunkHull(double TopCm);

		const FSLPlantShapeRow& Row;
		double HeightCm;
		double HalfWidthCm;
		FSLPlantDice Dice;
		FSLMeshShape Shape;
	};

	void FGrower::PaintTrunk()
	{
		Shape.Painter = [this](const FVector& Point) { return FColor(ToShare(GetTrunkShare(Point)), 0, 0, 0); };
	}

	void FGrower::PaintBranch(const FBranch& Branch)
	{
		Shape.Painter = [this, Branch](const FVector& Point)
		{
			const double Share01 = FVector::Dist(Point, Branch.Start) / FMath::Max(FVector::Dist(Branch.End, Branch.Start), 1.0);
			return FColor(ToShare(GetTrunkShare(Point)), ToShare(FMath::Square(FMath::Min(Share01, 1.0))), 0, Branch.Beat);
		};
	}

	void FGrower::PaintLeaf(double BranchShare01, uint8 Beat, const FVector& Stalk, double LengthCm)
	{
		// Das ganze Blatt wandert mit der Stelle, an der es hängt, sonst risse es ab.
		const uint8 Trunk = ToShare(GetTrunkShare(Stalk));
		const uint8 Branch = ToShare(FMath::Square(BranchShare01));
		Shape.Painter = [Trunk, Branch, Beat, Stalk, LengthCm](const FVector& Point)
		{
			return FColor(Trunk, Branch, ToShare(FVector::Dist(Point, Stalk) / LengthCm), Beat);
		};
	}

	void FGrower::AddRod(const FVector& Start, const FVector& End, double StartRadiusCm, double EndRadiusCm, int32 CornerCount, FName Slot)
	{
		const FVector Axis = (End - Start).GetSafeNormal();
		FVector Side;
		FVector Up;
		Axis.FindBestAxisVectors(Side, Up);
		TArray<FVector> StartRing;
		TArray<FVector> EndRing;
		for (int32 Corner = 0; Corner < CornerCount; ++Corner)
		{
			const double AngleRad = UE_DOUBLE_TWO_PI * Corner / CornerCount;
			const FVector Out = Side * FMath::Cos(AngleRad) + Up * FMath::Sin(AngleRad);
			StartRing.Add(Start + Out * StartRadiusCm);
			EndRing.Add(End + Out * EndRadiusCm);
		}
		Shape.AddLoft(StartRing, EndRing, Slot);
	}

	void FGrower::AddTrunk(double TopCm)
	{
		PaintTrunk();
		// Unten etwas dicker als in Brusthöhe, oben ein Drittel.
		const auto GetRing = [this, TopCm](int32 Step)
		{
			const double Share01 = static_cast<double>(Step) / TrunkPieceCount;
			const double RadiusCm = Row.TrunkCm / 2.0 * FMath::Lerp(1.15, 0.35, Share01);
			const double Z = FMath::Lerp(-BuriedCm, TopCm, Share01);
			TArray<FVector> Ring;
			for (int32 Corner = 0; Corner < TrunkCornerCount; ++Corner)
			{
				const double AngleRad = UE_DOUBLE_TWO_PI * Corner / TrunkCornerCount;
				Ring.Add(FVector(RadiusCm * FMath::Cos(AngleRad), RadiusCm * FMath::Sin(AngleRad), Z));
			}
			return Ring;
		};
		for (int32 Step = 0; Step < TrunkPieceCount; ++Step)
		{
			Shape.AddLoft(GetRing(Step), GetRing(Step + 1), Row.Wood, Step == 0 ? Row.Wood : NAME_None, Step + 1 == TrunkPieceCount ? Row.Wood : NAME_None);
		}
	}

	void FGrower::AddTrunkHull(double TopCm)
	{
		TArray<FVector>& Hull = Shape.Hulls.AddDefaulted_GetRef();
		for (const double Z : { -BuriedCm, TopCm })
		{
			for (int32 Corner = 0; Corner < TrunkCornerCount; ++Corner)
			{
				const double AngleRad = UE_DOUBLE_TWO_PI * Corner / TrunkCornerCount;
				Hull.Add(FVector(Row.TrunkCm / 2.0 * FMath::Cos(AngleRad), Row.TrunkCm / 2.0 * FMath::Sin(AngleRad), Z));
			}
		}
	}

	void FGrower::AddLeaf(const FVector& Stalk, const FVector& Direction, double LengthCm, double WidthCm, FName Slot)
	{
		FVector Side = FVector::CrossProduct(Direction, FVector::UpVector).GetSafeNormal();
		if (Side.IsZero())
		{
			Side = FVector::RightVector;
		}
		// Die Seiten hängen etwas durch. Das gibt dem Blatt Volumen, ohne dass es dick wirkt.
		const FVector Fold = FVector::CrossProduct(Side, Direction).GetSafeNormal() * WidthCm * 0.25;
		const FVector Tip = Stalk + Direction * LengthCm;
		const FVector Middle = Stalk + Direction * LengthCm * 0.45;
		const FVector Left = Middle - Side * WidthCm / 2.0 - Fold;
		const FVector Right = Middle + Side * WidthCm / 2.0 - Fold;
		const FVector Center = (Stalk + Tip + Left + Right) / 4.0;
		const auto AddSide = [&](const FVector& A, const FVector& B, const FVector& C) { Shape.AddFace({ A, B, C }, (A + B + C) / 3.0 - Center, Slot); };
		AddSide(Stalk, Left, Tip);
		AddSide(Stalk, Tip, Right);
		AddSide(Stalk, Right, Left);
		AddSide(Tip, Left, Right);
	}

	void FGrower::AddLeaves(TConstArrayView<FBranch> Branches, double SpreadCm)
	{
		for (int32 Index = 0; Index < Row.LeafCount; ++Index)
		{
			const FBranch& Branch = Branches[Index % Branches.Num()];
			const double Along01 = FMath::Sqrt(Random(0.1, 1.0));
			FVector Stalk = FMath::Lerp(Branch.Start, Branch.End, Along01) + RandomDirection() * SpreadCm * Random(0.0, 1.0);
			Stalk.Z = FMath::Clamp(Stalk.Z, 0.1 * HeightCm, HeightCm - 0.5 * Row.LeafCm);
			const FVector Out = (FVector(Stalk.X, Stalk.Y, 0.0).GetSafeNormal() + RandomDirection() * 0.8 + FVector(0.0, 0.0, 0.2)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
			const double LengthCm = Row.LeafCm * Random(0.75, 1.0);
			PaintLeaf(Along01, Branch.Beat, Stalk, LengthCm);
			AddLeaf(Stalk, Out, LengthCm, LengthCm * Row.LeafWidthFactor, PickSlot());
		}
	}

	void FGrower::GrowBroadleaf()
	{
		// Der letzte Ast wächst senkrecht bis in die Spitze, an ihm wird der Wind gemessen.
		const double StartCm = HeightCm * Row.CrownStart01;
		const double TrunkTopCm = FMath::Lerp(StartCm, HeightCm, 0.5);
		AddTrunk(TrunkTopCm);
		TArray<FBranch> Branches;
		for (int32 Index = 0; Index < Row.BranchCount; ++Index)
		{
			const bool bTop = Index + 1 == Row.BranchCount;
			const double AngleRad = 2.4 * Index + Random(-0.3, 0.3);
			const double Rise01 = bTop ? 1.0 : Random(0.45, 0.9);
			const double Reach = bTop ? 0.0 : HalfWidthCm * FMath::Sqrt(1.0 - FMath::Square(Rise01 * 2.0 - 1.0)) * Random(0.85, 1.0);
			FBranch& Branch = Branches.AddDefaulted_GetRef();
			Branch.Start = FVector(0.0, 0.0, bTop ? TrunkTopCm : FMath::Lerp(StartCm, TrunkTopCm, Random(0.0, 0.9)));
			Branch.End = FVector(Reach * FMath::Cos(AngleRad), Reach * FMath::Sin(AngleRad), bTop ? HeightCm : FMath::Lerp(StartCm, HeightCm, Rise01));
			Branch.Beat = ToShare(Dice.Next());
			PaintBranch(Branch);
			AddRod(Branch.Start, Branch.End, Row.TrunkCm * 0.16, Row.TrunkCm * 0.03 + 0.5, BranchCornerCount, Row.Wood);
		}
		AddLeaves(Branches, HalfWidthCm * 0.45);
		AddTrunkHull(TrunkTopCm);
	}

	void FGrower::GrowConifer()
	{
		AddTrunk(HeightCm);
		const double StartCm = HeightCm * Row.CrownStart01;
		TArray<FBranch> Branches;
		for (int32 Index = 0; Index < Row.BranchCount; ++Index)
		{
			const double Up01 = (Index + 0.5) / Row.BranchCount;
			const double AngleRad = 2.4 * Index;
			const double Reach = HalfWidthCm * (1.0 - Up01 * 0.85) * Random(0.85, 1.0);
			FBranch& Branch = Branches.AddDefaulted_GetRef();
			Branch.Start = FVector(0.0, 0.0, FMath::Lerp(StartCm, HeightCm * 0.97, Up01));
			Branch.End = Branch.Start + FVector(Reach * FMath::Cos(AngleRad), Reach * FMath::Sin(AngleRad), -0.12 * Reach);
			Branch.Beat = ToShare(Dice.Next());
			PaintBranch(Branch);
			AddRod(Branch.Start, Branch.End, Row.TrunkCm * 0.09, Row.TrunkCm * 0.02 + 0.5, BranchCornerCount, Row.Wood);
		}
		AddLeaves(Branches, Row.LeafCm * 0.6);
		AddTrunkHull(HeightCm * 0.6);
	}

	void FGrower::GrowPalm()
	{
		const double TrunkTopCm = HeightCm * FMath::Max<double>(Row.CrownStart01, 0.5);
		AddTrunk(TrunkTopCm);
		const int32 LeavesPerFrond = FMath::Max(Row.LeafCount / FMath::Max(Row.BranchCount, 1), 2);
		for (int32 Index = 0; Index < Row.BranchCount; ++Index)
		{
			// Der letzte Wedel steht senkrecht, die anderen hängen im Bogen nach außen.
			const bool bTop = Index + 1 == Row.BranchCount;
			const double AngleRad = 2.4 * Index;
			const FVector Out = bTop ? FVector::ZeroVector : FVector(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0);
			const double RiseCm = bTop ? HeightCm - TrunkTopCm : (HeightCm - TrunkTopCm) * Random(0.2, 0.9);
			const uint8 Beat = ToShare(Dice.Next());
			const auto GetPoint = [&](double Along01)
			{
				const double BowCm = bTop ? RiseCm * Along01 : RiseCm * FMath::Sin(Along01 * 2.4);
				return FVector(0.0, 0.0, TrunkTopCm + BowCm) + Out * HalfWidthCm * Along01;
			};
			constexpr int32 PieceCount = 3;
			for (int32 Piece = 0; Piece < PieceCount; ++Piece)
			{
				const double From01 = static_cast<double>(Piece) / PieceCount;
				const double To01 = static_cast<double>(Piece + 1) / PieceCount;
				// Kurze Stücke für einen Bogen. Die Bewegung richtet sich nach dem Abstand vom Stamm, sonst fielen sie auseinander.
				PaintBranch({ GetPoint(0.0), GetPoint(0.0) + (GetPoint(1.0) - GetPoint(0.0)), Beat });
				AddRod(GetPoint(From01), GetPoint(To01), 3.0 - 2.0 * From01, 3.0 - 2.0 * To01, BranchCornerCount, Row.Leaf);
			}
			for (int32 Leaf = 0; Leaf < LeavesPerFrond; ++Leaf)
			{
				const double Along01 = (Leaf + 1.0) / LeavesPerFrond;
				const FVector Stalk = GetPoint(Along01 * 0.98);
				const FVector Side = bTop ? FVector(FMath::Cos(Leaf * 2.4), FMath::Sin(Leaf * 2.4), 0.0) : FVector(-Out.Y, Out.X, 0.0) * (Leaf % 2 == 0 ? 1.0 : -1.0);
				const FVector Direction = (Side + Out * 0.7 - FVector(0.0, 0.0, 0.25)).GetSafeNormal();
				PaintLeaf(Along01, Beat, Stalk, Row.LeafCm);
				AddLeaf(Stalk, Direction, Row.LeafCm, Row.LeafCm * Row.LeafWidthFactor, Row.Leaf);
			}
		}
		AddTrunkHull(TrunkTopCm);
	}

	void FGrower::GrowBush()
	{
		TArray<FBranch> Branches;
		for (int32 Index = 0; Index < Row.BranchCount; ++Index)
		{
			const bool bTop = Index + 1 == Row.BranchCount;
			const double AngleRad = 2.4 * Index;
			const double Reach = bTop ? 0.0 : HalfWidthCm * Random(0.4, 0.95);
			FBranch& Branch = Branches.AddDefaulted_GetRef();
			Branch.Start = FVector(0.1 * Reach * FMath::Cos(AngleRad), 0.1 * Reach * FMath::Sin(AngleRad), -10.0);
			Branch.End = FVector(Reach * FMath::Cos(AngleRad), Reach * FMath::Sin(AngleRad), HeightCm * (bTop ? 1.0 : Random(0.5, 0.95)));
			Branch.Beat = ToShare(Dice.Next());
			PaintBranch(Branch);
			AddRod(Branch.Start, Branch.End, Row.TrunkCm * 0.5, Row.TrunkCm * 0.2, BranchCornerCount, Row.Wood);
		}
		AddLeaves(Branches, HalfWidthCm * 0.3);
		const double HalfCm = HalfWidthCm * BushHullShare;
		Shape.AddHull(FBox(FVector(-HalfCm, -HalfCm, -10.0), FVector(HalfCm, HalfCm, FMath::Min(HeightCm, BushHullHeightCm))));
	}

	void FGrower::GrowBlades()
	{
		for (int32 Index = 0; Index < Row.LeafCount; ++Index)
		{
			const double AngleRad = UE_DOUBLE_TWO_PI * Dice.Next();
			const double RadiusCm = HalfWidthCm * FMath::Sqrt(Dice.Next());
			const FVector Out(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0);
			// Der erste Halm hat die volle Höhe, damit die Tabelle stimmt.
			const double LengthCm = HeightCm * (Index == 0 ? 1.0 : Random(0.55, 0.95));
			const FVector Root = Out * RadiusCm * 0.6 - FVector(0.0, 0.0, 3.0);
			const FVector Tip = Out * RadiusCm + FVector(0.0, 0.0, LengthCm);
			const double WidthCm = FMath::Max(LengthCm * Row.LeafWidthFactor, 0.4);
			const uint8 Beat = ToShare(Dice.Next());
			Shape.Painter = [this, Beat](const FVector& Point)
			{
				const double Share01 = GetTrunkShare(Point);
				return FColor(ToShare(Share01), 0, ToShare(Share01), Beat);
			};
			// Unten breit, oben spitz: drei Seiten und ein Boden
			const FVector Side = FVector(-Out.Y, Out.X, 0.0) * WidthCm / 2.0;
			const FVector Back = -Out * WidthCm * 0.3;
			const FVector Corners[] = { Root - Side, Root + Side, Root + Back };
			const FVector Center = (Corners[0] + Corners[1] + Corners[2] + Tip) / 4.0;
			const FName Slot = PickSlot();
			for (int32 Corner = 0; Corner < 3; ++Corner)
			{
				const FVector& A = Corners[Corner];
				const FVector& B = Corners[(Corner + 1) % 3];
				Shape.AddFace({ A, B, Tip }, (A + B + Tip) / 3.0 - Center, Slot);
			}
			Shape.AddFace(Corners, -FVector::UpVector, Slot);
		}
	}

	void FGrower::GrowMat()
	{
		for (int32 Index = 0; Index < Row.LeafCount; ++Index)
		{
			const double AngleRad = UE_DOUBLE_TWO_PI * Dice.Next();
			const double RadiusCm = HalfWidthCm * FMath::Sqrt(Dice.Next());
			const FVector Out(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0);
			const FVector Stalk = Out * RadiusCm + FVector(0.0, 0.0, HeightCm * Random(0.2, 0.7));
			const FVector Direction = (Out + FVector(0.0, 0.0, Random(0.1, 0.8))).GetSafeNormal();
			PaintLeaf(/*BranchShare01*/ 0.0, ToShare(Dice.Next()), Stalk, Row.LeafCm);
			AddLeaf(Stalk, Direction, Row.LeafCm, Row.LeafCm * Row.LeafWidthFactor, PickSlot());
		}
	}

	FSLMeshShape FGrower::Grow()
	{
		switch (Row.Form)
		{
		case ESLPlantForm::Conifer:
			GrowConifer();
			break;
		case ESLPlantForm::Palm:
			GrowPalm();
			break;
		case ESLPlantForm::Bush:
			GrowBush();
			break;
		case ESLPlantForm::Blades:
			GrowBlades();
			break;
		case ESLPlantForm::Mat:
			GrowMat();
			break;
		default:
			GrowBroadleaf();
			break;
		}
		// Der Maler zeigt auf diesen Bauer und darf ihn nicht überleben.
		Shape.Painter.Reset();
		return MoveTemp(Shape);
	}
}

FSLMeshShape FSLPlantShapes::Build(const FSLPlantShapeRow& Row)
{
	return FGrower(Row).Grow();
}

FSLMeshShape FSLPlantShapes::BuildPit(double SizeCm)
{
	constexpr double BeamCm = 6.0;
	constexpr double BeamTopCm = 3.0;
	constexpr double SoilTopCm = 1.0;
	constexpr double BottomCm = -4.0;
	const double HalfCm = SizeCm / 2.0;
	const double InnerCm = HalfCm - BeamCm;
	FSLMeshShape Shape;
	// Zwei lange und zwei kurze Balken, ohne gemeinsame Kanten
	for (const double Side : { -1.0, 1.0 })
	{
		const double Outer = Side * HalfCm;
		const double Inner = Side * InnerCm;
		Shape.AddBox(FBox(FVector(-HalfCm, FMath::Min(Outer, Inner), BottomCm), FVector(HalfCm, FMath::Max(Outer, Inner), BeamTopCm)), PitFrameSlot);
		Shape.AddBox(FBox(FVector(FMath::Min(Outer, Inner), -InnerCm + 0.1, BottomCm), FVector(FMath::Max(Outer, Inner), InnerCm - 0.1, BeamTopCm)), PitFrameSlot);
	}
	Shape.AddBox(FBox(FVector(-InnerCm + 0.1, -InnerCm + 0.1, BottomCm), FVector(InnerCm - 0.1, InnerCm - 0.1, SoilTopCm)), PitSoilSlot);
	return Shape;
}
