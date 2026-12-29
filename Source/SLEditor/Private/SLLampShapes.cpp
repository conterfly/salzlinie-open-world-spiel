#include "SLLampShapes.h"

#include "SLStreetLamp.h"
#include "SLWindowLightComponent.h"

const FName FSLLampShapes::MetalSlot = TEXT("Metal");
const FName FSLLampShapes::GlowSlot = TEXT("Glow");

namespace
{
	/** Winkel, bis zu dem Kanten rund wirken: Rohre glatt, Ecken scharf. */
	constexpr double PipeSmoothDeg = 40.0;

	/** Kreis quer zu einer Richtung. */
	TArray<FVector> MakeCircle(const FVector& Center, const FVector& Direction, double RadiusCm, int32 CornerCount, double Squash = 1.0)
	{
		// Up bleibt entlang eines gebogenen Rohrs stetig, sonst verdreht es sich.
		const FVector Side = FVector::RightVector;
		const FVector Up = FVector::CrossProduct(Direction, Side).GetSafeNormal();
		TArray<FVector> Ring;
		for (int32 Corner = 0; Corner < CornerCount; ++Corner)
		{
			const double AngleRad = UE_DOUBLE_TWO_PI * Corner / CornerCount;
			Ring.Add(Center + Side * (RadiusCm * FMath::Cos(AngleRad)) + Up * (RadiusCm * Squash * FMath::Sin(AngleRad)));
		}
		return Ring;
	}

	/** Reiht Querschnitte zu einem geschlossenen Körper. */
	void AddChain(FSLMeshShape& Shape, const TArray<TArray<FVector>>& Rings, FName Slot)
	{
		for (int32 Index = 0; Index + 1 < Rings.Num(); ++Index)
		{
			Shape.AddLoft(Rings[Index], Rings[Index + 1], Slot, Index == 0 ? Slot : NAME_None, Index + 2 == Rings.Num() ? Slot : NAME_None);
		}
	}

	/** Gebogenes Rohr in der XZ-Ebene. */
	void AddBentPipe(FSLMeshShape& Shape, TConstArrayView<FVector> Path, double StartRadiusCm, double EndRadiusCm, int32 CornerCount, FName Slot)
	{
		TArray<TArray<FVector>> Rings;
		for (int32 Index = 0; Index < Path.Num(); ++Index)
		{
			const FVector Direction = (Path[FMath::Min(Index + 1, Path.Num() - 1)] - Path[FMath::Max(Index - 1, 0)]).GetSafeNormal();
			Rings.Add(MakeCircle(Path[Index], Direction, FMath::Lerp(StartRadiusCm, EndRadiusCm, static_cast<double>(Index) / (Path.Num() - 1)), CornerCount));
		}
		AddChain(Shape, Rings, Slot);
	}

	/** Bogen von Start nach oben und dann waagerecht bis End. */
	TArray<FVector> MakeArmPath(const FVector& Start, const FVector& End)
	{
		constexpr int32 StepCount = 14;
		TArray<FVector> Path;
		for (int32 Step = 0; Step <= StepCount; ++Step)
		{
			const double AngleRad = UE_DOUBLE_HALF_PI * Step / StepCount;
			Path.Add(FVector(FMath::Lerp(Start.X, End.X, 1.0 - FMath::Cos(AngleRad)), Start.Y, FMath::Lerp(Start.Z, End.Z, FMath::Sin(AngleRad))));
		}
		return Path;
	}

