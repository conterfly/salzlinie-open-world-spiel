// Palmen: ein Stamm ohne Äste und ohne Rinde, oben ein Schopf aus Wedeln, darunter manchmal ein Rock aus trockenen.

#include "SLPlantSource.h"

namespace
{
	/** Anteil des Wedels vor der ersten Fieder. */
	constexpr double FrondStalk01 = 0.2;

	/** Abstand zweier Blattstümpfe am Stamm entlang ihrer Schraube, als Anteil am Radius. */
	constexpr double BootStepShare = 0.2;

	/** Fieder: Anteil der Länge an einer Stelle des Wedels, 0 am ersten Paar und 1 an der Spitze. */
	double GetPinnaShare(double Along01)
	{
		return FMath::Lerp(0.45, 1.0, FMath::SmoothStep(0.0, 0.3, Along01)) * FMath::Lerp(1.0, 0.32, FMath::Pow(FMath::Max((Along01 - 0.4) / 0.6, 0.0), 1.6));
	}
}

FSLPlantMesh FSLPlantSource::GrowPalm()
{
	const bool bFan = Row.LeafForm == ESLLeafForm::Fan;
	const double RadiusCm = Row.TrunkCm / 2.0;
	// Die jungen Wedel ragen noch über den Stamm hinaus.
	const double TopCm = FMath::Max(HeightCm - Row.LeafCm * (bFan ? 0.6 : 0.45) - Row.ShaftCm, HeightCm * 0.3);
	// Die ganze Krone schwingt mit der Spitze des Stamms.
	SwayTopCm = TopCm;

	// Eine Palme neigt sich früh und richtet sich dann wieder auf.
	const double LeanYawRad = Random(0.0, UE_DOUBLE_TWO_PI);
	const FVector LeanWay(FMath::Cos(LeanYawRad), FMath::Sin(LeanYawRad), 0.0);
	const FVector SwingWay(-LeanWay.Y, LeanWay.X, 0.0);
	const double LeanCm = FMath::Tan(FMath::DegreesToRadians(Row.Growth.GnarlDeg * Random(0.25, 1.0))) * TopCm;
	const double SwingCm = LeanCm * Random(-0.18, 0.18);
	TArray<FSLTubePoint> Trunk;
	const int32 PieceCount = FMath::Max(FMath::RoundToInt32(TopCm / 60.0), 4);
	for (int32 Piece = -1; Piece <= PieceCount; ++Piece)
	{
		const double Along01 = FMath::Max(static_cast<double>(Piece) / PieceCount, 0.0);
		const double HeightHereCm = Piece < 0 ? -PlantBuriedCm : TopCm * Along01;
		const double Lean = Along01 * (1.6 - 0.6 * Along01);
		FSLTubePoint& Point = Trunk.AddDefaulted_GetRef();
		Point.Place = LeanWay * LeanCm * Lean + SwingWay * SwingCm * FMath::Sin(UE_DOUBLE_PI * Along01) + FVector(0.0, 0.0, HeightHereCm);
		// Unten ein Fuß aus Wurzeln, in der Mitte leicht bauchig
		Point.RadiusCm = RadiusCm * (1.0 + Row.RootFlareFactor * FMath::Exp(-FMath::Max(HeightHereCm, 0.0) / (RadiusCm * 2.2)))
			* FMath::Lerp(1.05, 0.86, Along01) * Random(0.985, 1.015);
	}
	FSLPlantTube::Add(Mesh, FSLPlantTube::Refine(Trunk), MakeBark(0, 0), /*bCapEnd*/ true);
	AddTrunkHulls(TConstArrayView<FSLTubePoint>(Trunk).RightChop(1));
	if (Row.FluteShare01 > 0.0f)
	{
		AddBoots(Trunk);
	}

	const FVector Up = (Trunk.Last().Place - Trunk[Trunk.Num() - 2].Place).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	FVector Crown = Trunk.Last().Place;
	const double NeckCm = Trunk.Last().RadiusCm;
	if (Row.ShaftCm > 0.0f)
	{
		TArray<FSLTubePoint> Shaft;
		for (const double Along01 : { 0.0, 0.06, 0.2, 0.5, 0.8, 1.0 })
		{
			const double Belly = Along01 < 0.06 ? 0.98 : FMath::Lerp(1.12, 0.42, FMath::Pow(Along01, 1.3));
			Shaft.Add({ Crown + Up * (Row.ShaftCm * Along01 - 2.0), NeckCm * Belly, 0.0 });
		}
		FSLPlantTube::Add(Mesh, FSLPlantTube::Refine(Shaft), MakeStalk(Row.Leaf, 0, 0), /*bCapEnd*/ true);
		Crown += Up * (Row.ShaftCm - 6.0);
	}

	// Von der jungen Spitze zum alten Wedel ganz außen
	const double HeartCm = Row.ShaftCm > 0.0f ? 8.0 : FMath::Clamp(Row.LeafCount * 1.4, 20.0, 90.0);
	for (int32 Index = 0; Index < Row.LeafCount; ++Index)
	{
		const double Age01 = (Index + 0.5) / Row.LeafCount;
		FSLFrond Frond;
		Frond.YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Index + Random(-6.0, 6.0));
		Frond.RiseDeg = FMath::Lerp(86.0, -Row.LeafOpenDeg, FMath::Pow(Age01, 0.85)) + Random(-5.0, 5.0);
		Frond.DroopDeg = Row.LeafSagDeg * FMath::Lerp(0.35, 1.0, Age01) * Random(0.85, 1.15);
		Frond.LengthCm = Row.LeafCm * FMath::Lerp(0.55, 1.0, FMath::SmoothStep(0.0, 0.22, Age01)) * Random(0.92, 1.06);
		Frond.Open01 = FMath::SmoothStep(-0.05, 0.16, Age01);
		const FVector Way(FMath::Cos(Frond.YawRad), FMath::Sin(Frond.YawRad), 0.0);
		Frond.Base = Crown - Up * HeartCm * Age01 + Way * NeckCm * FMath::Lerp(0.1, Row.ShaftCm > 0.0f ? 0.4 : 0.85, Age01);
		Frond.Look = Row.Leaf;
		if (bFan)
		{
			AddFan(Frond);
		}
		else
		{
			AddFrond(Frond);
		}
	}

	// Trockene Wedel hängen am Stamm herunter, die ältesten am tiefsten.
	for (int32 Index = 0; Index < Row.StubCount; ++Index)
	{
		const double Age01 = (Index + 0.5) / Row.StubCount;
		const double DownCm = HeartCm + 6.0 + Row.StubCount * 2.6 * Age01;
		const double Height01 = FMath::Clamp((TopCm - DownCm) / TopCm, 0.1, 1.0);
		const int32 Piece = FMath::Clamp(FMath::FloorToInt32(Height01 * PieceCount) + 1, 1, Trunk.Num() - 1);
		FSLFrond Frond;
		Frond.YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Index + Random(-14.0, 14.0));
		Frond.RiseDeg = -FMath::Lerp(48.0, 80.0, FMath::Min(Age01 * 2.0, 1.0)) + Random(-6.0, 6.0);
		Frond.DroopDeg = Random(4.0, 22.0);
		Frond.LengthCm = Row.LeafCm * Random(0.7, 0.92);
		Frond.Base = FVector(Trunk[Piece].Place.X, Trunk[Piece].Place.Y, TopCm - DownCm) + FVector(FMath::Cos(Frond.YawRad), FMath::Sin(Frond.YawRad), 0.0) * Trunk[Piece].RadiusCm * 0.85;
		Frond.Look = Row.Core;
		Frond.bDry = true;
		if (bFan)
		{
			AddFan(Frond);
		}
		else
		{
			AddFrond(Frond);
		}
	}

	const int32 BunchCount = Flowers.IsEmpty() ? 0 : FMath::RoundToInt32(Row.FlowerShare01 * Row.LeafCount);
	for (int32 Bunch = 0; Bunch < BunchCount; ++Bunch)
	{
		const double YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Bunch + Random(-20.0, 20.0));
		AddBunch(Crown - Up * HeartCm * Random(0.6, 0.9) + FVector(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0) * NeckCm * 0.8, YawRad);
	}
	return MoveTemp(Mesh);
}

