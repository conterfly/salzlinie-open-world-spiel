#include "SLPlantOrgans.h"

#include "SLPlantNoise.h"

namespace
{
	double Random(FSLPlantDice& Dice, double Min, double Max)
	{
		return FMath::Lerp(Min, Max, Dice.Next());
	}

	/** Dreieck mit der Vorderseite nach Outward. */
	void AddTriangle(FSLPlantOrgan& Organ, int32 A, int32 B, int32 C, const FVector3f& Outward, ESLOrganPart Part)
	{
		const FVector3f& Corner = Organ.Points[A].Place;
		const FVector3f Cross = FVector3f::CrossProduct(Organ.Points[C].Place - Corner, Organ.Points[B].Place - Corner);
		const bool bFacesOut = FVector3f::DotProduct(Cross, Outward) >= 0.0f;
		Organ.Triangles.Add({ bFacesOut ? FIntVector(A, B, C) : FIntVector(A, C, B), Part });
	}

	int32 AddPoint(FSLPlantOrgan& Organ, const FVector& Place, double U, double V)
	{
		return Organ.Points.Add({ FVector3f(Place), FVector3f::UpVector, FVector2f(static_cast<float>(U), static_cast<float>(V)) });
	}

	/** Schmaler Streifen mit Spitze, z. B. eine Nadel. */
	void AddNeedle(FSLPlantOrgan& Organ, const FVector& Root, const FVector& Direction, double Length, double Width, const FVector& Up, ESLOrganPart Part)
	{
		const FVector Side = FVector::CrossProduct(Up, Direction).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector) * Width / 2.0;
		const int32 Left = AddPoint(Organ, Root - Side, 0.35, 0.05);
		const int32 Right = AddPoint(Organ, Root + Side, 0.65, 0.05);
		const int32 Tip = AddPoint(Organ, Root + Direction * Length, 0.5, 0.95);
		AddTriangle(Organ, Left, Right, Tip, FVector3f(Up), Part);
	}

	/** Schmale Raute, wirkt wie ein dünner runder Trieb. */
	void AddStrand(FSLPlantOrgan& Organ, const FVector& Root, const FVector& Direction, double Length, double Width, const FVector& Up)
	{
		const FVector Side = FVector::CrossProduct(Up, Direction).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector) * Width / 2.0;
		const FVector Middle = Root + Direction * Length * 0.35 + Up * Width * 0.3;
		const int32 Start = AddPoint(Organ, Root, 0.5, 0.05);
		const int32 Left = AddPoint(Organ, Middle - Side, 0.25, 0.4);
		const int32 Right = AddPoint(Organ, Middle + Side, 0.75, 0.4);
		const int32 Tip = AddPoint(Organ, Root + Direction * Length, 0.5, 0.95);
		AddTriangle(Organ, Start, Left, Right, FVector3f(Up), ESLOrganPart::Leaf);
		AddTriangle(Organ, Left, Tip, Right, FVector3f(Up), ESLOrganPart::Leaf);
	}

	/** Runder Körper auf der Achse. Bluntness 1 ist eine Kugel oder Olive, kleiner wird er zur Walze mit runden Enden. */
	void AddBody(FSLPlantOrgan& Organ, double From, double To, double Radius, int32 SideCount, int32 RingCount, double Bluntness, ESLOrganPart Part)
	{
		const int32 Start = AddPoint(Organ, FVector(From, 0.0, 0.0), 0.5, 0.0);
		for (int32 Ring = 1; Ring <= RingCount; ++Ring)
		{
			const double AlongRad = UE_DOUBLE_PI * Ring / (RingCount + 1);
			const double Along01 = (1.0 - FMath::Cos(AlongRad)) / 2.0;
			const double Half = Radius * FMath::Pow(FMath::Sin(AlongRad), Bluntness);
			for (int32 Side = 0; Side < SideCount; ++Side)
			{
				const double AngleRad = UE_DOUBLE_TWO_PI * Side / SideCount;
				AddPoint(Organ, FVector(FMath::Lerp(From, To, Along01), Half * FMath::Cos(AngleRad), Half * FMath::Sin(AngleRad)), static_cast<double>(Side) / SideCount, Along01);
			}
		}
		const int32 End = AddPoint(Organ, FVector(To, 0.0, 0.0), 0.5, 1.0);
		const FVector3f Middle(static_cast<float>((From + To) / 2.0), 0.0f, 0.0f);
		const auto GetPoint = [Start, SideCount](int32 Ring, int32 Side) { return Start + 1 + Ring * SideCount + Side % SideCount; };
		const auto GetOut = [&Organ, Middle](int32 Point) { return Organ.Points[Point].Place - Middle; };
		for (int32 Side = 0; Side < SideCount; ++Side)
		{
			AddTriangle(Organ, Start, GetPoint(0, Side), GetPoint(0, Side + 1), GetOut(GetPoint(0, Side)), Part);
			AddTriangle(Organ, End, GetPoint(RingCount - 1, Side), GetPoint(RingCount - 1, Side + 1), GetOut(GetPoint(RingCount - 1, Side)), Part);
			for (int32 Ring = 0; Ring + 1 < RingCount; ++Ring)
			{
				const FVector3f Outward = GetOut(GetPoint(Ring, Side));
				AddTriangle(Organ, GetPoint(Ring, Side), GetPoint(Ring, Side + 1), GetPoint(Ring + 1, Side), Outward, Part);
				AddTriangle(Organ, GetPoint(Ring, Side + 1), GetPoint(Ring + 1, Side + 1), GetPoint(Ring + 1, Side), Outward, Part);
			}
		}
	}
}

