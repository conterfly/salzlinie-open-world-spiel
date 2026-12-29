#include "SLRippleTexture.h"

#include "Engine/Texture2D.h"
#include "Math/RandomStream.h"

namespace
{
	/** Ein Tropfen im Bild, Längen als Anteil der Bildkante. */
	struct FRainDrop
	{
		FVector2f Place;
		/** Zeitpunkt des Aufschlags im Ablauf, 0 bis 1. */
		float Start01 = 0.0f;
		float Strength01 = 1.0f;
	};

	/** Kürzester Weg über die Bildkante hinweg, damit das Muster nahtlos liegt. */
	float GetWrapped(float Distance)
	{
		return Distance - FMath::RoundToFloat(Distance);
	}

	/** Neigung der Wasserfläche im Abstand vom Aufschlag: zwei Wellen, die nach außen laufen und dabei flacher werden. */
	float GetRingSlope(float Distance, float Age01)
	{
		constexpr float MaxRadius = 0.2f;
		constexpr float WaveLength = 0.045f;
		constexpr float WaveWidth = 0.04f;
		const float FromRing = Distance - MaxRadius * Age01;
		const float Shape = FMath::Exp(-FMath::Square(FromRing / WaveWidth));
		// In der Mitte hat eine runde Welle keine Neigung.
		const float Center01 = FMath::Min(Distance / WaveLength, 1.0f);
		return FMath::Sin(UE_TWO_PI * FromRing / WaveLength) * Shape * FMath::Square(1.0f - Age01) * Center01;
	}
}

FImage FSLRippleTexture::MakeImage()
{
	constexpr int32 DropCount = 14;
	FRandomStream Random(2600);
	TArray<FRainDrop> Drops;
	for (int32 Index = 0; Index < DropCount; ++Index)
	{
		FRainDrop& Drop = Drops.AddDefaulted_GetRef();
		Drop.Place = FVector2f(Random.GetFraction(), Random.GetFraction());
		// Gleichmäßig verteilt statt gewürfelt, sonst pulsiert der Regen.
		Drop.Start01 = static_cast<float>(Index) / DropCount;
		Drop.Strength01 = Random.FRandRange(0.5f, 1.0f);
	}

	constexpr int32 FrameCount = FrameRowCount * FrameRowCount;
	constexpr int32 SizePx = FrameRowCount * FrameSizePx;
	FImage Image(SizePx, SizePx, ERawImageFormat::BGRA8, EGammaSpace::Linear);
	const TArrayView64<FColor> Pixels = Image.AsBGRA8();
	for (int32 Y = 0; Y < SizePx; ++Y)
	{
		for (int32 X = 0; X < SizePx; ++X)
		{
			const int32 Frame = Y / FrameSizePx * FrameRowCount + X / FrameSizePx;
			const FVector2f Place((X % FrameSizePx + 0.5f) / FrameSizePx, (Y % FrameSizePx + 0.5f) / FrameSizePx);
			FVector2f Slope = FVector2f::ZeroVector;
			for (const FRainDrop& Drop : Drops)
			{
				const FVector2f Away(GetWrapped(Place.X - Drop.Place.X), GetWrapped(Place.Y - Drop.Place.Y));
				const float Distance = Away.Size();
				const float Age01 = FMath::Frac(static_cast<float>(Frame) / FrameCount + 1.0f - Drop.Start01);
				Slope += Away.GetSafeNormal() * (GetRingSlope(Distance, Age01) * Drop.Strength01);
			}
			// Halbe Stärke lässt Platz, wo sich zwei Ringe kreuzen.
			const auto Pack = [](float Value) { return static_cast<uint8>(FMath::RoundToInt(FMath::Clamp(0.5f + 0.25f * Value, 0.0f, 1.0f) * 255.0f)); };
			Pixels[static_cast<int64>(Y) * SizePx + X] = FColor(Pack(Slope.X), Pack(Slope.Y), 255, 255);
		}
	}
	return Image;
}

void FSLRippleTexture::Write(UTexture2D& Texture)
{
	Texture.Source.Init(MakeImage());
	Texture.SRGB = false;
	// Zwei Kanäle mit voller Genauigkeit. Das Material liest sie selbst, ohne die übliche Umrechnung einer Normal Map.
	Texture.CompressionSettings = TC_Normalmap;
	Texture.LODGroup = TEXTUREGROUP_WorldNormalMap;
	// Kleinere Stufen würden benachbarte Bilder vermischen.
	Texture.MipGenSettings = TMGS_NoMipmaps;
	Texture.NeverStream = true;
	Texture.PostEditChange();
}