void FSLPlantSource::AddBoots(TConstArrayView<FSLTubePoint> Trunk)
{
	// Alte Wedel brechen ab und lassen ihren Stumpf stehen. Unten sind die Stümpfe verwittert.
	const double LengthCm = Row.TrunkCm / 2.0 * Row.FluteShare01;
	FSLPlantOrgan Boot;
	{
		// Flacher Keil: unten breit, oben schräg abgebrochen
		const FVector Corners[] = { FVector(0.0, -0.8, -0.25), FVector(0.0, 0.8, -0.25), FVector(0.0, 0.0, 0.35),
			FVector(1.0, -0.42, -0.05), FVector(1.0, 0.42, -0.05), FVector(0.86, 0.0, 0.28) };
		const FVector Outs[] = { FVector(0.0, 0.0, -1.0), FVector(0.0, 0.8, 1.0), FVector(0.0, -0.8, 1.0) };
		const FIntPoint Edges[] = { FIntPoint(0, 1), FIntPoint(1, 2), FIntPoint(2, 0) };
		const auto AddCorner = [&Boot, &Corners](int32 Corner)
		{
			const FVector& Place = Corners[Corner];
			return Boot.Points.Add({ FVector3f(Place), FVector3f::UpVector, FVector2f(static_cast<float>(0.5 + Place.Y * 0.1), static_cast<float>(Place.X * 0.1)) });
		};
		const auto AddFace = [&Boot](int32 A, int32 B, int32 C, const FVector& Out)
		{
			// Gleiche Regel wie bei FSLPlantMesh::AddTriangle: Die Vorderseite zeigt nach Out.
			const FVector3f& Place = Boot.Points[A].Place;
			const FVector3f Face = FVector3f::CrossProduct(Boot.Points[C].Place - Place, Boot.Points[B].Place - Place);
			const bool bRight = FVector3f::DotProduct(Face, FVector3f(Out)) > 0.0f;
			Boot.Triangles.Add({ bRight ? FIntVector(A, B, C) : FIntVector(A, C, B), ESLOrganPart::Wood });
		};
		for (int32 Side = 0; Side < 3; ++Side)
		{
			// Eigene Ecken je Seite, die Kanten bleiben hart.
			const int32 A = AddCorner(Edges[Side].X);
			const int32 B = AddCorner(Edges[Side].Y);
			const int32 C = AddCorner(Edges[Side].Y + 3);
			const int32 D = AddCorner(Edges[Side].X + 3);
			AddFace(A, B, C, Outs[Side]);
			AddFace(A, C, D, Outs[Side]);
		}
		const int32 EndA = AddCorner(3);
		const int32 EndB = AddCorner(4);
		const int32 EndC = AddCorner(5);
		AddFace(EndA, EndB, EndC, FVector::ForwardVector);
		Boot.UpdateNormals();
	}

	const FSLOrganSlots Slots = GetOneSlot(Row.Wood);
	const double TopCm = Trunk.Last().Place.Z;
	int32 Piece = 0;
	double HereCm = 4.0;
	for (int32 Index = 0; HereCm < TopCm; ++Index)
	{
		while (Piece + 2 < Trunk.Num() && Trunk[Piece + 1].Place.Z < HereCm)
		{
			++Piece;
		}
		const FSLTubePoint& Low = Trunk[Piece];
		const FSLTubePoint& High = Trunk[Piece + 1];
		const double Share01 = FMath::Clamp((HereCm - Low.Place.Z) / FMath::Max(High.Place.Z - Low.Place.Z, 1.0), 0.0, 1.0);
		const double RadiusCm = FMath::Lerp(Low.RadiusCm, High.RadiusCm, Share01);
		const double YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Index + Random(-5.0, 5.0));
		const FVector Out(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0);
		const double Fresh01 = HereCm / TopCm;
		FSLOrganPlace Place;
		Place.Stalk = FMath::Lerp(Low.Place, High.Place, Share01) + Out * RadiusCm * 0.9;
		Place.Direction = (Out * 0.62 + FVector::UpVector * Random(0.7, 1.0)).GetSafeNormal();
		Place.Up = Out;
		Place.LengthCm = LengthCm * FMath::Lerp(0.45, 1.0, Fresh01) * Random(0.7, 1.15);
		Place.Motion = FColor(ToByte(GetTrunkShare(Place.Stalk)), 0, 0, 0);
		Place.Flutter01 = 0.0;
		Place.Tone01 = Dice.Next();
		FSLOrganStamp::Add(Mesh, Boot, Place, Slots);
		HereCm += FMath::Max(RadiusCm * BootStepShare, 1.2);
	}
}

