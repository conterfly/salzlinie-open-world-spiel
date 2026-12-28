// Kakteen: gerippte Säulen mit Armen und flache Glieder, die aufeinander wachsen.

#include "SLPlantSource.h"

namespace
{
	constexpr double StemStepCm = 5.0;
	/** Ecken je Rippe: Kamm, Flanke, Tal, Flanke. */
	constexpr int32 RibCornerCount = 4;
}

FSLPlantMesh FSLPlantSource::GrowCactus()
{
	const int32 StemCount = Row.Growth.StemCount;
	for (int32 Stem = 0; Stem < StemCount; ++Stem)
	{
		const double StemCm = HeightCm * (Stem == 0 ? 1.0 : Random(0.45, 0.95));
		const double RadiusCm = Row.TrunkCm * 0.5 * Random(0.88, 1.08);
		const double YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Stem + Random(-15.0, 15.0));
		const FVector Out = StemCount > 1 ? FVector(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0) : FVector::ZeroVector;
		const FVector Foot = Out * RadiusCm * 1.1 * FMath::Sqrt(static_cast<double>(Stem));
		// Mehrere Säulen lehnen sich nach außen und wachsen dann senkrecht weiter.
		const double LeanCm = FMath::Tan(FMath::DegreesToRadians(Row.Growth.StemDeg * Random(0.5, 1.1))) * StemCm * 0.4;
		const FVector Sway = RandomDirection() * FVector(1.0, 1.0, 0.0) * StemCm * 0.015;
		const auto GetStem = [&](double AboveCm)
		{
			const double Along01 = FMath::Clamp(AboveCm / StemCm, 0.0, 1.0);
			return Foot + Out * LeanCm * Along01 * (2.0 - Along01) + Sway * FMath::Sin(UE_DOUBLE_PI * Along01) + FVector(0.0, 0.0, AboveCm);
		};
		const double DomeCm = FMath::Min(RadiusCm * 1.15, StemCm * 0.6);
		TArray<FSLTubePoint> Points;
		const double BuriedCm = FMath::Min(PlantBuriedCm, RadiusCm);
		const int32 StepCount = FMath::Max(FMath::CeilToInt32((StemCm - DomeCm + BuriedCm) / StemStepCm), 2);
		for (int32 Step = 0; Step < StepCount; ++Step)
		{
			const double AboveCm = FMath::Lerp(-BuriedCm, StemCm - DomeCm, static_cast<double>(Step) / StepCount);
			// Am Fuß eingeschnürt, in Trockenzeiten schmaler: Jede Säule trägt ihre Wetterjahre als leichte Wellen.
			const double Waist = FMath::Lerp(0.78, 1.0, FMath::SmoothStep(0.0, 0.25, AboveCm / StemCm)) * (1.0 + 0.025 * FMath::Sin(AboveCm * 0.045 + YawRad * 3.0));
			Points.Add({ GetStem(AboveCm), RadiusCm * Waist, 0.0 });
		}
		constexpr int32 DomeStepCount = 7;
		for (int32 Step = 0; Step <= DomeStepCount; ++Step)
		{
			const double AngleRad = UE_DOUBLE_HALF_PI * Step / DomeStepCount;
			Points.Add({ GetStem(StemCm - DomeCm + DomeCm * FMath::Sin(AngleRad)), RadiusCm * FMath::Cos(AngleRad), 0.0 });
		}
		AddRibbedStem(Points, 0, 0);
		Mesh.AddColumnHull(Foot - FVector(0.0, 0.0, BuriedCm), GetStem(StemCm - DomeCm * 0.4), RadiusCm);

		// Arme wachsen erst waagerecht und biegen dann nach oben. Junge Kakteen haben noch keine.
		const int32 ArmCount = Stem > 0 ? 0 : FMath::RoundToInt32(Row.StubCount * (Variant == 0 ? 0.8 : Dice.Next()));
		for (int32 Arm = 0; Arm < ArmCount; ++Arm)
		{
			const double StartCm = StemCm * Random(0.32, 0.6);
			const double ArmYawRad = FMath::DegreesToRadians(GoldenTurnDeg * Arm + Random(-25.0, 25.0));
			const FVector Way(FMath::Cos(ArmYawRad), FMath::Sin(ArmYawRad), 0.0);
			const double ArmRadiusCm = RadiusCm * Random(0.58, 0.8);
			const double KneeCm = ArmRadiusCm * Random(1.5, 2.4);
			const double RiseCm = FMath::Max((StemCm - StartCm) * Random(0.3, 0.95), ArmRadiusCm * 2.0);
			const double GapCm = RadiusCm * 0.8 + KneeCm * Random(0.4, 1.2);
			const FVector Start = GetStem(StartCm);
			TArray<FSLTubePoint> Branch;
			const auto AddPoint = [&](const FVector& Place, double Radius) { Branch.Add({ Place, Radius, FMath::Square(FMath::Clamp((Place.Z - Start.Z) / RiseCm, 0.0, 1.0)) * 0.12 }); };
			const int32 GapCount = FMath::Max(FMath::CeilToInt32(GapCm / StemStepCm), 2);
			for (int32 Step = 0; Step < GapCount; ++Step)
			{
				const double Along01 = static_cast<double>(Step) / GapCount;
				AddPoint(Start + Way * GapCm * Along01, ArmRadiusCm * FMath::Lerp(0.62, 0.92, Along01));
			}
			constexpr int32 KneeStepCount = 9;
			for (int32 Step = 0; Step < KneeStepCount; ++Step)
			{
				const double AngleRad = UE_DOUBLE_HALF_PI * Step / KneeStepCount;
				AddPoint(Start + Way * (GapCm + KneeCm * FMath::Sin(AngleRad)) + FVector(0.0, 0.0, KneeCm * (1.0 - FMath::Cos(AngleRad))), ArmRadiusCm * FMath::Lerp(0.92, 1.0, static_cast<double>(Step) / KneeStepCount));
			}
			const FVector Knee = Start + Way * (GapCm + KneeCm) + FVector(0.0, 0.0, KneeCm);
			const FVector Lean = RandomDirection() * FVector(1.0, 1.0, 0.0) * RiseCm * 0.05;
			const double ArmDomeCm = ArmRadiusCm * 1.15;
			const int32 RiseCount = FMath::Max(FMath::CeilToInt32((RiseCm - ArmDomeCm) / StemStepCm), 1);
			for (int32 Step = 0; Step < RiseCount; ++Step)
			{
				const double Along01 = static_cast<double>(Step) / RiseCount;
				AddPoint(Knee + Lean * Along01 + FVector(0.0, 0.0, (RiseCm - ArmDomeCm) * Along01), ArmRadiusCm);
			}
			for (int32 Step = 0; Step <= DomeStepCount; ++Step)
			{
				const double AngleRad = UE_DOUBLE_HALF_PI * Step / DomeStepCount;
				AddPoint(Knee + Lean + FVector(0.0, 0.0, RiseCm - ArmDomeCm + ArmDomeCm * FMath::Sin(AngleRad)), ArmRadiusCm * FMath::Cos(AngleRad));
			}
			AddRibbedStem(Branch, AddLimb(Start), ToByte(Dice.Next()));
			Mesh.AddColumnHull(Knee, Knee + FVector(0.0, 0.0, RiseCm * 0.9), ArmRadiusCm);
		}
	}
	return MoveTemp(Mesh);
}