	void AddPole(FSLMeshShape& Shape, FName Slot)
	{
		constexpr int32 CornerCount = 24;
		constexpr double BuriedCm = 30.0;
		constexpr double CasingRadiusCm = 13.0;
		constexpr double CasingTopCm = 95.0;
		constexpr double PoleTopCm = 715.0;
		const auto MakeLevel = [](double HeightCm, double RadiusCm) { return MakeCircle(FVector(0.0, 0.0, HeightCm), FVector::UpVector, RadiusCm, CornerCount); };

		// Fußplatte mit vier Schrauben
		constexpr double PlateHalfCm = 20.0;
		constexpr double PlateTopCm = 2.5;
		constexpr double BoltPlaceCm = 15.5;
		Shape.AddBox(FBox(FVector(-PlateHalfCm, -PlateHalfCm, -BuriedCm), FVector(PlateHalfCm, PlateHalfCm, PlateTopCm)), Slot);
		for (const double X : { -BoltPlaceCm, BoltPlaceCm })
		{
			for (const double Y : { -BoltPlaceCm, BoltPlaceCm })
			{
				constexpr int32 HexCount = 6;
				const FVector Foot(X, Y, PlateTopCm - 0.5);
				AddChain(Shape, { MakeCircle(Foot, FVector::UpVector, 2.2, HexCount), MakeCircle(Foot + FVector(0.0, 0.0, 2.5), FVector::UpVector, 2.2, HexCount) }, Slot);
				AddChain(Shape, { MakeCircle(Foot + FVector(0.0, 0.0, 2.0), FVector::UpVector, 1.1, HexCount * 2),
					MakeCircle(Foot + FVector(0.0, 0.0, 5.5), FVector::UpVector, 1.0, HexCount * 2) }, Slot);
			}
		}
		// Gehäuse für den Anschluss, darüber der schlanke Mast
		AddChain(Shape, { MakeLevel(PlateTopCm - 0.5, CasingRadiusCm + 1.5), MakeLevel(6.0, CasingRadiusCm), MakeLevel(CasingTopCm, CasingRadiusCm), MakeLevel(CasingTopCm + 5.0, 9.5),
			MakeLevel(CasingTopCm + 6.0, 8.6), MakeLevel(PoleTopCm, 5.4), MakeLevel(PoleTopCm + 2.0, 5.0) }, Slot);
		// Klappe mit Schloss, zeigt am Gehweg entlang
		Shape.AddBox(FBox(FVector(-5.5, CasingRadiusCm - 1.5, 40.0), FVector(5.5, CasingRadiusCm + 0.8, 72.0)), Slot);
		AddChain(Shape, { MakeCircle(FVector(0.0, CasingRadiusCm + 0.5, 68.0), FVector::UpVector, 1.0, 8),
			MakeCircle(FVector(0.0, CasingRadiusCm + 0.5, 69.0), FVector::UpVector, 1.0, 8) }, Slot);

		constexpr double ArmStartCm = PoleTopCm - 12.0;
		constexpr double ArmDropCm = 6.0;
		AddBentPipe(Shape, MakeArmPath(FVector(0.0, 0.0, ArmStartCm), FVector(ASLStreetLamp::ArmCm - 38.0, 0.0, ASLStreetLamp::LampHeightCm + 14.0 - ArmDropCm)), 4.2, 3.0, 16, Slot);
		// Schelle, wo der Ausleger aus dem Mast kommt
		AddChain(Shape, { MakeLevel(ArmStartCm - 6.0, 6.8), MakeLevel(ArmStartCm + 5.0, 6.6) }, Slot);

		Shape.AddHull(FBox(FVector(-CasingRadiusCm, -CasingRadiusCm, -BuriedCm), FVector(CasingRadiusCm, CasingRadiusCm, CasingTopCm)));
		Shape.AddHull(FBox(FVector(-7.0, -7.0, CasingTopCm), FVector(7.0, 7.0, PoleTopCm)));
	}