void FSLPlantSource::AddFrond(const FSLFrond& Frond)
{
	constexpr int32 StepCount = 14;
	const int32 Limb = AddLimb(Frond.Base);
	const uint8 Beat = ToByte(Dice.Next());
	const double TwistDeg = Random(-35.0, 35.0);
	FVector Places[StepCount + 1] = { Frond.Base };
	FVector Axes[StepCount + 1];
	FVector Sides[StepCount + 1];
	for (int32 Step = 0; Step <= StepCount; ++Step)
	{
		const double Along01 = static_cast<double>(Step) / StepCount;
		const double PitchRad = FMath::DegreesToRadians(Frond.RiseDeg - Frond.DroopDeg * FMath::Pow(Along01, 1.35));
		const FVector Way(FMath::Cos(Frond.YawRad), FMath::Sin(Frond.YawRad), 0.0);
		Axes[Step] = Way * FMath::Cos(PitchRad) + FVector(0.0, 0.0, FMath::Sin(PitchRad));
		// Zur Spitze hin kippt der Wedel auf eine Seite.
		Sides[Step] = FVector(-Way.Y, Way.X, 0.0).RotateAngleAxis(TwistDeg * Along01, Axes[Step]);
		if (Step > 0)
		{
			Places[Step] = Places[Step - 1] + (Axes[Step - 1] + Axes[Step]) * 0.5 * Frond.LengthCm / StepCount;
		}
	}
	TArray<FSLTubePoint> Rib;
	for (int32 Step = 0; Step <= StepCount; ++Step)
	{
		const double Along01 = static_cast<double>(Step) / StepCount;
		Rib.Add({ Places[Step], Frond.LengthCm * FMath::Lerp(0.0085, 0.0008, FMath::Pow(Along01, 0.6)), FMath::Square(Along01) });
	}
	FSLPlantTube::Add(Mesh, Rib, MakeStalk(Frond.Look, Limb, Beat), /*bCapEnd*/ false);

	// Junge Fiedern sind straff, trockene hängen und sind gerollt.
	FSLPlantOrgan Kinds[4];
	for (FSLPlantOrgan& Kind : Kinds)
	{
		FSLBladeForm Form;
		Form.Width = (Frond.bDry ? 0.045 : 0.065) * Random(0.85, 1.15);
		Form.Belly01 = 0.3;
		Form.TipPower = 0.9;
		Form.FoldDeg = Frond.bDry ? 55.0 : Random(18.0, 32.0);
		Form.CurlDeg = Frond.bDry ? Random(20.0, 90.0) : Random(4.0, 38.0);
		Form.Stalk = 0.0;
		Form.StepCount = 2;
		Kind = FSLPlantOrgans::MakeBlade(Form);
	}
	const FSLOrganSlots Slots = GetOneSlot(Frond.Look);
	const double ReachCm = Frond.LengthCm * Row.LeafWidthFactor * 0.5;
	const double Tone01 = Dice.Next();
	for (int32 Pinna = 0; Pinna < Row.TwigLeafCount; ++Pinna)
	{
		const double Leaf01 = (Pinna + 0.5) / Row.TwigLeafCount;
		for (const double Hand : { -1.0, 1.0 })
		{
			if (Frond.bDry && Dice.Next() < 0.25)
			{
				// Alte Wedel haben Lücken.
				continue;
			}
			const double Along01 = FMath::Lerp(FrondStalk01, 1.0, Leaf01) + Random(-0.004, 0.004);
			const double At = FMath::Clamp(Along01, 0.0, 1.0) * StepCount;
			const int32 Step = FMath::Min(FMath::FloorToInt32(At), StepCount - 1);
			const double Between = At - Step;
			const FVector Axis = FMath::Lerp(Axes[Step], Axes[Step + 1], Between).GetSafeNormal();
			const FVector Side = FMath::Lerp(Sides[Step], Sides[Step + 1], Between).GetSafeNormal() * Hand;
			const FVector Above = FVector::CrossProduct(Side, Axis) * -Hand;
			const double OpenRad = FMath::DegreesToRadians(FMath::Lerp(72.0, 26.0, Leaf01) * Frond.Open01);
			// Bei Dattel- und Königspalme stehen die Fiedern in mehreren Ebenen, bei der Kokospalme fast in einer.
			const double LiftRad = FMath::DegreesToRadians(18.0 + Random(-75.0, 75.0) * Row.LeafMess01);
			FVector Way = Axis * FMath::Cos(OpenRad) + (Side * FMath::Cos(LiftRad) + Above * FMath::Sin(LiftRad)) * FMath::Sin(OpenRad);
			Way.Z -= Frond.bDry ? 0.9 : 0.12 + 0.3 * FMath::Clamp(1.0 - Frond.RiseDeg / 60.0, 0.0, 1.0);
			FSLOrganPlace Place;
			Place.Stalk = FMath::Lerp(Places[Step], Places[Step + 1], Between);
			Place.Direction = Way.GetSafeNormal(UE_SMALL_NUMBER, Axis);
			Place.Up = Above;
			Place.LengthCm = FMath::Max(ReachCm * GetPinnaShare(Leaf01) * Random(0.92, 1.08), 1.0);
			Place.Limb = Limb;
			Place.Motion = FColor(ToByte(GetTrunkShare(Frond.Base)), ToByte(FMath::Square(Along01)), 0, Beat);
			Place.Flutter01 = 0.8;
			Place.Tone01 = FMath::Lerp(Tone01, Dice.Next(), 0.3);
			FSLOrganStamp::Add(Mesh, Kinds[FMath::FloorToInt32(Dice.Next() * UE_ARRAY_COUNT(Kinds))], Place, Slots);
		}
	}
}