void FSLPlantOrgan::Append(const FSLPlantOrgan& Other, const FTransform& Place, ESLOrganPart Part)
{
	const int32 First = Points.Num();
	for (const FPoint& Point : Other.Points)
	{
		Points.Add({ FVector3f(Place.TransformPosition(FVector(Point.Place))), FVector3f(Place.TransformVectorNoScale(FVector(Point.Normal))), Point.Uv });
	}
	for (const FTriangle& Triangle : Other.Triangles)
	{
		Triangles.Add({ FIntVector(Triangle.Corners.X + First, Triangle.Corners.Y + First, Triangle.Corners.Z + First), Part == ESLOrganPart::Count ? Triangle.Part : Part });
	}
}

void FSLPlantOrgan::Append(const FSLPlantOrgan& Other, const FTransform& Place)
{
	Append(Other, Place, ESLOrganPart::Count);
}

void FSLPlantOrgan::UpdateNormals()
{
	TArray<FVector3f> Sums;
	Sums.Init(FVector3f::ZeroVector, Points.Num());
	for (const FTriangle& Triangle : Triangles)
	{
		const FVector3f& A = Points[Triangle.Corners.X].Place;
		const FVector3f Cross = FVector3f::CrossProduct(Points[Triangle.Corners.Z].Place - A, Points[Triangle.Corners.Y].Place - A);
		for (const int32 Corner : { Triangle.Corners.X, Triangle.Corners.Y, Triangle.Corners.Z })
		{
			Sums[Corner] += Cross;
		}
	}
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		Points[Index].Normal = Sums[Index].GetSafeNormal(UE_SMALL_NUMBER * UE_SMALL_NUMBER, FVector3f::UpVector);
	}
}