	/** Rechteck quer zur X-Achse mit gebrochenen Kanten. */
	TArray<FVector> MakeHeadSection(double X, double HalfWidthCm, double BottomCm, double TopCm)
	{
		constexpr double BevelCm = 1.2;
		return
		{
			FVector(X, -HalfWidthCm + BevelCm, BottomCm), FVector(X, HalfWidthCm - BevelCm, BottomCm), FVector(X, HalfWidthCm, BottomCm + BevelCm), FVector(X, HalfWidthCm, TopCm - BevelCm),
			FVector(X, HalfWidthCm - BevelCm, TopCm), FVector(X, -HalfWidthCm + BevelCm, TopCm), FVector(X, -HalfWidthCm, TopCm - BevelCm), FVector(X, -HalfWidthCm, BottomCm + BevelCm)
		};
	}

	/** Flacher Kopf mit Kühlrippen. */
	void AddLedHead(FSLMeshShape& Shape, FName Slot)
	{
		constexpr double Arm = ASLStreetLamp::ArmCm;
		constexpr double BottomCm = ASLStreetLamp::LampHeightCm + 3.0;
		AddChain(Shape, { MakeHeadSection(Arm - 46.0, 4.5, BottomCm + 1.0, BottomCm + 9.0), MakeHeadSection(Arm - 32.0, 6.0, BottomCm, BottomCm + 9.5),
			MakeHeadSection(Arm - 26.0, 14.0, BottomCm, BottomCm + 9.0),
			MakeHeadSection(Arm + 24.0, 14.0, BottomCm, BottomCm + 7.0), MakeHeadSection(Arm + 28.0, 12.0, BottomCm + 0.5, BottomCm + 5.0) }, Slot);
		constexpr int32 FinCount = 7;
		for (int32 Fin = 0; Fin < FinCount; ++Fin)
		{
			const double Y = (Fin - (FinCount - 1) / 2.0) * 3.4;
			Shape.AddBox(FBox(FVector(Arm - 22.0, Y - 0.35, BottomCm + 6.0), FVector(Arm + 18.0, Y + 0.35, BottomCm + 11.5)), Slot);
		}
		// Sockel für den Lichtsensor
		AddChain(Shape, { MakeCircle(FVector(Arm - 30.0, 0.0, BottomCm + 8.0), FVector::UpVector, 3.6, 16), MakeCircle(FVector(Arm - 30.0, 0.0, BottomCm + 14.0), FVector::UpVector, 3.4, 16),
			MakeCircle(FVector(Arm - 30.0, 0.0, BottomCm + 15.5), FVector::UpVector, 2.2, 16) }, Slot);
	}

	/** Runder, länglicher Kopf der alten Natriumlampen. */
	void AddSodiumHead(FSLMeshShape& Shape, FName Slot)
	{
		constexpr int32 CornerCount = 24;
		constexpr double Arm = ASLStreetLamp::ArmCm;
		constexpr double CenterCm = ASLStreetLamp::LampHeightCm + 10.0;
		const auto MakeSection = [](double X, double RadiusCm, double Squash) { return MakeCircle(FVector(X, 0.0, CenterCm), FVector::ForwardVector, RadiusCm, CornerCount, Squash); };
		AddChain(Shape, { MakeSection(Arm - 50.0, 3.6, 1.0), MakeSection(Arm - 40.0, 5.0, 0.95), MakeSection(Arm - 28.0, 9.0, 0.75),
			MakeSection(Arm - 14.0, 14.0, 0.62), MakeSection(Arm + 4.0, 16.0, 0.56),
			MakeSection(Arm + 18.0, 14.0, 0.55), MakeSection(Arm + 27.0, 8.5, 0.55), MakeSection(Arm + 30.0, 3.0, 0.55) }, Slot);
	}

	/** Umriss des Leuchtrahmens in der YZ-Ebene, Ecken rund. */
	TArray<FVector2D> MakeFrameLine(double HalfWidthCm, double HalfHeightCm, double CornerCm)
	{
		constexpr int32 StepCount = 6;
		TArray<FVector2D> Line;
		for (int32 Quarter = 0; Quarter < 4; ++Quarter)
		{
			const FVector2D Center((Quarter == 0 || Quarter == 3 ? 1.0 : -1.0) * (HalfWidthCm - CornerCm), (Quarter < 2 ? 1.0 : -1.0) * (HalfHeightCm - CornerCm));
			for (int32 Step = 0; Step <= StepCount; ++Step)
			{
				const double AngleRad = UE_DOUBLE_HALF_PI * (Quarter + static_cast<double>(Step) / StepCount);
				Line.Add(Center + FVector2D(FMath::Cos(AngleRad), FMath::Sin(AngleRad)) * CornerCm);
			}
		}
		return Line;
	}