void FSLPlantSource::AddRibbedStem(TConstArrayView<FSLTubePoint> Points, int32 Limb, uint8 Beat)
{
	const int32 RibCount = Row.TwigLeafCount;
	const int32 CornerCount = RibCount * RibCornerCount;
	TArray<FVector> Places;
	FVector Side = FVector::ZeroVector;
	double LengthCm = 0.0;
	double SinceSpinesCm = Row.TwigCm * Dice.Next();
	const FSLOrganSlots SpineSlots = GetOneSlot(Row.Wood);
	for (int32 Ring = 0; Ring < Points.Num(); ++Ring)
	{
		const FSLTubePoint& Point = Points[Ring];
		const FVector Axis = (Points[FMath::Min(Ring + 1, Points.Num() - 1)].Place - Points[FMath::Max(Ring - 1, 0)].Place).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		if (Ring == 0)
		{
			FVector Unused;
			Axis.FindBestAxisVectors(Side, Unused);
		}
		// Der Rahmen dreht sich nur mit dem Bogen, sonst liefen die Rippen als Schraube.
		Side = (Side - Axis * FVector::DotProduct(Side, Axis)).GetSafeNormal(UE_SMALL_NUMBER, Side);
		const FVector Up = FVector::CrossProduct(Axis, Side);
		const double StepCm = Ring > 0 ? FVector::Dist(Point.Place, Points[Ring - 1].Place) : 0.0;
		LengthCm += StepCm;
		SinceSpinesCm += StepCm;
		const bool bSpines = SinceSpinesCm >= Row.TwigCm && Point.Place.Z > 0.0;
		SinceSpinesCm = bSpines ? 0.0 : SinceSpinesCm;
		for (int32 Corner = 0; Corner < CornerCount; ++Corner)
		{
			const double AngleRad = UE_DOUBLE_TWO_PI * Corner / CornerCount;
			const double Crest01 = 1.0 - FMath::Abs(2.0 * (Corner % RibCornerCount) / RibCornerCount - 1.0);
			const FVector Out = Side * FMath::Cos(AngleRad) + Up * FMath::Sin(AngleRad);
			// Corner 0 ist ein Tal, die Mitte der Rippe der Kamm.
			const double Radius = Point.RadiusCm * (1.0 - Row.FluteShare01 * FMath::Square(1.0 - Crest01));
			Places.Add(Point.Place + Out * Radius);
			if (bSpines && Corner % RibCornerCount == RibCornerCount / 2)
			{
				FSLOrganPlace Spine;
				Spine.Stalk = Places.Last() - Out * 0.2;
				Spine.Direction = (Out + Axis * FMath::Lerp(1.4, 0.1, FMath::Min(Point.RadiusCm / (Row.TrunkCm * 0.4), 1.0)) + RandomDirection() * 0.15).GetSafeNormal(UE_SMALL_NUMBER, Out);
				Spine.Up = Axis;
				Spine.LengthCm = Row.LeafCm * Random(0.75, 1.2);
				Spine.Limb = Limb;
				Spine.Motion = FColor(ToByte(GetTrunkShare(Point.Place)), ToByte(Point.BranchShare01), 0, Beat);
				Spine.Flutter01 = 0.0;
				Spine.Tone01 = Dice.Next();
				FSLOrganStamp::Add(Mesh, Leaves[FMath::FloorToInt32(Dice.Next() * Leaves.Num())], Spine, SpineSlots);
			}
		}
	}
	AddSkin(Places, Points, CornerCount, FVector2D(RibCount, FMath::Max(LengthCm / 25.0, 1.0)), MakeStalk(Row.Leaf, Limb, Beat));

	if (Flowers.IsEmpty() || Dice.Next() >= Row.FlowerShare01)
	{
		return;
	}
	// Blüten stehen als Kranz um die Spitze.
	const FSLOrganSlots Slots = GetSlots();
	const FSLTubePoint& Top = Points[Points.Num() - 3];
	for (int32 Number = 0; Number < Row.FlowerCount; ++Number)
	{
		const double AngleRad = UE_DOUBLE_TWO_PI * (Number + Random(0.0, 0.7)) / Row.FlowerCount;
		const FVector Out(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0);
		FSLOrganPlace Flower;
		Flower.Stalk = Top.Place + Out * Top.RadiusCm * 0.95;
		Flower.Direction = (Out * Random(0.3, 0.9) + FVector::UpVector).GetSafeNormal();
		Flower.Up = Out;
		Flower.LengthCm = Row.FlowerCm * Random(0.6, 1.1);
		Flower.Limb = Limb;
		Flower.Motion = FColor(ToByte(GetTrunkShare(Top.Place)), ToByte(Top.BranchShare01), 0, Beat);
		Flower.Flutter01 = 0.05;
		Flower.Tone01 = Dice.Next();
		const FVector Ends[] = { Flower.Stalk - Flower.Direction * 1.0, Flower.Stalk + Flower.Direction * Row.FlowerCm * 0.35 };
		AddStalk(MakeStalk(Row.Leaf, Limb, Beat), Ends, 1.0, 1.4, Top.BranchShare01);
		Flower.Stalk = Ends[1];
		FSLOrganStamp::Add(Mesh, Flowers[Number % Flowers.Num()], Flower, Slots);
	}
}

