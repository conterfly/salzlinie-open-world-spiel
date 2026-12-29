#include "SLTextureMaker.h"

#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "SLTextureSetTable.h"

namespace
{
	/** Zufallswert von 0 bis 1 für einen Gitterpunkt, auf jedem Rechner gleich. */
	float Random01(int32 X, int32 Y, uint32 Salt)
	{
		uint32 Hash = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u + Salt * 2147483647u;
		Hash = (Hash ^ (Hash >> 13)) * 1274126177u;
		Hash ^= Hash >> 16;
		return static_cast<float>(Hash & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
	}

	int32 Wrap(int32 Value, int32 Count)
	{
		return ((Value % Count) + Count) % Count;
	}

	/** Weiches Rauschen aus fünf Stufen, 0 bis 1. U und V laufen über die Textur von 0 bis 1. Verschiedene Zahlen strecken die Flecken. */
	float GetNoise(float U, float V, int32 CountX, int32 CountY, uint32 Salt)
	{
		constexpr int32 LevelCount = 5;
		float Sum = 0.0f;
		float Weight = 0.5f;
		float WeightSum = 0.0f;
		for (int32 Level = 0; Level < LevelCount; ++Level)
		{
			const float X = U * CountX;
			const float Y = V * CountY;
			const int32 CellX = FMath::FloorToInt32(X);
			const int32 CellY = FMath::FloorToInt32(Y);
			const float AlphaX = FMath::SmoothStep(0.0f, 1.0f, X - CellX);
			const float AlphaY = FMath::SmoothStep(0.0f, 1.0f, Y - CellY);
			const auto Corner = [CellX, CellY, CountX, CountY, Salt, Level](int32 StepX, int32 StepY)
			{
				return Random01(Wrap(CellX + StepX, CountX), Wrap(CellY + StepY, CountY), Salt + Level);
			};
			Sum += Weight * FMath::Lerp(FMath::Lerp(Corner(0, 0), Corner(1, 0), AlphaX), FMath::Lerp(Corner(0, 1), Corner(1, 1), AlphaX), AlphaY);
			WeightSum += Weight;
			Weight *= 0.5f;
			CountX *= 2;
			CountY *= 2;
		}
		return Sum / WeightSum;
	}

	/** Ein Punkt der Oberfläche. */
	struct FTexel
	{
		float HeightCm = 0.0f;
		/** 0 in der Fuge, 1 auf dem Stein. */
		float Top01 = 1.0f;
		/** Zufallswert des Steins. */
		float Cell01 = 0.0f;
		float Noise01 = 0.0f;
	};

	/** Fuge mit gebrochener Kante. EdgeCm ist der Abstand zum Rand des Steins samt halber Fuge. */
	float GetTop(const FSLTextureSetRow& Row, float EdgeCm)
	{
		const float HalfJointCm = Row.JointCm / 2.0f;
		return Row.JointCm > 0.0f ? FMath::SmoothStep(HalfJointCm * 0.6f, HalfJointCm * 1.6f, EdgeCm) : 1.0f;
	}

	void AddTiles(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		const float Y = V * Row.RowCount;
		const int32 CellY = FMath::FloorToInt32(Y);
		const float X = U * Row.ColumnCount + (CellY % 2 != 0 ? Row.RowShift01 : 0.0f);
		const int32 CellX = FMath::FloorToInt32(X);
		const float WidthCm = Row.SizeM * 100.0f / Row.ColumnCount;
		const float HeightCm = Row.SizeM * 100.0f / Row.RowCount;
		const float InX = X - CellX;
		const float InY = Y - CellY;
		Texel.Top01 = GetTop(Row, FMath::Min(FMath::Min(InX, 1.0f - InX) * WidthCm, FMath::Min(InY, 1.0f - InY) * HeightCm));
		Texel.Cell01 = Random01(Wrap(CellX, Row.ColumnCount), Wrap(CellY, Row.RowCount), 11);
		Texel.HeightCm = Row.DepthCm * Texel.Top01;
	}

	void AddStones(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		const float X = U * Row.ColumnCount;
		const float Y = V * Row.RowCount;
		const int32 CellX = FMath::FloorToInt32(X);
		const int32 CellY = FMath::FloorToInt32(Y);
		float Nearest = UE_BIG_NUMBER;
		float Second = UE_BIG_NUMBER;
		for (int32 StepY = -1; StepY <= 1; ++StepY)
		{
			for (int32 StepX = -1; StepX <= 1; ++StepX)
			{
				const int32 StoneX = Wrap(CellX + StepX, Row.ColumnCount);
				const int32 StoneY = Wrap(CellY + StepY, Row.RowCount);
				// Die Mitte bleibt im mittleren Teil der Zelle, sonst entstehen Splitter.
				const float CenterX = CellX + StepX + 0.2f + 0.6f * Random01(StoneX, StoneY, 21);
				const float CenterY = CellY + StepY + 0.2f + 0.6f * Random01(StoneX, StoneY, 22);
				const float Distance = FMath::Sqrt(FMath::Square(X - CenterX) + FMath::Square(Y - CenterY));
				if (Distance < Nearest)
				{
					Second = Nearest;
					Nearest = Distance;
					Texel.Cell01 = Random01(StoneX, StoneY, 23);
				}
				else
				{
					Second = FMath::Min(Second, Distance);
				}
			}
		}
		const float StoneCm = Row.SizeM * 100.0f / Row.ColumnCount;
		Texel.Top01 = GetTop(Row, (Second - Nearest) / 2.0f * StoneCm);
		// Leicht gewölbt und verschieden hoch
		Texel.HeightCm = Row.DepthCm * Texel.Top01 * (1.0f - 0.4f * FMath::Min(Nearest * Nearest, 1.0f)) * (0.7f + 0.3f * Texel.Cell01);
	}

	void AddWeave(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		const float X = U * Row.ColumnCount;
		const float Y = V * Row.RowCount;
		const float Warp = FMath::Abs(FMath::Sin(UE_PI * X));
		const float Weft = FMath::Abs(FMath::Sin(UE_PI * Y));
		constexpr float Below = 0.6f;
		const bool bWarpOnTop = (FMath::FloorToInt32(X) + FMath::FloorToInt32(Y)) % 2 == 0;
		Texel.Top01 = bWarpOnTop ? FMath::Max(Warp, Below * Weft) : FMath::Max(Weft, Below * Warp);
		Texel.HeightCm = Row.DepthCm * Texel.Top01;
	}

	/** Rauschen liegt meist zwischen 0,2 und 0,8. */
	float Stretch(float Noise01)
	{
		return FMath::Clamp((Noise01 - 0.2f) / 0.6f, 0.0f, 1.0f);
	}

	void AddPlates(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		// Schuppen wie Steine, aber mit krummen Rändern und mehreren Lagen.
		const float WarpU = (GetNoise(U, V, 5, 5, 41) - 0.5f) * 0.9f / Row.ColumnCount;
		const float WarpV = (GetNoise(U, V, 5, 5, 47) - 0.5f) * 0.9f / Row.RowCount;
		AddStones(Row, U + WarpU, V + WarpV, Texel);
		const float Layers = Stretch(GetNoise(U, V, Row.ColumnCount * 2, Row.RowCount * 2, 53)) * 4.0f;
		const float Layer = FMath::FloorToFloat(Layers) + FMath::SmoothStep(0.7f, 1.0f, Layers - FMath::FloorToFloat(Layers));
		Texel.HeightCm = Row.DepthCm * Texel.Top01 * (0.55f + 0.45f * Layer / 4.0f);
	}

	void AddFurrows(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		// Risse laufen dort, wo gestrecktes Rauschen durch die Mitte geht. Zwei Lagen kreuzen sich wie Maschen.
		const float WarpU = (GetNoise(U, V, 4, 4, 59) - 0.5f) * 0.12f;
		const float Coarse = FMath::Abs(GetNoise(U + WarpU, V, Row.ColumnCount, Row.RowCount, 61) - 0.5f);
		const float Fine = FMath::Abs(GetNoise(U - WarpU, V, Row.ColumnCount * 2, Row.RowCount * 2, 67) - 0.5f);
		const float CoarseTop = FMath::SmoothStep(0.0f, 0.11f, Coarse);
		const float FineTop = FMath::SmoothStep(0.0f, 0.08f, Fine);
		Texel.Top01 = CoarseTop * FMath::Lerp(0.72f, 1.0f, FineTop);
		Texel.Cell01 = Stretch(GetNoise(U, V, Row.ColumnCount, Row.RowCount, 71));
		Texel.HeightCm = Row.DepthCm * Texel.Top01;
	}

	void AddFlakes(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		// Drei Lagen: alte graue Rinde, darunter grünliche, ganz unten frische helle.
		const float Layers = Stretch(GetNoise(U, V, Row.ColumnCount, Row.RowCount, 73)) * 3.0f;
		const float Under = FMath::Min(FMath::FloorToFloat(Layers), 2.0f);
		const float Rim = FMath::SmoothStep(0.0f, 0.12f, Layers - Under);
		const float Layer = Under + (Under > 0.0f ? Rim - 1.0f : 0.0f);
		Texel.Cell01 = FMath::Clamp(Layer / 2.0f, 0.0f, 1.0f);
		Texel.Top01 = Under > 0.0f ? FMath::Lerp(0.6f, 1.0f, FMath::Abs(Rim * 2.0f - 1.0f)) : 1.0f;
		Texel.HeightCm = Row.DepthCm * Texel.Cell01;
	}

	void AddFibers(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		const float Fiber = Stretch(GetNoise(U, V, Row.ColumnCount, 3, 79));
		// Ringe sind nie ganz gerade.
		const float Ring = V * Row.RowCount + (GetNoise(U, V, 3, Row.RowCount, 83) - 0.5f) * 0.9f;
		const int32 Number = FMath::FloorToInt32(Ring);
		const float In = Ring - Number;
		const float RingCm = Row.SizeM * 100.0f / Row.RowCount;
		const float Groove = GetTop(Row, FMath::Min(In, 1.0f - In) * RingCm);
		Texel.Top01 = Groove * FMath::Lerp(0.75f, 1.0f, Fiber);
		Texel.Cell01 = Random01(Wrap(Number, Row.RowCount), 0, 89);
		// Jeder Ring steht unten etwas vor.
		Texel.HeightCm = Row.DepthCm * (Groove * (1.0f - 0.45f * In) + 0.2f * Fiber);
	}

	void AddVeins(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		const float Aside01 = FMath::Abs(U - 0.5f) * 2.0f;
		const float Rib = 1.0f - FMath::SmoothStep(0.02f, 0.07f, Aside01);
		// Seitenadern laufen schräg zur Spitze und biegen am Rand um.
		const float Phase = V * Row.RowCount - Aside01 * 1.3f + Aside01 * Aside01 * 0.35f;
		const float In = FMath::Abs(Phase - FMath::FloorToFloat(Phase) - 0.5f) * 2.0f;
		const float Vein = FMath::SmoothStep(0.86f, 0.98f, In) * (1.0f - 0.7f * Aside01);
		const float Net = 1.0f - FMath::SmoothStep(0.0f, 0.05f, FMath::Abs(GetNoise(U, V, Row.RowCount * 2, Row.RowCount * 2, 97) - 0.5f));
		// Adern sind heller als die Fläche: Top01 beschreibt hier die Ader selbst.
		Texel.Top01 = FMath::Max(FMath::Max(Rib, Vein * 0.75f), Net * 0.25f);
		Texel.HeightCm = -Row.DepthCm * FMath::Max(Rib, Vein * 0.6f);
	}

	void AddStripes(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		const float Stripe = 0.5f + 0.5f * FMath::Cos(UE_TWO_PI * U * Row.ColumnCount);
		Texel.Top01 = FMath::Lerp(Stripe, 1.0f, 0.3f * Stretch(GetNoise(U, V, Row.ColumnCount, 2, 101)));
		Texel.HeightCm = Row.DepthCm * Texel.Top01;
	}

	void AddLenticels(const FSLTextureSetRow& Row, float U, float V, FTexel& Texel)
	{
		const float X = U * Row.ColumnCount;
		const float Y = V * Row.RowCount;
		const int32 CellX = FMath::FloorToInt32(X);
		const int32 CellY = FMath::FloorToInt32(Y);
		float Dash = 0.0f;
		for (int32 StepY = -1; StepY <= 1; ++StepY)
		{
			for (int32 StepX = -1; StepX <= 1; ++StepX)
			{
				// Nicht jede Zelle hat einen Strich. Alle sind verschieden lang.
				const int32 DashX = Wrap(CellX + StepX, Row.ColumnCount);
				const int32 DashY = Wrap(CellY + StepY, Row.RowCount);
				const float Length = Random01(DashX, DashY, 103);
				const float AwayX = (X - CellX - StepX - 0.2f - 0.6f * Random01(DashX, DashY, 107)) / (0.12f + 0.6f * Length * Length);
				const float AwayY = (Y - CellY - StepY - 0.2f - 0.6f * Random01(DashX, DashY, 109)) / (0.1f + 0.14f * Length);
				const float Away = FMath::Sqrt(AwayX * AwayX + AwayY * AwayY);
				Dash = FMath::Max(Dash, Random01(DashX, DashY, 113) < 0.7f ? 1.0f - FMath::SmoothStep(0.6f, 1.0f, Away) : 0.0f);
			}
		}
		// Wo früher Äste saßen, bleibt schwarze, raue Borke.
		const float Scar = FMath::SmoothStep(0.66f, 0.74f, GetNoise(U, V, FMath::Max(Row.ColumnCount / 5, 1), FMath::Max(Row.RowCount / 9, 1), 127));
		Texel.Top01 = 1.0f - FMath::Max(Dash * 0.8f, Scar);
		// Die Rinde löst sich in feinen Querstreifen.
		Texel.Cell01 = Stretch(GetNoise(U, V, 2, Row.RowCount, 131));
		Texel.HeightCm = Row.DepthCm * (Dash * 0.4f + 0.3f * Texel.Cell01 + Scar * (0.4f + GetNoise(U, V, Row.ColumnCount, Row.RowCount, 137)));
	}

	FTexel GetTexel(const FSLTextureSetRow& Row, float U, float V)
	{
		FTexel Texel;
		switch (Row.Pattern)
		{
		case ESLTexturePattern::Tiles:
			AddTiles(Row, U, V, Texel);
			break;
		case ESLTexturePattern::Stones:
			AddStones(Row, U, V, Texel);
			break;
		case ESLTexturePattern::Weave:
			AddWeave(Row, U, V, Texel);
			break;
		case ESLTexturePattern::Plates:
			AddPlates(Row, U, V, Texel);
			break;
		case ESLTexturePattern::Furrows:
			AddFurrows(Row, U, V, Texel);
			break;
		case ESLTexturePattern::Flakes:
			AddFlakes(Row, U, V, Texel);
			break;
		case ESLTexturePattern::Fibers:
			AddFibers(Row, U, V, Texel);
			break;
		case ESLTexturePattern::Veins:
			AddVeins(Row, U, V, Texel);
			break;
		case ESLTexturePattern::Stripes:
			AddStripes(Row, U, V, Texel);
			break;
		case ESLTexturePattern::Lenticels:
			AddLenticels(Row, U, V, Texel);
			break;
		default:
			break;
		}
		Texel.Noise01 = GetNoise(U, V, Row.NoiseCount, Row.NoiseCount, 31);
		Texel.HeightCm += Row.NoiseCm * Texel.Noise01;
		return Texel;
	}

	/** Mitte eines Pixels. */
	FTexel GetPixel(const FSLTextureSetRow& Row, int32 X, int32 Y)
	{
		return GetTexel(Row, (X + 0.5f) / Row.SizeCount, (Y + 0.5f) / Row.SizeCount);
	}

	uint8 ToByte(float Value01)
	{
		return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value01, 0.0f, 1.0f) * 255.0f));
	}
}