	/** Geschlossene Röhre entlang des Umrisses im Abstand X vor dem Schild. */
	void AddTubeLoop(FSLMeshShape& Shape, TConstArrayView<FVector2D> Line, double X, double RadiusCm, FName Slot)
	{
		constexpr int32 CornerCount = 12;
		TArray<TArray<FVector>> Rings;
		for (int32 Index = 0; Index < Line.Num(); ++Index)
		{
			const FVector2D Direction = (Line[(Index + 1) % Line.Num()] - Line[(Index + Line.Num() - 1) % Line.Num()]).GetSafeNormal();
			const FVector Outward(0.0, Direction.Y, -Direction.X);
			TArray<FVector>& Ring = Rings.AddDefaulted_GetRef();
			for (int32 Corner = 0; Corner < CornerCount; ++Corner)
			{
				const double AngleRad = UE_DOUBLE_TWO_PI * Corner / CornerCount;
				Ring.Add(FVector(X, Line[Index].X, Line[Index].Y) + FVector::ForwardVector * (RadiusCm * FMath::Cos(AngleRad)) + Outward * (RadiusCm * FMath::Sin(AngleRad)));
			}
		}
		for (int32 Index = 0; Index < Rings.Num(); ++Index)
		{
			Shape.AddLoft(Rings[Index], Rings[(Index + 1) % Rings.Num()], Slot, NAME_None, NAME_None);
		}
	}
}

FSLMeshShape FSLLampShapes::MakeStreetLamp(bool bSodium)
{
	FSLMeshShape Shape;
	Shape.SmoothDeg = PipeSmoothDeg;
	AddPole(Shape, MetalSlot);
	if (bSodium)
	{
		AddSodiumHead(Shape, MetalSlot);
	}
	else
	{
		AddLedHead(Shape, MetalSlot);
	}
	return Shape;
}

FSLMeshShape FSLLampShapes::MakeStreetGlass(bool bSodium)
{
	constexpr double Arm = ASLStreetLamp::ArmCm;
	constexpr double Lamp = ASLStreetLamp::LampHeightCm;
	FSLMeshShape Shape;
	Shape.SmoothDeg = PipeSmoothDeg;
	if (bSodium)
	{
		// Flache Glasschale unter dem Kopf
		const auto MakeLevel = [](double HeightCm, double RadiusCm) { return MakeCircle(FVector(Arm + 2.0, 0.0, HeightCm), FVector::UpVector, RadiusCm, 24); };
		AddChain(Shape, { MakeLevel(Lamp + 4.5, 11.5), MakeLevel(Lamp + 2.5, 11.0), MakeLevel(Lamp + 1.2, 8.5), MakeLevel(Lamp + 0.6, 4.0) }, GlowSlot);
		return Shape;
	}
	// Zwei Felder mit Leuchtdioden, dazwischen ein Steg
	for (const double Side : { -1.0, 1.0 })
	{
		const double Middle = Side * 5.8;
		Shape.AddBox(FBox(FVector(Arm - 20.0, Middle - 5.0, Lamp + 2.2), FVector(Arm + 20.0, Middle + 5.0, Lamp + 3.4)), GlowSlot);
	}
	return Shape;
}

