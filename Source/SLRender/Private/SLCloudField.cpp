#include "SLCloudField.h"

#include "SLCloudSettings.h"
#include "SLSkyState.h"

namespace
{
	constexpr double FieldCmPerM = 100.0;

	/** Tiefer stehende Sonnen rechnet GetSunShare01 wie diese. Sonst ginge der Weg durch die Wolken gegen unendlich. */
	constexpr double MinSunHeight = 0.1;

	/** Messpunkte auf dem Weg der Sonne durch eine Schicht. */
	constexpr int32 TowerStepCount = 12;
	constexpr int32 VeilStepCount = 4;

	/** Verschiedene Werte der Wetterkarte im Mittelwert. */
	constexpr int32 MeanCount = 32;

	/** Mit diesem Wert des Rauschens kommt der Mittelwert über die Karte dem mit echtem Rauschen am nächsten. */
	constexpr double MeanNoise01 = 0.5;

	int32 GetStepCount(const FSLCloudLayerShape& Layer)
	{
		return Layer.bTowers ? TowerStepCount : VeilStepCount;
	}

	FVector2D Turn(const FVector2D& Position)
	{
		static const double Sin = FMath::Sin(FSLCloudField::SecondTurnRad);
		static const double Cos = FMath::Cos(FSLCloudField::SecondTurnRad);
		return FVector2D(Position.X * Cos - Position.Y * Sin, Position.X * Sin + Position.Y * Cos);
	}

	FVector2D Wrap(const FVector2D& Uv)
	{
		return FVector2D(FMath::Frac(Uv.X), FMath::Frac(Uv.Y));
	}

	double ReadChannel(const FColor& Pixel, int32 Channel)
	{
		return (Channel == 0 ? Pixel.R : Channel == 1 ? Pixel.G : Pixel.B) / 255.0;
	}

	/** Bilinear und an allen Rändern fortgesetzt, wie auf der Grafikkarte. */
	double SamplePixels(TConstArrayView<FColor> Pixels, int32 Size, const FVector2D& Uv, int32 Channel)
	{
		const double X = FMath::Frac(Uv.X) * Size - 0.5;
		const double Y = FMath::Frac(Uv.Y) * Size - 0.5;
		const int32 X0 = FMath::FloorToInt32(X);
		const int32 Y0 = FMath::FloorToInt32(Y);
		const auto Read = [&](int32 AtX, int32 AtY)
		{
			return ReadChannel(Pixels[((AtY + Size) % Size) * Size + (AtX + Size) % Size], Channel);
		};
		const double Top = FMath::Lerp(Read(X0, Y0), Read(X0 + 1, Y0), X - X0);
		const double Bottom = FMath::Lerp(Read(X0, Y0 + 1), Read(X0 + 1, Y0 + 1), X - X0);
		return FMath::Lerp(Top, Bottom, Y - Y0);
	}
}

void FSLCloudField::SetState(const FSLSkyState& State, const USLCloudSettings& Settings)
{
	Softness01 = Settings.EdgeSoftness01;
	NoiseStrength01 = Settings.NoiseStrength01;
	LightLoss01 = Settings.LightLoss01;
	const bool bHasWeather = Settings.WeatherPixels.Num() == USLCloudSettings::WeatherSize * USLCloudSettings::WeatherSize;
	WeatherPixels = bHasWeather ? TConstArrayView<FColor>(Settings.WeatherPixels) : TConstArrayView<FColor>();
	const bool bHasNoise = Settings.NoiseVoxels.Num() == USLCloudSettings::NoiseSize * USLCloudSettings::NoiseSize * USLCloudSettings::NoiseSize;
	NoiseVoxels = bHasNoise ? TConstArrayView<uint8>(Settings.NoiseVoxels) : TConstArrayView<uint8>();
	NoiseTileM = Settings.NoiseTileKm * 1000.0;

	const auto SetUp = [this](FSLCloudLayerShape& Layer, const FSLCloudLayer& Look, double Coverage01, double ThicknessM, double DensityPerM)
	{
		Layer.BottomM = Look.BottomM;
		Layer.TileM = Look.TileKm * 1000.0;
		Layer.ThicknessM = ThicknessM;
		Layer.DensityPerM = DensityPerM;
		// Bei voller Bedeckung liegen auch der weiche Rand und die Lücken des Rauschens über der Schwelle, sonst blieben Löcher.
		Layer.Edge01 = 1.0 - FMath::Clamp(Coverage01, 0.0, 1.0) * (1.0 + 0.5 * Softness01 + 0.25 * NoiseStrength01);
	};
	SetUp(Layers[Low], Settings.Low, State.Coverage01, State.TowerM, State.DensityPerM);
	SetUp(Layers[Middle], Settings.Middle, State.MiddleCoverage01, Settings.MiddleThicknessM, Settings.MiddleDensityPerM);
	SetUp(Layers[High], Settings.High, State.HighCoverage01, Settings.HighThicknessM, Settings.HighDensityPerM);
	Layers[Low].bTowers = true;
	for (int32 Index = 0; Index < LayerCount; ++Index)
	{
		Layers[Index].Channel = Index;
	}
}