FSLPlantMesh FSLPlantSource::GrowPads()
{
	struct FPad
	{
		FVector Base = FVector::ZeroVector;
		FVector Direction = FVector::UpVector;
		FVector Face = FVector::ForwardVector;
		double LengthCm = 0.0;
		int32 Limb = 0;
		int32 Generation = 0;
		uint8 Beat = 0;
	};
	TArray<FPad> Pads;
	const int32 StemCount = FMath::Max(Row.Growth.StemCount, 1);
	const double ReachCm = Row.WidthM * 50.0;
	for (int32 Stem = 0; Stem < StemCount; ++Stem)
	{
		const double YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Stem + Random(-20.0, 20.0));
		const FVector Out(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0);
		FPad& Pad = Pads.AddDefaulted_GetRef();
		Pad.Base = Out * ReachCm * 0.45 * FMath::Sqrt((Stem + 0.2) / StemCount) - FVector(0.0, 0.0, Row.LeafCm * 0.12);
		Pad.Direction = (FVector::UpVector + Out * Random(0.1, 0.6)).GetSafeNormal();
		Pad.Face = FVector(Out.X + Random(-0.8, 0.8), Out.Y + Random(-0.8, 0.8), 0.0).GetSafeNormal(UE_SMALL_NUMBER, Out);
		Pad.LengthCm = Row.LeafCm * Random(0.9, 1.1);
		Pad.Limb = AddLimb(Pad.Base);
		Pad.Beat = ToByte(Dice.Next());
	}
	// Reihum treibt das jeweils älteste Glied am oberen Rand aus, bis alle verteilt sind.
	for (int32 Index = 0; Index < Pads.Num(); ++Index)
	{
		const FPad Pad = Pads[Index];
		const FVector Side = FVector::CrossProduct(Pad.Direction, Pad.Face).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
		AddPad(Pad.Base, Pad.Direction, Pad.Face, Pad.LengthCm, Pad.Limb, FMath::Square(Pad.Generation / 8.0), Pad.Beat);
		const int32 ChildCount = 1 + FMath::FloorToInt32(Dice.Next() * 2.6);
		for (int32 Child = 0; Child < ChildCount && Pads.Num() < Row.LeafCount; ++Child)
		{
			const double RimDeg = (Child - (ChildCount - 1) * 0.5) * 52.0 + Random(-14.0, 14.0);
			const double RimRad = FMath::DegreesToRadians(RimDeg);
			FPad Next;
			Next.Base = Pad.Base + Pad.Direction * Pad.LengthCm * (0.5 + 0.46 * FMath::Cos(RimRad)) + Side * Pad.LengthCm * Row.LeafWidthFactor * 0.47 * FMath::Sin(RimRad);
			if (Next.Base.Z > HeightCm - Row.LeafCm * 0.8 || Next.Base.Size2D() > ReachCm)
			{
				continue;
			}
			Next.Direction = (Pad.Direction * FMath::Cos(RimRad) + Side * FMath::Sin(RimRad) + FVector::UpVector * 0.35 + RandomDirection() * 0.2).GetSafeNormal(UE_SMALL_NUMBER, Pad.Direction);
			// Jedes Glied steht etwas verdreht auf dem vorigen.
			Next.Face = Pad.Face.RotateAngleAxis(Random(-65.0, 65.0), Pad.Direction);
			Next.Face = (Next.Face - Next.Direction * FVector::DotProduct(Next.Face, Next.Direction)).GetSafeNormal(UE_SMALL_NUMBER, Side);
			Next.LengthCm = Row.LeafCm * Random(0.68, 1.0);
			Next.Limb = Pad.Limb;
			Next.Generation = Pad.Generation + 1;
			Next.Beat = Pad.Beat;
			Pads.Add(Next);
		}
	}
	Mesh.AddHull(FBox(FVector(-ReachCm * 0.6, -ReachCm * 0.6, -10.0), FVector(ReachCm * 0.6, ReachCm * 0.6, HeightCm * 0.8)));
	return MoveTemp(Mesh);
}

