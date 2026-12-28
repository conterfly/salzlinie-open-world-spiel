// Gras, Schilf, Farn, Kräuter und Bodendecker. Sie haben keine Kollision und weichen Füßen aus.

#include "SLPlantSource.h"

namespace
{
	/** So tief stecken Halme im Boden. */
	constexpr double RootCm = 3.0;

	/** Gras biegt sich als Ganzes: Stamm und Blatt bekommen denselben Anteil. */
	constexpr int32 BladeKindCount = 8;
}

FSLPlantMesh FSLPlantSource::GrowGrass()
{
	const double ReachCm = Row.WidthM * 50.0;
	TArray<FSLPlantOrgan> Kinds;
	for (int32 Kind = 0; Kind < BladeKindCount; ++Kind)
	{
		// Breite Halme sind gekielt, feine fast rund. Manche stehen steif, andere kippen über.
		FSLBladeForm Form;
		Form.Width = Row.LeafWidthFactor * Random(0.75, 1.25);
		Form.Belly01 = 0.22;
		Form.TipPower = 0.85;
		Form.FoldDeg = Random(18.0, 40.0);
		Form.CurlDeg = Row.LeafSagDeg * FMath::Lerp(0.15, 1.6, (Kind + Dice.Next()) / BladeKindCount);
		Form.Stalk = 0.0;
		Form.StepCount = 5;
		Kinds.Add(FSLPlantOrgans::MakeBlade(Form));
	}
	const FSLOrganSlots Slots = GetOneSlot(Row.Leaf);
	for (int32 Index = 0; Index < Row.LeafCount; ++Index)
	{
		const double Far01 = FMath::Sqrt((Index + 0.5) / Row.LeafCount);
		const double YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Index + Random(-25.0, 25.0));
		const FVector Out(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0);
		// Innen stehen die Halme aufrecht und sind am längsten.
		const double LeanRad = FMath::DegreesToRadians(Row.LeafOpenDeg * Far01 * Random(0.5, 1.25));
		FSLOrganPlace Blade;
		Blade.Stalk = Out * ReachCm * 0.42 * Far01 + RandomDirection() * FVector(1.0, 1.0, 0.0) * ReachCm * 0.06 - FVector(0.0, 0.0, RootCm);
		Blade.Direction = Out * FMath::Sin(LeanRad) + FVector(0.0, 0.0, FMath::Cos(LeanRad));
		Blade.Up = (FVector::UpVector * FMath::Sin(LeanRad) - Out * FMath::Cos(LeanRad)) + RandomDirection() * 0.35;
		// Kurze junge Halme füllen den Fuß.
		const double Young = Dice.Next();
		Blade.LengthCm = (HeightCm + RootCm) * FMath::Lerp(1.0, 0.7, Far01) * FMath::Lerp(0.35, 1.05, FMath::Sqrt(Young));
		Blade.Motion = FColor(0, 0, 0, ToByte(Dice.Next()));
		Blade.Flutter01 = 1.0;
		Blade.Tone01 = FMath::Clamp(0.25 + 0.5 * Far01 + Random(-0.25, 0.25), 0.0, 1.0);
		Blade.Outward = FVector::UpVector;
		Blade.Round01 = 0.45;
		FSLOrganStamp::Add(Mesh, Kinds[Index % BladeKindCount], Blade, Slots);
	}

	// Blühende Halme überragen das Büschel.
	const FSLOrganSlots FlowerSlots = GetSlots();
	const int32 StalkCount = Flowers.IsEmpty() ? 0 : FMath::Max(FMath::RoundToInt32(Row.FlowerShare01 * Row.LeafCount), 1);
	for (int32 Index = 0; Index < StalkCount; ++Index)
	{
		const double YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Index + Random(-40.0, 40.0));
		const double Far01 = FMath::Sqrt((Index + Dice.Next()) / StalkCount);
		const FVector Out(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0);
		const double TallCm = FMath::Max(HeightCm * Random(0.95, 1.3) - Row.FlowerCm * 0.5, HeightCm * 0.5);
		const double AsideCm = TallCm * FMath::Tan(FMath::DegreesToRadians(Row.LeafOpenDeg * 0.45 * Far01));
		const FVector Foot = Out * ReachCm * 0.3 * Far01 - FVector(0.0, 0.0, RootCm);
		const uint8 Beat = ToByte(Dice.Next());
		TArray<FVector> Line;
		for (int32 Step = 0; Step <= 4; ++Step)
		{
			const double Along01 = Step / 4.0;
			Line.Add(Foot + Out * AsideCm * Along01 * Along01 + FVector(0.0, 0.0, (TallCm + RootCm) * Along01));
		}
		AddStalk(MakeStalk(Row.Leaf, 0, Beat), Line, FMath::Clamp(HeightCm * 0.0024, 0.1, 0.6), FMath::Clamp(HeightCm * 0.0012, 0.06, 0.3), 0.0);
		FSLOrganPlace Flower;
		Flower.Stalk = Line.Last();
		Flower.Direction = (Line[4] - Line[3]).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		Flower.Direction = (Flower.Direction + Out * (Row.bFlowersHang ? 0.8 : 0.1)).GetSafeNormal();
		Flower.Up = -Out;
		Flower.LengthCm = Row.FlowerCm * Random(0.8, 1.15);
		Flower.Motion = FColor(ToByte(GetTrunkShare(Flower.Stalk)), 0, 0, Beat);
		Flower.Flutter01 = 0.4;
		Flower.Tone01 = Dice.Next();
		FSLOrganStamp::Add(Mesh, Flowers[Index % Flowers.Num()], Flower, FlowerSlots);
	}
	return MoveTemp(Mesh);
}