void FSLCloudField::Drift(const FVector2D& DirectionXY, double SpeedMs, double Seconds, const USLCloudSettings& Settings)
{
	constexpr double KmhToMsFactor = 1.0 / 3.6;
	const auto Move = [&](FSLCloudLayerShape& Layer, const FSLCloudLayer& Look)
	{
		const double LayerSpeedMs = FMath::Min(SpeedMs * Look.SpeedFactor, Settings.MaxSpeedKmh * KmhToMsFactor);
		const FVector2D StepM = DirectionXY * (LayerSpeedMs * Seconds);
		Layer.OffsetA = Wrap(Layer.OffsetA + StepM / Layer.TileM);
		Layer.OffsetB = Wrap(Layer.OffsetB + Turn(StepM) / (Layer.TileM * SecondTileFactor));
	};
	Move(Layers[Low], Settings.Low);
	Move(Layers[Middle], Settings.Middle);
	Move(Layers[High], Settings.High);

	constexpr double RiseMs = 0.7;
	const FVector NoiseStepM(DirectionXY * (SpeedMs * Seconds), RiseMs * Seconds);
	const FVector Moved = NoiseOffset + NoiseStepM / (Settings.NoiseTileKm * 1000.0);
	NoiseOffset = FVector(FMath::Frac(Moved.X), FMath::Frac(Moved.Y), FMath::Frac(Moved.Z));
}

double FSLCloudField::Even(double Mean01)
{
	return Mean01 < 0.5 ? 2.0 * FMath::Square(Mean01) : 1.0 - 2.0 * FMath::Square(1.0 - Mean01);
}

double FSLCloudField::SampleWeather(const FSLCloudLayerShape& Layer, const FVector2D& PositionM) const
{
	if (WeatherPixels.IsEmpty())
	{
		return 0.5;
	}
	const double First = SamplePixels(WeatherPixels, USLCloudSettings::WeatherSize, PositionM / Layer.TileM - Layer.OffsetA, Layer.Channel);
	const double Second = SamplePixels(WeatherPixels, USLCloudSettings::WeatherSize, Turn(PositionM) / (Layer.TileM * SecondTileFactor) - Layer.OffsetB, Layer.Channel);
	return Even(0.5 * (First + Second));
}

double FSLCloudField::GetShape01(const FSLCloudLayerShape& Layer, double Softness, double Weather01, double H01)
{
	if (H01 <= 0.0 || H01 >= 1.0)
	{
		return 0.0;
	}
	const double Above = Weather01 - Layer.Edge01;
	if (!Layer.bTowers)
	{
		return FMath::Clamp(Above / Softness, 0.0, 1.0) * 4.0 * H01 * (1.0 - H01);
	}
	// Nach oben wird jede Wolke schmaler. Große wachsen dadurch hoch, kleine bleiben flach.
	const double Cover = FMath::Clamp((Above - 0.55 * FMath::Square(H01)) / Softness, 0.0, 1.0);
	return Cover * FMath::SmoothStep(0.0, 0.16, H01) * (1.0 - FMath::SmoothStep(0.85, 1.0, H01));
}