void FSLPlantSource::AddPad(const FVector& Base, const FVector& Direction, const FVector& Face, double LengthCm, int32 Limb, double BranchShare01, uint8 Beat)
{
	constexpr int32 RingCount = 11;
	constexpr int32 CornerCount = 16;
	constexpr double ThicknessShare = 0.085;
	const FVector Side = FVector::CrossProduct(Direction, Face).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
	const double BendCm = LengthCm * Random(-0.06, 0.06);
	const auto GetMiddle = [&](double Along01) { return Base + Direction * LengthCm * Along01 + Face * BendCm * FMath::Sin(UE_DOUBLE_PI * Along01); };
	// Verkehrt eiförmig: unten schmal, oben rund
	const auto GetHalf = [&](double Along01) { return LengthCm * Row.LeafWidthFactor * 0.5 * FMath::Sqrt(FMath::Max(FMath::Sin(UE_DOUBLE_PI * FMath::Pow(Along01, 1.35)), 0.0)); };
	TArray<FVector> Places;
	TArray<FSLTubePoint> Middles;
	for (int32 Ring = 0; Ring < RingCount; ++Ring)
	{
		const double Along01 = 0.5 - 0.5 * FMath::Cos(UE_DOUBLE_PI * Ring / (RingCount - 1));
		const FVector Middle = GetMiddle(Along01);
		const double HalfCm = GetHalf(Along01);
		const double ThickCm = LengthCm * ThicknessShare * 0.5 * FMath::Pow(HalfCm / (LengthCm * Row.LeafWidthFactor * 0.5), 0.6);
		Middles.Add({ Middle, HalfCm, BranchShare01 });
		for (int32 Corner = 0; Corner < CornerCount; ++Corner)
		{
			const double AngleRad = UE_DOUBLE_TWO_PI * Corner / CornerCount;
			Places.Add(Middle + Side * HalfCm * FMath::Cos(AngleRad) + Face * ThickCm * FMath::Sin(AngleRad));
		}
	}
	AddSkin(Places, Middles, CornerCount, FVector2D(2.0, 1.0), MakeStalk(Row.Leaf, Limb, Beat));

	// Stachelpolster in schrägen Reihen auf beiden Seiten
	FSLOrganPlace Place;
	Place.Limb = Limb;
	Place.Motion = FColor(ToByte(GetTrunkShare(Base)), ToByte(BranchShare01), 0, Beat);
	Place.Flutter01 = 0.0;
	const FSLOrganSlots SpineSlots = GetOneSlot(Row.Wood);
	const double GapCm = FMath::Max(static_cast<double>(Row.TwigCm), 1.0);
	int32 Line = 0;
	for (double UpCm = GapCm; UpCm < LengthCm * 0.97; UpCm += GapCm * 0.85, ++Line)
	{
		const double HalfCm = GetHalf(UpCm / LengthCm) * 0.92;
		for (double AsideCm = -HalfCm + (Line % 2 == 0 ? 0.0 : GapCm * 0.5); AsideCm < HalfCm; AsideCm += GapCm)
		{
			const double Edge01 = FMath::Abs(AsideCm) / FMath::Max(HalfCm, 0.1);
			for (const double Hand : { -1.0, 1.0 })
			{
				const FVector Out = (Face * Hand * FMath::Sqrt(1.0 - 0.8 * Edge01 * Edge01) + Side * FMath::Sign(AsideCm) * Edge01 * 0.6).GetSafeNormal(UE_SMALL_NUMBER, Face);
				Place.Stalk = GetMiddle(UpCm / LengthCm) + Side * AsideCm + Face * Hand * LengthCm * ThicknessShare * 0.46 * FMath::Sqrt(FMath::Max(1.0 - Edge01 * Edge01, 0.05));
				Place.Direction = (Out + RandomDirection() * 0.25).GetSafeNormal(UE_SMALL_NUMBER, Out);
				Place.Up = Direction;
				Place.LengthCm = Row.LeafCm * 0.13 * Random(0.6, 1.2);
				Place.Tone01 = Dice.Next();
				FSLOrganStamp::Add(Mesh, Leaves[FMath::FloorToInt32(Dice.Next() * Leaves.Num())], Place, SpineSlots);
			}
		}
	}

	if (Flowers.IsEmpty() || Dice.Next() >= Row.FlowerShare01)
	{
		return;
	}
	const FSLOrganSlots Slots = GetSlots();
	for (int32 Number = 0; Number < Row.FlowerCount; ++Number)
	{
		const double RimRad = FMath::DegreesToRadians(FMath::Lerp(-55.0, 55.0, (Number + Random(0.2, 0.8)) / Row.FlowerCount));
		const FVector Rim = Direction * FMath::Cos(RimRad) + Side * FMath::Sin(RimRad);
		Place.Stalk = Base + Direction * LengthCm * (0.5 + 0.48 * FMath::Cos(RimRad)) + Side * LengthCm * Row.LeafWidthFactor * 0.48 * FMath::Sin(RimRad);
		Place.Direction = (Rim + RandomDirection() * 0.2).GetSafeNormal(UE_SMALL_NUMBER, Rim);
		Place.Up = Face;
		Place.LengthCm = Row.FlowerCm * Random(0.75, 1.1);
		Place.Tone01 = Dice.Next();
		FSLOrganStamp::Add(Mesh, Flowers[Number % Flowers.Num()], Place, Slots);
	}
}