FSLTextureMaker::FImages FSLTextureMaker::MakeImages(const FSLTextureSetRow& Row)
{
	const int32 Size = Row.SizeCount;
	TArray<FTexel> Texels;
	Texels.SetNum(Size * Size);
	ParallelFor(Size, [&Row, &Texels, Size](int32 Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			Texels[Y * Size + X] = GetPixel(Row, X, Y);
		}
	});

	FImages Images;
	Images.BaseColor = FImage(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	Images.Normal = FImage(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::Linear);
	Images.Orm = FImage(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::Linear);
	const TArrayView64<FColor> Colors = Images.BaseColor.AsBGRA8();
	const TArrayView64<FColor> Normals = Images.Normal.AsBGRA8();
	const TArrayView64<FColor> Orms = Images.Orm.AsBGRA8();
	const float TwoTexelsCm = 2.0f * Row.SizeM * 100.0f / Size;
	ParallelFor(Size, [&](int32 Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			const int32 Index = Y * Size + X;
			const FTexel& Texel = Texels[Index];

			const float Shade = (1.0f - Row.NoiseShade01 * Texel.Noise01) * (1.0f - Row.CellShade01 * Texel.Cell01) * (1.0f - Row.JointShade01 * (1.0f - Texel.Top01));
			// Je dunkler, desto wärmer: Grün verliert halb so viel wie Blau.
			const float Warm = Row.WarmShade01 * (1.0f - Shade);
			Colors[Index] = FLinearColor(Shade, Shade * (1.0f - Warm / 2.0f), Shade * (1.0f - Warm)).ToFColorSRGB();

			const auto HeightAt = [&Texels, Size, X, Y](int32 StepX, int32 StepY)
			{
				return Texels[Wrap(Y + StepY, Size) * Size + Wrap(X + StepX, Size)].HeightCm;
			};
			const FVector3f Normal = FVector3f((HeightAt(-1, 0) - HeightAt(1, 0)) / TwoTexelsCm, (HeightAt(0, -1) - HeightAt(0, 1)) / TwoTexelsCm, 1.0f).GetSafeNormal();
			Normals[Index] = FColor(ToByte(Normal.X / 2.0f + 0.5f), ToByte(Normal.Y / 2.0f + 0.5f), ToByte(Normal.Z / 2.0f + 0.5f), 255);

			// Erst ab 2 mm Tiefe liegt eine Fuge richtig im Schatten. Die Adern eines Blatts sind viel flacher.
			const float JointOcclusion = 0.5f * FMath::Min(Row.DepthCm / 0.2f, 1.0f);
			Orms[Index] = FColor(ToByte(1.0f - JointOcclusion * (1.0f - Texel.Top01)), ToByte(1.0f - Row.GlossShade01 * Texel.Noise01), 255, 255);
		}
	});
	return Images;
}