double FSLCloudField::SampleNoise(const FVector& PositionM) const
{
	constexpr int32 Size = USLCloudSettings::NoiseSize;
	if (NoiseVoxels.IsEmpty())
	{
		return 0.5;
	}
	const FVector Uvw = PositionM / NoiseTileM - NoiseOffset;
	const FVector At(FMath::Frac(Uvw.X) * Size - 0.5, FMath::Frac(Uvw.Y) * Size - 0.5, FMath::Frac(Uvw.Z) * Size - 0.5);
	const FIntVector Cell(FMath::FloorToInt32(At.X), FMath::FloorToInt32(At.Y), FMath::FloorToInt32(At.Z));
	const FVector In = At - FVector(Cell);
	const auto Read = [this, &Cell](int32 X, int32 Y, int32 Z)
	{
		return NoiseVoxels[(((Cell.Z + Z + Size) % Size) * Size + (Cell.Y + Y + Size) % Size) * Size + (Cell.X + X + Size) % Size] / 255.0;
	};
	const auto ReadPlane = [&Read, &In](int32 Z)
	{
		return FMath::Lerp(FMath::Lerp(Read(0, 0, Z), Read(1, 0, Z), In.X), FMath::Lerp(Read(0, 1, Z), Read(1, 1, Z), In.X), In.Y);
	};
	return FMath::Lerp(ReadPlane(0), ReadPlane(1), In.Z);
}

double FSLCloudField::GetDensityPerM(const FSLCloudLayerShape& Layer, double Weather01, double H01, double Noise01) const
{
	constexpr double SolidCore01 = 0.45;
	const double Eaten = (1.0 - Noise01) * NoiseStrength01;
	const double Core = FMath::Clamp((GetShape01(Layer, Softness01, Weather01, H01) - Eaten) / (1.0 - Eaten), 0.0, 1.0);
	return Layer.DensityPerM * (Layer.bTowers ? FMath::SmoothStep(0.0, SolidCore01, Core) : FMath::Square(Core));
}

double FSLCloudField::GetDensityPerM(const FVector& Location) const
{
	const FVector PositionM = Location / FieldCmPerM;
	double DensityPerM = 0.0;
	for (const FSLCloudLayerShape& Layer : Layers)
	{
		const double H01 = (PositionM.Z - Layer.BottomM) / Layer.ThicknessM;
		if (H01 > 0.0 && H01 < 1.0 && Layer.Edge01 < 1.0)
		{
			DensityPerM += GetDensityPerM(Layer, SampleWeather(Layer, FVector2D(PositionM)), H01, SampleNoise(PositionM));
		}
	}
	return DensityPerM;
}

double FSLCloudField::GetSunShare01(const FVector& Location, const FVector& ToSun) const
{
	const FVector PositionM = Location / FieldCmPerM;
	const double Slope = 1.0 / FMath::Max(ToSun.Z, MinSunHeight);
	double OpticalDepth = 0.0;
	for (const FSLCloudLayerShape& Layer : Layers)
	{
		if (Layer.Edge01 >= 1.0)
		{
			continue;
		}
		const int32 StepCount = GetStepCount(Layer);
		for (int32 Step = 0; Step < StepCount; ++Step)
		{
			const double H01 = (Step + 0.5) / StepCount;
			const double AlongM = (Layer.BottomM + H01 * Layer.ThicknessM - PositionM.Z) * Slope;
			if (AlongM > 0.0)
			{
				const FVector AtM(FVector2D(PositionM) + FVector2D(ToSun) * AlongM, Layer.BottomM + H01 * Layer.ThicknessM);
				OpticalDepth += GetDensityPerM(Layer, SampleWeather(Layer, FVector2D(AtM)), H01, SampleNoise(AtM)) * Layer.ThicknessM * Slope / StepCount;
			}
		}
	}
	return ToShare01(OpticalDepth);
}

double FSLCloudField::GetMeanSunShare01(const FVector& ToSun) const
{
	const double Slope = 1.0 / FMath::Max(ToSun.Z, MinSunHeight);
	// Die drei Schichten liegen zufällig übereinander, deshalb darf man ihre mittlere Durchlässigkeit malnehmen.
	double MeanTransmittance = 1.0;
	for (const FSLCloudLayerShape& Layer : Layers)
	{
		if (Layer.Edge01 >= 1.0)
		{
			continue;
		}
		const int32 StepCount = GetStepCount(Layer);
		double Sum = 0.0;
		for (int32 Index = 0; Index < MeanCount; ++Index)
		{
			double DensitySum = 0.0;
			for (int32 Step = 0; Step < StepCount; ++Step)
			{
				DensitySum += GetDensityPerM(Layer, (Index + 0.5) / MeanCount, (Step + 0.5) / StepCount, MeanNoise01);
			}
			Sum += FMath::Exp(-DensitySum * Layer.ThicknessM * Slope / StepCount);
		}
		MeanTransmittance *= Sum / MeanCount;
	}
	return 1.0 - LightLoss01 * (1.0 - MeanTransmittance);
}