void FSLPlantSource::AddFan(const FSLFrond& Frond)
{
	constexpr int32 StepCount = 7;
	constexpr double StalkShare = 0.5;
	const int32 Limb = AddLimb(Frond.Base);
	const uint8 Beat = ToByte(Dice.Next());
	const FVector Way(FMath::Cos(Frond.YawRad), FMath::Sin(Frond.YawRad), 0.0);
	const FVector Side(-Way.Y, Way.X, 0.0);
	TArray<FSLTubePoint> Stalk;
	FVector Place = Frond.Base;
	FVector Axis = Way;
	for (int32 Step = 0; Step <= StepCount; ++Step)
	{
		const double Along01 = static_cast<double>(Step) / StepCount;
		const double PitchRad = FMath::DegreesToRadians(Frond.RiseDeg - Frond.DroopDeg * 0.6 * FMath::Square(Along01));
		Axis = Way * FMath::Cos(PitchRad) + FVector(0.0, 0.0, FMath::Sin(PitchRad));
		Stalk.Add({ Place, FMath::Lerp(2.0, 0.9, Along01), FMath::Square(Along01 * StalkShare) });
		Place += Axis * Frond.LengthCm * StalkShare / StepCount;
	}
	FSLPlantTube::Add(Mesh, Stalk, MakeStalk(Frond.Look, Limb, Beat), /*bCapEnd*/ false);

	// Die Strahlen sind bis zur Mitte verwachsen, davor hängen ihre Spitzen einzeln.
	const int32 RayCount = Row.TwigLeafCount;
	const double HalfFanDeg = FMath::Lerp(12.0, Frond.bDry ? 95.0 : 140.0, Frond.Open01);
	const double RayCm = Frond.LengthCm * (1.0 - StalkShare);
	const double RayWidth = 2.0 * FMath::Tan(FMath::DegreesToRadians(HalfFanDeg / RayCount)) * 0.62 * 1.1;
	FSLPlantOrgan Kinds[4];
	for (FSLPlantOrgan& Kind : Kinds)
	{
		FSLBladeForm Form;
		Form.Width = FMath::Max(RayWidth, 0.03);
		Form.Belly01 = 0.6;
		Form.TipPower = 1.0;
		Form.FoldDeg = Frond.bDry ? 60.0 : 34.0;
		Form.CurlDeg = Frond.bDry ? Random(30.0, 80.0) : Random(18.0, 62.0);
		Form.Stalk = 0.0;
		Form.StepCount = 4;
		Kind = FSLPlantOrgans::MakeBlade(Form);
	}
	const FVector End = Stalk.Last().Place;
	const FVector Above = FVector::CrossProduct(Axis, Side);
	const FSLOrganSlots Slots = GetOneSlot(Frond.Look);
	const double Tone01 = Dice.Next();
	for (int32 Ray = 0; Ray < RayCount; ++Ray)
	{
		const double Turn = FMath::Lerp(-1.0, 1.0, (Ray + 0.5) / RayCount);
		const double TurnRad = FMath::DegreesToRadians(HalfFanDeg * Turn);
		// Der Fächer ist zur Mitte hin gefaltet wie ein aufgeschlagenes Buch.
		const FVector Out = Axis * FMath::Cos(TurnRad) + Side * FMath::Sin(TurnRad) + Above * 0.3 * FMath::Abs(FMath::Sin(TurnRad));
		FSLOrganPlace Leaf;
		Leaf.Stalk = End;
		Leaf.Direction = (Out - FVector(0.0, 0.0, Frond.bDry ? 0.7 : 0.08) + RandomDirection() * 0.03).GetSafeNormal(UE_SMALL_NUMBER, Axis);
		Leaf.Up = Above;
		Leaf.LengthCm = RayCm * FMath::Lerp(1.0, 0.62, FMath::Square(Turn)) * Random(0.93, 1.05);
		Leaf.Limb = Limb;
		Leaf.Motion = FColor(ToByte(GetTrunkShare(Frond.Base)), ToByte(FMath::Square(StalkShare)), 0, Beat);
		Leaf.Tone01 = FMath::Lerp(Tone01, Dice.Next(), 0.25);
		FSLOrganStamp::Add(Mesh, Kinds[FMath::FloorToInt32(Dice.Next() * UE_ARRAY_COUNT(Kinds))], Leaf, Slots);
	}
}