FSLPlantOrgan FSLPlantOrgans::MakeBlade(const FSLBladeForm& Form)
{
	FSLPlantOrgan Organ;
	// Die Mittelrippe ist ein Bogen: Jede Stufe neigt sich etwas weiter.
	const auto GetRib = [&Form](double Along01)
	{
		const double CurlRad = FMath::DegreesToRadians(Form.CurlDeg);
		if (FMath::Abs(CurlRad) < 0.01)
		{
			return FVector(Along01, 0.0, 0.0);
		}
		const double Angle = CurlRad * Along01;
		return FVector(FMath::Sin(Angle) / CurlRad, 0.0, (FMath::Cos(Angle) - 1.0) / CurlRad);
	};
	const auto GetHalfWidth = [&Form](double Blade01)
	{
		const double Shape = Blade01 < Form.Belly01
			? FMath::Pow(FMath::Sin(UE_DOUBLE_HALF_PI * Blade01 / Form.Belly01), 0.8)
			: FMath::Pow(FMath::Cos(UE_DOUBLE_HALF_PI * (Blade01 - Form.Belly01) / (1.0 - Form.Belly01)), Form.TipPower);
		return Form.Width / 2.0 * Shape;
	};
	const double Fold = FMath::Tan(FMath::DegreesToRadians(Form.FoldDeg));

	int32 LastRib = AddPoint(Organ, FVector::ZeroVector, 0.5, 0.0);
	if (Form.Stalk > 0.0)
	{
		// Der Stiel ist ein schmales Dreieck, das am Blattgrund endet.
		const FVector Base = GetRib(Form.Stalk);
		const int32 End = AddPoint(Organ, Base, 0.5, 0.02);
		const int32 Aside = AddPoint(Organ, FVector(0.0, 0.025, 0.0), 0.52, 0.0);
		AddTriangle(Organ, LastRib, Aside, End, FVector3f::UpVector, ESLOrganPart::Leaf);
		LastRib = End;
	}
	int32 LastLeft = LastRib;
	int32 LastRight = LastRib;
	for (int32 Step = 1; Step <= Form.StepCount + 1; ++Step)
	{
		const double Step01 = static_cast<double>(Step) / (Form.StepCount + 1);
		const double Blade01 = Form.bRoundTip ? FMath::Sin(UE_DOUBLE_HALF_PI * Step01) : Step01;
		const FVector Rib = GetRib(FMath::Lerp(Form.Stalk, 1.0, Blade01));
		const int32 Middle = AddPoint(Organ, Rib, 0.5, Blade01);
		if (Step == Form.StepCount + 1)
		{
			AddTriangle(Organ, LastRib, LastLeft, Middle, FVector3f::UpVector, ESLOrganPart::Leaf);
			AddTriangle(Organ, LastRib, Middle, LastRight, FVector3f::UpVector, ESLOrganPart::Leaf);
			break;
		}
		const double HalfWidth = GetHalfWidth(Blade01);
		const double WaveUp = Form.Wave * Form.Width * (Step % 2 == 0 ? 1.0 : -1.0);
		const double SideU = 0.5 * HalfWidth / (Form.Width / 2.0);
		const int32 Left = AddPoint(Organ, Rib + FVector(0.0, -HalfWidth, HalfWidth * Fold + WaveUp), 0.5 - SideU, Blade01);
		const int32 Right = AddPoint(Organ, Rib + FVector(0.0, HalfWidth, HalfWidth * Fold - WaveUp), 0.5 + SideU, Blade01);
		AddTriangle(Organ, LastRib, Left, Middle, FVector3f::UpVector, ESLOrganPart::Leaf);
		AddTriangle(Organ, LastRib, Middle, Right, FVector3f::UpVector, ESLOrganPart::Leaf);
		if (LastLeft != LastRib)
		{
			AddTriangle(Organ, LastRib, LastLeft, Left, FVector3f::UpVector, ESLOrganPart::Leaf);
			AddTriangle(Organ, LastRib, Right, LastRight, FVector3f::UpVector, ESLOrganPart::Leaf);
		}
		LastRib = Middle;
		LastLeft = Left;
		LastRight = Right;
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeFarBlade(const FSLBladeForm& Form)
{
	FSLPlantOrgan Organ;
	const double CurlSlope = FMath::Tan(FMath::DegreesToRadians(Form.CurlDeg)) * 0.5;
	const auto AddRim = [&Organ, &Form, CurlSlope](double Along01, double Side)
	{
		return AddPoint(Organ, FVector(Along01, Side * Form.Width * 0.5, -CurlSlope * Along01 * Along01), 0.5 + Side * 0.5, Along01);
	};
	const double LowShare = FMath::Lerp(0.12, 0.62, Form.Belly01);
	const int32 Root = AddRim(0.0, 0.0);
	const int32 LowLeft = AddRim(LowShare, -0.95);
	const int32 LowRight = AddRim(LowShare, 0.95);
	const int32 HighLeft = AddRim(LowShare + 0.33, -0.82);
	const int32 HighRight = AddRim(LowShare + 0.33, 0.82);
	const int32 Tip = AddRim(1.0, 0.0);
	AddTriangle(Organ, Root, LowLeft, LowRight, FVector3f::UpVector, ESLOrganPart::Leaf);
	AddTriangle(Organ, LowLeft, HighLeft, HighRight, FVector3f::UpVector, ESLOrganPart::Leaf);
	AddTriangle(Organ, LowLeft, HighRight, LowRight, FVector3f::UpVector, ESLOrganPart::Leaf);
	AddTriangle(Organ, HighLeft, Tip, HighRight, FVector3f::UpVector, ESLOrganPart::Leaf);
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeLobedLeaf(FSLPlantDice& Dice, bool bFar)
{
	// Umriss als Winkel und Abstand vom Blattgrund, eine Hälfte. Der mittlere Lappen ist der längste.
	struct FRim
	{
		double AngleDeg;
		double Radius;
	};
	static constexpr FRim FineRim[] = {
		{ 0.0, 1.0 }, { 9.0, 0.74 }, { 15.0, 0.72 }, { 24.0, 0.45 }, { 37.0, 0.62 }, { 45.0, 0.86 }, { 57.0, 0.62 }, { 72.0, 0.36 }, { 88.0, 0.5 }, { 101.0, 0.55 }, { 122.0, 0.24 }
	};
	static constexpr FRim FarRim[] = { { 0.0, 1.0 }, { 23.0, 0.52 }, { 45.0, 0.86 }, { 70.0, 0.42 }, { 100.0, 0.56 } };
	const TConstArrayView<FRim> HalfRim = bFar ? TConstArrayView<FRim>(FarRim) : TConstArrayView<FRim>(FineRim);
	constexpr double StalkShare = 0.24;
	constexpr double BladeShare = 1.0 - StalkShare;
	FSLPlantOrgan Organ;
	const int32 Root = AddPoint(Organ, FVector::ZeroVector, 0.5, 0.0);
	const int32 Aside = AddPoint(Organ, FVector(0.0, 0.02, 0.0), 0.51, 0.0);
	const FVector Base(StalkShare, 0.0, 0.0);
	const int32 Heart = AddPoint(Organ, Base, 0.5, 0.1);
	AddTriangle(Organ, Root, Aside, Heart, FVector3f::UpVector, ESLOrganPart::Leaf);

	const double FoldDeg = Random(Dice, 6.0, 18.0);
	const double SagPower = Random(Dice, 0.1, 0.32);
	TArray<int32> Rim;
	const int32 HalfCount = HalfRim.Num();
	for (int32 Index = -(HalfCount - 1); Index < HalfCount; ++Index)
	{
		const FRim& Point = HalfRim[FMath::Abs(Index)];
		const double AngleRad = FMath::DegreesToRadians(Index < 0 ? -Point.AngleDeg : Point.AngleDeg);
		const double Radius = Point.Radius * BladeShare * Random(Dice, 0.94, 1.04);
		const double X = Radius * FMath::Cos(AngleRad);
		const double Y = Radius * FMath::Sin(AngleRad);
		// Lappen hängen an den Enden, die Buchten dazwischen stehen höher.
		const double Z = FMath::Abs(Y) * FMath::Tan(FMath::DegreesToRadians(FoldDeg)) - SagPower * Radius * Radius;
		Rim.Add(AddPoint(Organ, Base + FVector(X, Y, Z), 0.5 + Y / 1.4, 0.1 + 0.85 * (X + 0.2) / (BladeShare + 0.2)));
	}
	for (int32 Index = 0; Index + 1 < Rim.Num(); ++Index)
	{
		AddTriangle(Organ, Heart, Rim[Index], Rim[Index + 1], FVector3f::UpVector, ESLOrganPart::Leaf);
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeSucculent(double Width, double CurlDeg)
{
	FSLPlantOrgan Organ;
	constexpr int32 StepCount = 4;
	const double Bend = FMath::Tan(FMath::DegreesToRadians(CurlDeg)) * 0.5;
	int32 Last[3] = {};
	const int32 Tip = AddPoint(Organ, FVector(1.0, 0.0, -Bend), 0.5, 1.0);
	for (int32 Step = 0; Step < StepCount; ++Step)
	{
		const double Along01 = static_cast<double>(Step) / StepCount;
		const double Half = Width * 0.5 * (0.7 + 0.6 * Along01 - Along01 * Along01);
		const FVector Middle(Along01, 0.0, -Bend * Along01 * Along01);
		// Oben eine flache Seite, unten der Kiel
		const int32 Ring[3] = {
			AddPoint(Organ, Middle + FVector(0.0, -Half, Half * 0.55), 0.0, Along01),
			AddPoint(Organ, Middle + FVector(0.0, Half, Half * 0.55), 1.0, Along01),
			AddPoint(Organ, Middle + FVector(0.0, 0.0, -Half), 0.5, Along01) };
		const FVector3f Outward[3] = { FVector3f(0.0f, 0.0f, 1.0f), FVector3f(0.0f, 1.0f, -0.6f), FVector3f(0.0f, -1.0f, -0.6f) };
		for (int32 Side = 0; Step > 0 && Side < 3; ++Side)
		{
			const int32 Next = (Side + 1) % 3;
			AddTriangle(Organ, Last[Side], Last[Next], Ring[Next], Outward[Side], ESLOrganPart::Leaf);
			AddTriangle(Organ, Last[Side], Ring[Next], Ring[Side], Outward[Side], ESLOrganPart::Leaf);
		}
		for (int32 Side = 0; Step + 1 == StepCount && Side < 3; ++Side)
		{
			AddTriangle(Organ, Ring[Side], Ring[(Side + 1) % 3], Tip, Outward[Side], ESLOrganPart::Leaf);
		}
		for (int32 Side = 0; Side < 3; ++Side)
		{
			Last[Side] = Ring[Side];
		}
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeSword(FSLPlantDice& Dice, const FSLSwordForm& Form)
{
	/** Querschnitt von Rand zu Rand über die Oberseite und unten zurück: Seite, Höhe der Rinne, Anteil der Dicke. */
	static constexpr double Section[][3] = { { -1.0, 0.42, 0.0 }, { -0.55, 0.13, 0.0 }, { 0.0, 0.0, 0.0 }, { 0.55, 0.13, 0.0 },
		{ 1.0, 0.42, 0.0 }, { 0.62, 0.13, 0.78 }, { 0.0, 0.0, 1.0 }, { -0.62, 0.13, 0.78 } };
	constexpr int32 SectionCount = UE_ARRAY_COUNT(Section);
	FSLPlantOrgan Organ;
	const double CurlRad = FMath::DegreesToRadians(Form.CurlDeg);
	const auto GetRib = [CurlRad](double Along01)
	{
		return FMath::Abs(CurlRad) < 0.01 ? FVector(Along01, 0.0, 0.0)
			: FVector(FMath::Sin(CurlRad * Along01) / CurlRad, 0.0, (FMath::Cos(CurlRad * Along01) - 1.0) / CurlRad);
	};
	const auto GetHalfWidth = [&Form](double Blade01)
	{
		const double Shape = Blade01 < Form.Belly01 ? FMath::Lerp(Form.Base01, 1.0, FMath::Sin(UE_DOUBLE_HALF_PI * Blade01 / Form.Belly01))
			: FMath::Pow(FMath::Cos(UE_DOUBLE_HALF_PI * (Blade01 - Form.Belly01) / (1.0 - Form.Belly01)), 1.15);
		return Form.Width / 2.0 * FMath::Max(Shape, 0.06);
	};
	const auto GetCorner = [&](double Blade01, int32 Corner)
	{
		const double HalfWidth = GetHalfWidth(Blade01);
		// Am Grund ist das Blatt am dicksten.
		const double Deep = FMath::Min(Form.Width * Form.Thickness * FMath::Lerp(1.25, 0.5, Blade01), HalfWidth * 1.4);
		return GetRib(Blade01 * (1.0 - Form.Spine)) + FVector(0.0, Section[Corner][0] * HalfWidth, Section[Corner][1] * HalfWidth - Section[Corner][2] * Deep);
	};
	for (int32 Step = 0; Step <= Form.StepCount; ++Step)
	{
		const double Blade01 = static_cast<double>(Step) / Form.StepCount;
		for (int32 Corner = 0; Corner < SectionCount; ++Corner)
		{
			AddPoint(Organ, GetCorner(Blade01, Corner), 0.5 + Section[Corner][0] * 0.48, Blade01);
		}
	}
	for (int32 Step = 0; Step < Form.StepCount; ++Step)
	{
		for (int32 Corner = 0; Corner < SectionCount; ++Corner)
		{
			const int32 Next = (Corner + 1) % SectionCount;
			const int32 A = Step * SectionCount + Corner;
			const int32 B = Step * SectionCount + Next;
			// Die ersten vier Streifen bilden die Oberseite.
			const FVector3f Outward = Corner < 4 ? FVector3f::UpVector : -FVector3f::UpVector;
			AddTriangle(Organ, A, B, A + SectionCount, Outward, ESLOrganPart::Leaf);
			AddTriangle(Organ, B, B + SectionCount, A + SectionCount, Outward, ESLOrganPart::Leaf);
		}
	}
	// Der Dorn hat eigene Punkte, damit seine Farbe nicht ins Blatt läuft.
	constexpr int32 SpineSideCount = 5;
	const FVector Root = GetRib(1.0 - Form.Spine * 1.6);
	const FVector End = GetRib(1.0);
	const int32 SpineStart = Organ.Points.Num();
	for (int32 Side = 0; Side < SpineSideCount; ++Side)
	{
		const double AngleRad = UE_DOUBLE_TWO_PI * Side / SpineSideCount;
		AddPoint(Organ, Root + FVector(0.0, FMath::Cos(AngleRad), FMath::Sin(AngleRad)) * GetHalfWidth(1.0) * 1.7, 0.5, 0.0);
	}
	const int32 Tip = AddPoint(Organ, End, 0.5, 1.0);
	for (int32 Side = 0; Side < SpineSideCount; ++Side)
	{
		const double AngleRad = UE_DOUBLE_TWO_PI * (Side + 0.5) / SpineSideCount;
		const FVector3f Outward(0.0f, static_cast<float>(FMath::Cos(AngleRad)), static_cast<float>(FMath::Sin(AngleRad)));
		AddTriangle(Organ, SpineStart + Side, SpineStart + (Side + 1) % SpineSideCount, Tip, Outward, ESLOrganPart::Core);
	}
	for (int32 Number = 0; Number < Form.ToothCount * 2; ++Number)
	{
		const double Side = Number % 2 == 0 ? 1.0 : -1.0;
		const double Blade01 = FMath::Lerp(0.12, 0.93, (Number / 2 + Random(Dice, 0.2, 0.8)) / Form.ToothCount);
		const FVector Edge = GetCorner(Blade01, Side < 0.0 ? 0 : 4);
		// Die Zähne sind Haken, die zum Blattgrund zeigen.
		const FVector Way = FVector(Random(Dice, -0.7, -0.1), Side, 0.3).GetSafeNormal();
		const double Length = Form.Tooth * Random(Dice, 0.7, 1.2);
		AddNeedle(Organ, Edge - FVector(0.0, Side * Form.Tooth * 0.12, 0.0), Way, Length, Length * 0.75, FVector::UpVector, ESLOrganPart::Core);
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeTrefoil(FSLPlantDice& Dice)
{
	FSLBladeForm Form;
	Form.Width = 0.92;
	Form.Belly01 = 0.62;
	Form.TipPower = 0.5;
	Form.StepCount = 5;
	Form.bRoundTip = true;
	Form.FoldDeg = 12.0;
	Form.CurlDeg = 22.0;
	Form.Stalk = 0.03;
	constexpr double LeafShare = 0.5;
	FSLPlantOrgan Organ;
	for (int32 Leaf = 0; Leaf < 3; ++Leaf)
	{
		const double Turn = 120.0 * Leaf + FMath::Lerp(-9.0, 9.0, Dice.Next());
		// Die Blätter liegen quer zum Stiel. X der Vorlage läuft den Stiel entlang.
		const FRotator Tilt(FMath::Lerp(-6.0, 16.0, Dice.Next()), Turn, 0.0);
		const FQuat ToStalk = FQuat(FVector::RightVector, UE_DOUBLE_HALF_PI);
		Organ.Append(MakeBlade(Form), FTransform(ToStalk * Tilt.Quaternion(), FVector(1.0 - LeafShare * 0.5, 0.0, 0.0), FVector(LeafShare)));
	}
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeNeedles(FSLPlantDice& Dice, int32 NeedleCount, double ThicknessShare, double OpenDeg)
{
	FSLPlantOrgan Organ;
	for (int32 Index = 0; Index < NeedleCount; ++Index)
	{
		const double AngleRad = FMath::DegreesToRadians(137.508 * Index);
		const double OpenRad = FMath::DegreesToRadians(OpenDeg * Random(Dice, 0.55, 1.2));
		const FVector Out(0.0, FMath::Cos(AngleRad), FMath::Sin(AngleRad));
		const FVector Direction = FVector(FMath::Cos(OpenRad), 0.0, 0.0) + Out * FMath::Sin(OpenRad);
		const FVector Up = (Out + FVector(-0.6, 0.0, 0.0)).GetSafeNormal();
		AddNeedle(Organ, FVector(0.0, 0.0, 0.0), Direction, Random(Dice, 0.8, 1.0), ThicknessShare, Up, ESLOrganPart::Leaf);
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeSpray(FSLPlantDice& Dice, int32 SideCount, double ThicknessShare, double Flatness01, bool bForks)
{
	FSLPlantOrgan Organ;
	AddStrand(Organ, FVector::ZeroVector, FVector::ForwardVector, 1.0, ThicknessShare * 1.3, FVector::UpVector);
	for (int32 Index = 0; Index < SideCount; ++Index)
	{
		const double Along01 = (Index + 0.6) / (SideCount + 0.6);
		const double Side = Index % 2 == 0 ? 1.0 : -1.0;
		const double LiftRad = (1.0 - Flatness01) * FMath::DegreesToRadians(137.508 * Index) + Random(Dice, -0.25, 0.25);
		const FVector Out(0.0, Side * FMath::Cos(LiftRad), FMath::Sin(LiftRad));
		const FVector Direction = (FVector(Random(Dice, 0.75, 1.05), 0.0, 0.0) + Out * 0.75).GetSafeNormal();
		const double Length = FMath::Lerp(0.55, 0.16, Along01) * Random(Dice, 0.8, 1.15);
		const FVector Up = (FVector::UpVector - Direction * Direction.Z).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		AddStrand(Organ, FVector(Along01 * 0.92, 0.0, 0.0), Direction, Length, ThicknessShare, Up);
		if (bForks && Length > 0.3)
		{
			const FVector Fork = (Direction + FVector(0.5, 0.0, 0.0) + Out * Random(Dice, -0.3, 0.5)).GetSafeNormal();
			AddStrand(Organ, FVector(Along01 * 0.92, 0.0, 0.0) + Direction * Length * 0.45, Fork, Length * 0.55, ThicknessShare * 0.9, Up);
		}
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeFlower(FSLPlantDice& Dice, int32 PetalCount, double PetalWidth, double CupDeg, double CoreShare, int32 StepCount)
{
	FSLBladeForm Form;
	Form.Width = PetalWidth;
	Form.Belly01 = 0.62;
	// Runde Blütenblätter brauchen mehr Stufen als spitze.
	Form.TipPower = StepCount > 2 ? 0.45 : 0.7;
	Form.FoldDeg = 8.0;
	Form.CurlDeg = 35.0;
	Form.Stalk = 0.0;
	Form.StepCount = StepCount;
	FSLPlantOrgan Organ;
	for (int32 Index = 0; Index < PetalCount; ++Index)
	{
		Form.Wave = Random(Dice, 0.0, 0.08);
		const double AngleRad = UE_DOUBLE_TWO_PI * (Index + Random(Dice, -0.08, 0.08)) / PetalCount;
		const double CupRad = FMath::DegreesToRadians(CupDeg + Random(Dice, -8.0, 8.0));
		const FVector Out(0.0, FMath::Cos(AngleRad), FMath::Sin(AngleRad));
		const FVector Direction = Out * FMath::Cos(CupRad) + FVector::ForwardVector * FMath::Sin(CupRad);
		const FVector Up = (FVector::ForwardVector - Direction * Direction.X).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		// Reihum liegt jedes Blütenblatt etwas über dem vorigen.
		const FVector Root = Out * CoreShare * 0.5 + FVector(0.01 * (Index % 2), 0.0, 0.0);
		Organ.Append(StepCount == 0 ? MakeFarBlade(Form) : MakeBlade(Form), FTransform(FRotationMatrix::MakeFromXZ(Direction, Up).ToQuat(), Root, FVector(0.5 * Random(Dice, 0.9, 1.05))), ESLOrganPart::Flower);
	}
	if (CoreShare > 0.0)
	{
		const int32 SideCount = StepCount == 0 ? 3 : 6;
		const int32 Tip = AddPoint(Organ, FVector(CoreShare * 0.55, 0.0, 0.0), 0.5, 0.5);
		const int32 First = Organ.Points.Num();
		for (int32 Side = 0; Side < SideCount; ++Side)
		{
			const double AngleRad = UE_DOUBLE_TWO_PI * Side / SideCount;
			AddPoint(Organ, FVector(CoreShare * 0.15, FMath::Cos(AngleRad) * CoreShare * 0.5, FMath::Sin(AngleRad) * CoreShare * 0.5), 0.5, 0.2);
		}
		for (int32 Side = 0; Side < SideCount; ++Side)
		{
			AddTriangle(Organ, Tip, First + Side, First + (Side + 1) % SideCount, FVector3f::ForwardVector, ESLOrganPart::Core);
		}
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeBlossom(FSLPlantDice& Dice, int32 PetalCount, double PetalWidth, double CupDeg, double CoreShare, double ColumnLength)
{
	constexpr int32 RingCount = 6;
	constexpr int32 SideCount = 8;
	const double HalfAngleRad = FMath::Atan(PetalWidth);
	FSLPlantOrgan Organ;
	for (int32 Petal = 0; Petal < PetalCount; ++Petal)
	{
		FSLPlantOrgan Fan;
		const double Curl = Random(Dice, 0.1, 0.3);
		const double Ruffle = Random(Dice, 0.02, 0.055);
		const double Phase = Random(Dice, 0.0, UE_DOUBLE_TWO_PI);
		const int32 Root = AddPoint(Fan, FVector::ZeroVector, 0.5, 0.02);
		for (int32 Ring = 1; Ring <= RingCount; ++Ring)
		{
			const double Along01 = static_cast<double>(Ring) / RingCount;
			for (int32 Side = 0; Side <= SideCount; ++Side)
			{
				const double Across = 2.0 * Side / SideCount - 1.0;
				const double AngleRad = HalfAngleRad * Across * FMath::Lerp(0.85, 1.0, Along01);
				// Die Ecken des Fächers sind rund, der Rand ist etwas unregelmäßig.
				const double Radius = Along01 * (1.0 - 0.3 * FMath::Pow(FMath::Abs(Across), 3.0) + 0.02 * Along01 * FMath::Sin(9.0 * Across + Phase));
				const double Wave = Ruffle * FMath::Pow(Along01, 3.0) * FMath::Sin(6.0 * Across + Phase * 2.0);
				const double Z = 0.28 * AngleRad * AngleRad * Radius - Curl * Radius * Radius + Wave;
				AddPoint(Fan, FVector(Radius * FMath::Cos(AngleRad), Radius * FMath::Sin(AngleRad), Z), 0.5 + 0.48 * Across * Along01, FMath::Lerp(0.05, 0.98, Along01));
			}
		}
		const auto GetPoint = [Root](int32 Ring, int32 Side) { return Root + 1 + (Ring - 1) * (SideCount + 1) + Side; };
		for (int32 Side = 0; Side < SideCount; ++Side)
		{
			AddTriangle(Fan, Root, GetPoint(1, Side), GetPoint(1, Side + 1), FVector3f::UpVector, ESLOrganPart::Flower);
			for (int32 Ring = 1; Ring < RingCount; ++Ring)
			{
				AddTriangle(Fan, GetPoint(Ring, Side), GetPoint(Ring + 1, Side), GetPoint(Ring + 1, Side + 1), FVector3f::UpVector, ESLOrganPart::Flower);
				AddTriangle(Fan, GetPoint(Ring, Side), GetPoint(Ring + 1, Side + 1), GetPoint(Ring, Side + 1), FVector3f::UpVector, ESLOrganPart::Flower);
			}
		}
		const double AngleRad = UE_DOUBLE_TWO_PI * (Petal + Random(Dice, -0.07, 0.07)) / PetalCount;
		const double CupRad = FMath::DegreesToRadians(CupDeg + Random(Dice, -7.0, 7.0));
		const FVector Out(0.0, FMath::Cos(AngleRad), FMath::Sin(AngleRad));
		const FVector Direction = Out * FMath::Cos(CupRad) + FVector::ForwardVector * FMath::Sin(CupRad);
		const FVector Up = (FVector::ForwardVector - Direction * Direction.X).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		// Reihum liegt jedes Blütenblatt etwas über dem vorigen.
		const FVector Place = Out * CoreShare * 0.35 + FVector(0.015 * (Petal % 3), 0.0, 0.0);
		Organ.Append(Fan, FTransform(FRotationMatrix::MakeFromXZ(Direction, Up).ToQuat(), Place, FVector(0.5 * Random(Dice, 0.92, 1.05))));
	}

	AddBody(Organ, /*From*/ -0.03, FMath::Max(ColumnLength, CoreShare * 0.6), ColumnLength > 0.0 ? 0.022 : CoreShare * 0.3, /*SideCount*/ 7, /*RingCount*/ 4, /*Bluntness*/ 0.7, ESLOrganPart::Core);
	const int32 ThreadCount = ColumnLength > 0.0 ? 34 : 26;
	for (int32 Index = 0; Index < ThreadCount; ++Index)
	{
		const double AngleRad = FMath::DegreesToRadians(137.508 * Index);
		const FVector Out(0.0, FMath::Cos(AngleRad), FMath::Sin(AngleRad));
		// Beim Hibiskus stehen die Staubfäden rund um das Ende der Säule, sonst um die Mitte.
		const FVector Start = ColumnLength > 0.0 ? FVector(ColumnLength * FMath::Lerp(0.5, 0.98, (Index + 0.5) / ThreadCount), 0.0, 0.0) : Out * CoreShare * 0.2;
		const FVector Way = (Out * Random(Dice, 0.5, 1.0) + FVector(ColumnLength > 0.0 ? 0.35 : 1.3, 0.0, 0.0)).GetSafeNormal();
		const double Length = ColumnLength > 0.0 ? Random(Dice, 0.05, 0.075) : CoreShare * Random(Dice, 0.7, 1.05);
		AddNeedle(Organ, Start, Way, Length, 0.012, Out, ESLOrganPart::Core);
		AddNeedle(Organ, Start + Way * Length * 0.86, Way, 0.035, 0.028, Out, ESLOrganPart::Core);
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeHead(FSLPlantDice& Dice, int32 PetalCount)
{
	FSLPlantOrgan Organ;
	const FVector Middle(0.5, 0.0, 0.0);
	AddBody(Organ, /*From*/ 0.3, /*To*/ 0.72, /*Radius*/ 0.2, /*SideCount*/ 7, /*RingCount*/ 3, /*Bluntness*/ 1.0, ESLOrganPart::Flower);
	for (int32 Index = 0; Index < PetalCount; ++Index)
	{
		// Gleichmäßig auf der Kugel, unten bleibt Platz für den Stiel.
		const double Along = FMath::Lerp(-0.86, 1.0, (Index + 0.5) / PetalCount);
		const double AngleRad = FMath::DegreesToRadians(137.508 * Index);
		const double Aside = FMath::Sqrt(1.0 - Along * Along);
		const FVector Out(0.0, FMath::Cos(AngleRad), FMath::Sin(AngleRad));
		const FVector Way = (FVector(Along, 0.0, 0.0) + Out * Aside + FVector(Along < -0.2 ? -0.25 : 0.3, 0.0, 0.0)).GetSafeNormal();
		const FVector Side = FVector::CrossProduct(Way, Out).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		const FVector Up = FVector::CrossProduct(Side, Way).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		// Jede kleine Blüte ist gefaltet wie ein Schiffchen: zwei schmale Flächen mit gemeinsamem Rücken.
		const double Length = Random(Dice, 0.32, 0.4);
		const FVector Root = Middle + Way * 0.1;
		const int32 Start = AddPoint(Organ, Root, 0.5, 0.05);
		const int32 Left = AddPoint(Organ, Root + Way * Length * 0.6 + Side * 0.075 - Up * 0.035, 0.2, 0.6);
		const int32 Right = AddPoint(Organ, Root + Way * Length * 0.6 - Side * 0.075 - Up * 0.035, 0.8, 0.6);
		const int32 Tip = AddPoint(Organ, Root + Way * Length + Up * 0.02, 0.5, 0.95);
		AddTriangle(Organ, Start, Left, Tip, FVector3f(Up + Side), ESLOrganPart::Flower);
		AddTriangle(Organ, Start, Tip, Right, FVector3f(Up - Side), ESLOrganPart::Flower);
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeSpike(FSLPlantDice& Dice, int32 PetalCount, double RadiusShare, double OpenDeg, double GrainWidth)
{
	FSLPlantOrgan Organ;
	for (int32 Index = 0; Index < PetalCount; ++Index)
	{
		const double Along01 = (Index + 0.5) / PetalCount;
		const double AngleRad = FMath::DegreesToRadians(137.508 * Index);
		const double OpenRad = FMath::DegreesToRadians(OpenDeg * Random(Dice, 0.7, 1.2));
		const FVector Out(0.0, FMath::Cos(AngleRad), FMath::Sin(AngleRad));
		const FVector Direction = FVector(FMath::Cos(OpenRad), 0.0, 0.0) + Out * FMath::Sin(OpenRad);
		// Der Kolben ist in der Mitte am dicksten.
		const double Length = 1.8 * RadiusShare * (0.45 + 0.55 * FMath::Sin(UE_DOUBLE_PI * FMath::Lerp(0.12, 0.92, Along01))) * Random(Dice, 0.8, 1.15);
		AddNeedle(Organ, FVector(Along01 * 0.95, 0.0, 0.0), Direction, Length, Length * GrainWidth, (Out - Direction * FVector::DotProduct(Out, Direction)).GetSafeNormal(UE_SMALL_NUMBER, Out), ESLOrganPart::Flower);
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakePanicle(FSLPlantDice& Dice, int32 GrainCount, double GrainLength, double Reach)
{
	FSLPlantOrgan Organ;
	AddNeedle(Organ, FVector::ZeroVector, FVector::ForwardVector, 0.97, 0.008, FVector::UpVector, ESLOrganPart::Leaf);
	for (int32 Index = 0; Index < GrainCount; ++Index)
	{
		const double Along01 = (Index + 0.5) / GrainCount;
		const double AngleRad = FMath::DegreesToRadians(137.508 * Index);
		const FVector Out(0.0, FMath::Cos(AngleRad), FMath::Sin(AngleRad));
		// Unten stehen die Ästchen weit ab, zur Spitze hin werden sie kurz.
		const double Arm = Reach * FMath::Lerp(1.0, 0.15, Along01) * Random(Dice, 0.35, 1.1);
		const FVector Root(Along01 * 0.92, 0.0, 0.0);
		const FVector Way = (FVector(Random(Dice, 0.5, 1.1), 0.0, 0.0) + Out).GetSafeNormal();
		const FVector Aside = FVector::CrossProduct(Way, Out).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		AddNeedle(Organ, Root, Way, Arm, 0.006, Aside, ESLOrganPart::Leaf);
		const FVector Grain = (Way + FVector(0.3, 0.0, 0.0) + Out * Random(Dice, -0.6, 0.6)).GetSafeNormal(UE_SMALL_NUMBER, Way);
		const FVector Up = (Out - Grain * FVector::DotProduct(Out, Grain)).GetSafeNormal(UE_SMALL_NUMBER, Aside);
		AddNeedle(Organ, Root + Way * Arm * 0.9, Grain, GrainLength * Random(Dice, 0.8, 1.2), GrainLength * 0.34, Up, ESLOrganPart::Flower);
	}
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeFruit(double RadiusShare, int32 SideCount)
{
	FSLPlantOrgan Organ;
	AddBody(Organ, /*From*/ 0.0, /*To*/ 1.0, RadiusShare, SideCount, /*RingCount*/ 3, /*Bluntness*/ 1.0, ESLOrganPart::Core);
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeCob()
{
	FSLPlantOrgan Organ;
	AddBody(Organ, /*From*/ 0.0, /*To*/ 0.66, /*Radius*/ 0.062, /*SideCount*/ 9, /*RingCount*/ 6, /*Bluntness*/ 0.35, ESLOrganPart::Flower);
	AddBody(Organ, /*From*/ 0.66, /*To*/ 1.0, /*Radius*/ 0.022, /*SideCount*/ 5, /*RingCount*/ 3, /*Bluntness*/ 0.6, ESLOrganPart::Leaf);
	Organ.UpdateNormals();
	return Organ;
}

FSLPlantOrgan FSLPlantOrgans::MakeCone(FSLPlantDice& Dice)
{
	FSLPlantOrgan Organ;
	Organ.Append(MakeFruit(0.24, 6), FTransform::Identity, ESLOrganPart::Wood);
	FSLBladeForm Scale;
	Scale.Width = 0.95;
	Scale.Belly01 = 0.6;
	Scale.TipPower = 0.6;
	Scale.Stalk = 0.0;
	Scale.StepCount = 1;
	Scale.CurlDeg = -30.0;
	constexpr int32 ScaleCount = 46;
	for (int32 Index = 0; Index < ScaleCount; ++Index)
	{
		const double Along01 = (Index + 0.5) / ScaleCount;
		const double AngleRad = FMath::DegreesToRadians(137.508 * Index);
		const FVector Out(0.0, FMath::Cos(AngleRad), FMath::Sin(AngleRad));
		const double Bulge = FMath::Sin(UE_DOUBLE_PI * FMath::Lerp(0.1, 0.95, Along01));
		const FVector Direction = (Out * 0.75 + FVector(FMath::Lerp(0.2, 0.9, Along01), 0.0, 0.0)).GetSafeNormal();
		const FVector Up = (FVector::ForwardVector - Direction * Direction.X).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		Organ.Append(MakeBlade(Scale), FTransform(FRotationMatrix::MakeFromXZ(Direction, Up).ToQuat(), FVector(Along01 * 0.9, 0.0, 0.0) + Out * 0.13 * Bulge, FVector(0.27 * (0.4 + 0.6 * Bulge) * Random(Dice, 0.9, 1.1))), ESLOrganPart::Wood);
	}
	Organ.UpdateNormals();
	return Organ;
}

void FSLOrganStamp::Add(FSLPlantMesh& Mesh, const FSLPlantOrgan& Organ, const FSLOrganPlace& Place, const FSLOrganSlots& Slots)
{
	const FVector Forward = Place.Direction;
	const FVector Side = FVector::CrossProduct(Place.Up, Forward).GetSafeNormal(UE_SMALL_NUMBER, FVector::CrossProduct(FVector::RightVector, Forward).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector));
	const FVector Up = FVector::CrossProduct(Forward, Side);
	const int32 First = Mesh.Vertices.Num();
	Mesh.Vertices.Reserve(First + Organ.Points.Num());
	for (const FSLPlantOrgan::FPoint& Point : Organ.Points)
	{
		FSLPlantVertex& Vertex = Mesh.Vertices.AddDefaulted_GetRef();
		Vertex.Place = FVector3f(Place.Stalk + (Forward * Point.Place.X + Side * Point.Place.Y + Up * Point.Place.Z) * Place.LengthCm);
		const FVector Normal = Forward * Point.Normal.X + Side * Point.Normal.Y + Up * Point.Normal.Z;
		const FVector Outward = Place.Outward * (FVector::DotProduct(Normal, Place.Outward) < 0.0 ? -1.0 : 1.0);
		Vertex.Normal = FVector3f(FMath::Lerp(Normal, Outward, Place.Round01).GetSafeNormal(UE_SMALL_NUMBER, Up));
		Vertex.Uv = Point.Uv;
		Vertex.Motion = Place.Motion;
		Vertex.Motion.B = static_cast<uint8>(FMath::RoundToInt32(255.0 * Place.Flutter01 * FMath::Clamp<double>(Point.Place.Size(), 0.0, 1.0)));
		Vertex.Limb = Place.Limb;
		Vertex.Tone01 = static_cast<float>(Place.Tone01);
	}
	for (const FSLPlantOrgan::FTriangle& Triangle : Organ.Triangles)
	{
		const FIntVector Corners(Triangle.Corners.X + First, Triangle.Corners.Y + First, Triangle.Corners.Z + First);
		const FVector3f& A = Mesh.Vertices[Corners.X].Place;
		if (FVector3f::CrossProduct(Mesh.Vertices[Corners.Y].Place - A, Mesh.Vertices[Corners.Z].Place - A).SizeSquared() > UE_SMALL_NUMBER * UE_SMALL_NUMBER)
		{
			Mesh.Triangles.Add({ Corners, Slots.Slots[static_cast<int32>(Triangle.Part)] });
		}
	}
}