FImage FSLTextureMaker::MakeMask(const FSLTextureSetRow& Row)
{
	const int32 Size = Row.SizeCount;
	FImage Image(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::Linear);
	const TArrayView64<FColor> Pixels = Image.AsBGRA8();
	ParallelFor(Size, [&Row, &Pixels, Size](int32 Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			// Rauschen liegt meist zwischen 0,2 und 0,8, die Maske soll den ganzen Bereich nutzen.
			const uint8 Value = ToByte((GetPixel(Row, X, Y).Noise01 - 0.2f) / 0.6f);
			Pixels[Y * Size + X] = FColor(Value, Value, Value, 255);
		}
	});
	return Image;
}

float FSLTextureMaker::GetReliefCm(const FSLTextureSetRow& Row, float U, float V)
{
	return GetTexel(Row, U - FMath::FloorToFloat(U), V - FMath::FloorToFloat(V)).HeightCm;
}

void FSLTextureMaker::Write(UTexture2D& Texture, const FImage& Image, EKind Kind)
{
	Texture.Source.Init(Image);
	Texture.SRGB = Kind == EKind::BaseColor;
	Texture.CompressionSettings = Kind == EKind::BaseColor ? TC_Default : Kind == EKind::Normal ? TC_Normalmap : TC_Masks;
	Texture.LODGroup = Kind == EKind::Normal ? TEXTUREGROUP_WorldNormalMap : TEXTUREGROUP_World;
	Texture.PostEditChange();
}