void FSLPlantSource::AddBunch(const FVector& Base, double YawRad)
{
	// Ein Bogen, an dem Schnüre mit Früchten hängen. Große Früchte sitzen ohne Schnur direkt am Bogen.
	const bool bBigFruit = Row.FlowerCm > 12.0f;
	const int32 Limb = AddLimb(Base);
	const uint8 Beat = ToByte(Dice.Next());
	const double ReachCm = bBigFruit ? 32.0 : FMath::Min(Row.LeafCm * 0.32, 140.0) * Random(0.8, 1.15);
	const FVector Way(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0);
	const FVector Arc[] = { Base, Base + Way * ReachCm * 0.45 + FVector(0.0, 0.0, ReachCm * 0.28),
		Base + Way * ReachCm * 0.8 + FVector(0.0, 0.0, ReachCm * 0.1), Base + Way * ReachCm - FVector(0.0, 0.0, ReachCm * 0.35) };
	AddStalk(MakeStalk(Row.Leaf, Limb, Beat), Arc, 1.6, 0.8, 0.1);

	const FSLOrganSlots Slots = GetSlots();
	const int32 StringCount = bBigFruit ? Row.FlowerCount : FMath::Max(Row.FlowerCount / 9, 4);
	const int32 PerString = bBigFruit ? 1 : 9;
	for (int32 String = 0; String < StringCount; ++String)
	{
		const double At = Random(0.45, 1.0) * 3.0;
		const int32 Piece = FMath::Min(FMath::FloorToInt32(At), 2);
		const FVector Start = FMath::Lerp(Arc[Piece], Arc[Piece + 1], At - Piece);
		const FVector Away = FVector(Random(-1.0, 1.0), Random(-1.0, 1.0), -0.6).GetSafeNormal();
		const double LengthCm = bBigFruit ? Row.FlowerCm * 0.55 : ReachCm * Random(0.35, 0.65);
		const FVector Line[] = { Start, Start + Away * LengthCm * 0.4, Start + Away * LengthCm * 0.55 - FVector(0.0, 0.0, LengthCm * 0.55) };
		AddStalk(MakeStalk(Row.Leaf, Limb, Beat), Line, bBigFruit ? 0.8 : 0.3, 0.2, 0.2);
		for (int32 Number = 0; Number < PerString; ++Number)
		{
			const double Along = FMath::Lerp(0.7, 2.0, PerString == 1 ? 1.0 : static_cast<double>(Number) / (PerString - 1));
			const int32 Part = FMath::Min(FMath::FloorToInt32(Along), 1);
			FSLOrganPlace Fruit;
			Fruit.Stalk = FMath::Lerp(Line[Part], Line[Part + 1], Along - Part);
			Fruit.Direction = (RandomDirection() * 0.6 - FVector::UpVector).GetSafeNormal(UE_SMALL_NUMBER, -FVector::UpVector);
			Fruit.Up = Way;
			Fruit.LengthCm = Row.FlowerCm * Random(0.85, 1.1);
			Fruit.Limb = Limb;
			Fruit.Motion = FColor(ToByte(GetTrunkShare(Base)), ToByte(0.2), 0, Beat);
			Fruit.Flutter01 = 0.1;
			Fruit.Tone01 = Dice.Next();
			FSLOrganStamp::Add(Mesh, Flowers[FMath::FloorToInt32(Dice.Next() * Flowers.Num())], Fruit, Slots);
		}
	}
}