FSLMeshShape FSLLampShapes::MakeShopLamp()
{
	constexpr int32 CornerCount = 32;
	constexpr double Out = USLWindowLightComponent::ShopLampOutCm;
	constexpr double Up = USLWindowLightComponent::ShopLampUpCm;
	/** So weit liegt die Wand hinter der Mitte des Schilds. */
	constexpr double WallCm = -8.5;
	const auto MakeLevel = [](double HeightCm, double RadiusCm) { return MakeCircle(FVector(Out, 0.0, Up + HeightCm), FVector::UpVector, RadiusCm, CornerCount); };
	FSLMeshShape Shape;
	Shape.SmoothDeg = PipeSmoothDeg;
	// Wandplatte und Schwanenhals
	AddChain(Shape, { MakeCircle(FVector(WallCm - 1.0, 0.0, Up + 4.0), FVector::ForwardVector, 6.0, CornerCount),
		MakeCircle(FVector(WallCm + 1.5, 0.0, Up + 4.0), FVector::ForwardVector, 5.6, CornerCount) }, MetalSlot);
	constexpr int32 StepCount = 18;
	TArray<FVector> Path;
	for (int32 Step = 0; Step <= StepCount; ++Step)
	{
		const double Share = static_cast<double>(Step) / StepCount;
		// Erst hinaus, dann im Bogen nach unten in den Schirm
		Path.Add(FVector(FMath::Lerp(WallCm, Out, FMath::Sin(UE_DOUBLE_HALF_PI * Share)), 0.0, Up + 4.0 + 26.0 * FMath::Sin(UE_DOUBLE_PI * 0.78 * Share)));
	}
	AddBentPipe(Shape, Path, 1.3, 1.3, 12, MetalSlot);
	// Schirm von oben nach unten, der letzte Kreis ist die Leuchte
	const TArray<TArray<FVector>> Shade =
	{
		MakeLevel(22.0, 2.0), MakeLevel(18.0, 4.0), MakeLevel(14.0, 5.0), MakeLevel(10.0, 9.0),
		MakeLevel(5.0, 14.0), MakeLevel(3.0, 15.0), MakeLevel(2.4, 15.0), MakeLevel(2.0, 13.8)
	};
	for (int32 Index = 0; Index + 1 < Shade.Num(); ++Index)
	{
		Shape.AddLoft(Shade[Index], Shade[Index + 1], MetalSlot, Index == 0 ? MetalSlot : NAME_None, Index + 2 == Shade.Num() ? GlowSlot : NAME_None);
	}
	return Shape;
}

FSLMeshShape FSLLampShapes::MakeNeonFrame()
{
	// Das Schild ist 260 cm breit, 40 cm hoch und 8 cm tief, der Ursprung liegt knapp vor seiner Mitte.
	constexpr double HalfWidthCm = 134.0;
	constexpr double HalfHeightCm = 24.0;
	constexpr double CornerCm = 6.0;
	constexpr double TubeRadiusCm = 0.75;
	constexpr double GapCm = 2.6;
	constexpr double OutCm = -2.0;
	FSLMeshShape Shape;
	Shape.SmoothDeg = PipeSmoothDeg;
	for (const double Shift : { 0.0, GapCm })
	{
		AddTubeLoop(Shape, MakeFrameLine(HalfWidthCm + Shift, HalfHeightCm + Shift, CornerCm + Shift), OutCm, TubeRadiusCm, GlowSlot);
	}
	// Halter alle 45 cm, sie greifen von hinten unter beide Röhren
	constexpr double HolderStepCm = 45.0;
	constexpr double WallCm = -8.5;
	for (int32 Holder = -2; Holder <= 2; ++Holder)
	{
		for (const double Side : { -1.0, 1.0 })
		{
			const double Middle = Side * (HalfHeightCm + GapCm / 2.0);
			Shape.AddBox(FBox(FVector(WallCm, Holder * HolderStepCm - 0.8, Middle - 2.4), FVector(OutCm - 0.4, Holder * HolderStepCm + 0.8, Middle + 2.4)), MetalSlot);
		}
	}
	return Shape;
}