FSLPlantMesh FSLPlantSource::GrowRosette()
{
	const double ReachCm = Row.WidthM * 50.0;
	const bool bFern = Row.LeafForm == ESLLeafForm::Feather;
	const bool bDagger = Row.LeafForm == ESLLeafForm::Dagger;
	const bool bTrefoil = Row.LeafForm == ESLLeafForm::Trefoil;
	const FSLOrganSlots Slots = GetSlots();
	for (int32 Index = 0; Index < Row.LeafCount; ++Index)
	{
		const double Age01 = (Index + 0.5) / Row.LeafCount;
		const double YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Index + Random(-10.0, 10.0));
		const FVector Out(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0);
		if (bFern)
		{
			// Farnwedel sind kleine Palmwedel, die aus einem Trichter kommen.
			FSLFrond Frond;
			Frond.Base = Out * ReachCm * 0.05;
			Frond.YawRad = YawRad;
			Frond.RiseDeg = FMath::Lerp(84.0, 90.0 - Row.LeafOpenDeg, Age01) + Random(-6.0, 6.0);
			Frond.DroopDeg = Row.LeafSagDeg * Random(0.7, 1.3);
			Frond.LengthCm = Row.LeafCm * FMath::Lerp(0.6, 1.0, FMath::Sqrt(Age01)) * Random(0.85, 1.1);
			Frond.Look = Row.Leaf;
			AddFrond(Frond);
			continue;
		}
		if (bDagger)
		{
			// Agave: innen ein Kegel aus jungen Blättern, außen liegen die alten fast am Boden.
			const double OpenRad = FMath::DegreesToRadians(FMath::Lerp(6.0, Row.LeafOpenDeg, FMath::Pow(Age01, 0.75)) + Random(-3.0, 3.0));
			FSLOrganPlace Leaf;
			Leaf.Stalk = Out * ReachCm * 0.08 * Age01 + FVector(0.0, 0.0, HeightCm * 0.1 * (1.0 - Age01));
			// Jedes Blatt lässt sich einzeln abschneiden.
			Leaf.Limb = AddLimb(Leaf.Stalk);
			Leaf.Direction = Out * FMath::Sin(OpenRad) + FVector(0.0, 0.0, FMath::Cos(OpenRad));
			Leaf.Up = FVector::UpVector * FMath::Sin(OpenRad) - Out * FMath::Cos(OpenRad);
			Leaf.LengthCm = Row.LeafCm * FMath::Lerp(0.55, 1.0, FMath::Sin(UE_DOUBLE_PI * FMath::Min(Age01 + 0.15, 0.75))) * Random(0.93, 1.07);
			Leaf.Motion = FColor(0, 0, 0, ToByte(Dice.Next()));
			Leaf.Flutter01 = 0.05;
			Leaf.Tone01 = Dice.Next();
			FSLOrganStamp::Add(Mesh, Leaves[Index % Leaves.Num()], Leaf, Slots);
			continue;
		}
		// Kräuter: Triebe kriechen nach außen und tragen kurze Stiele mit Blättern.
		const double Far01 = FMath::Sqrt(Age01);
		const double UpCm = HeightCm * Random(0.35, 1.0) * FMath::Lerp(1.0, 0.7, Far01);
		const FVector Foot = Out * ReachCm * Far01 * Random(0.75, 1.0) * 0.9 - FVector(0.0, 0.0, 1.0);
		const FVector Head = Foot + Out * UpCm * Random(0.0, 0.5) + FVector(0.0, 0.0, UpCm);
		const uint8 Beat = ToByte(Dice.Next());
		if (bTrefoil)
		{
			const FVector Line[] = { Foot, FMath::Lerp(Foot, Head, 0.5) + Out * UpCm * 0.06, Head };
			AddStalk(MakeStalk(Row.Leaf, 0, Beat), Line, 0.07, 0.05, 0.0);
			FSLOrganPlace Leaf;
			Leaf.LengthCm = Row.LeafCm * Random(0.65, 1.15);
			// Der Stiel der Vorlage endet dort, wo die Blättchen sitzen.
			Leaf.Direction = (FVector::UpVector + Out * Random(0.0, 0.5) + RandomDirection() * 0.25).GetSafeNormal();
			Leaf.Stalk = Head - Leaf.Direction * Leaf.LengthCm * 0.75;
			Leaf.Up = Out;
			Leaf.Motion = FColor(ToByte(GetTrunkShare(Head)), 0, 0, Beat);
			Leaf.Flutter01 = 0.5;
			Leaf.Tone01 = Dice.Next();
			FSLOrganStamp::Add(Mesh, Leaves[Index % Leaves.Num()], Leaf, Slots);
			continue;
		}
		const FVector Direction = (Head - Foot).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		AddTwig(Foot, Direction, FMath::Max(UpCm, 1.5), 0, 0.0, 1.0, Direction);
	}

	if (!bTrefoil && !bDagger && !bFern)
	{
		// Blüten sitzen schon an den Trieben.
		return MoveTemp(Mesh);
	}
	const int32 StalkCount = Flowers.IsEmpty() ? 0 : FMath::RoundToInt32(Row.FlowerShare01 * (bDagger ? 1.0 : Row.LeafCount));
	for (int32 Index = 0; Index < StalkCount; ++Index)
	{
		const double YawRad = FMath::DegreesToRadians(GoldenTurnDeg * Index + 40.0);
		const FVector Out(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.0);
		const FVector Foot = bDagger ? FVector::ZeroVector : Out * ReachCm * 0.85 * FMath::Sqrt(Dice.Next());
		// Yuccas blühen mit hängenden Glocken dicht über den Blättern, Agaven hoch darüber.
		const double TallCm = bDagger ? HeightCm * (Row.bFlowersHang ? 1.75 : 2.6) : HeightCm * Random(1.0, 1.35);
		const FVector Bend = RandomDirection() * FVector(1.0, 1.0, 0.0) * TallCm * 0.1;
		const FVector Line[] = { Foot - FVector(0.0, 0.0, 1.0), Foot + Bend * 0.35 + FVector(0.0, 0.0, TallCm * 0.5), Foot + Bend + FVector(0.0, 0.0, TallCm) };
		const uint8 Beat = ToByte(Dice.Next());
		const double RadiusCm = bDagger ? TallCm * 0.016 : 0.08;
		AddStalk(MakeStalk(Row.Leaf, 0, Beat), Line, RadiusCm, RadiusCm * 0.6, 0.0);
		const int32 HeadCount = bDagger ? Row.FlowerCount : 1;
		for (int32 Number = 0; Number < HeadCount; ++Number)
		{
			const double Along01 = HeadCount == 1 ? 1.0 : FMath::Lerp(Row.bFlowersHang ? 0.45 : 0.55, 1.0, static_cast<double>(Number) / (HeadCount - 1));
			const double TurnRad = FMath::DegreesToRadians(GoldenTurnDeg * Number);
			const FVector Way = HeadCount == 1 ? FVector::UpVector : (FVector(FMath::Cos(TurnRad), FMath::Sin(TurnRad), 0.0) + FVector::UpVector * 0.35).GetSafeNormal();
			const FVector Start = FMath::Lerp(Line[1], Line[2], FMath::Clamp(Along01 * 2.0 - 1.0, 0.0, 1.0));
			FSLOrganPlace Flower;
			Flower.Stalk = Start;
			if (HeadCount > 1)
			{
				// Agavenblüten sitzen auf Seitenarmen, unten auf langen.
				const FVector Arm[] = { Start, Start + Way * TallCm * 0.17 * (1.15 - Along01) * Random(0.5, 1.1) + FVector(0.0, 0.0, 4.0) };
				AddStalk(MakeStalk(Row.Leaf, 0, Beat), Arm, RadiusCm * 0.28, RadiusCm * 0.16, 0.0);
				Flower.Stalk = Arm[1];
			}
			Flower.Direction = ((Row.bFlowersHang ? -FVector::UpVector : FVector::UpVector) + Way * 0.3 + RandomDirection() * 0.25).GetSafeNormal();
			Flower.Up = Out;
			Flower.LengthCm = Row.FlowerCm * Random(0.8, 1.12);
			Flower.Motion = FColor(ToByte(GetTrunkShare(Flower.Stalk)), 0, 0, Beat);
			Flower.Flutter01 = 0.3;
			Flower.Tone01 = Dice.Next();
			FSLOrganStamp::Add(Mesh, Flowers[(Index + Number) % Flowers.Num()], Flower, Slots);
		}
	}
	return MoveTemp(Mesh);
}
