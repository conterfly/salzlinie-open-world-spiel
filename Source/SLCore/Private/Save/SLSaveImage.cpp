#include "Save/SLSaveImage.h"

#include "Math/Float16Color.h"
#include "Save/SLSaveHeader.h"

namespace
{
	FColor ReadPixel(const uint8* Row, EPixelFormat Format, int32 X)
	{
		switch (Format)
		{
		case PF_B8G8R8A8:
			return reinterpret_cast<const FColor*>(Row)[X];
		case PF_R8G8B8A8:
			return FColor(Row[X * 4], Row[X * 4 + 1], Row[X * 4 + 2]);
		case PF_A2B10G10R10:
		{
			const uint32 Bits = reinterpret_cast<const uint32*>(Row)[X];
			return FColor(static_cast<uint8>((Bits >> 2) & 0xFF), static_cast<uint8>((Bits >> 12) & 0xFF), static_cast<uint8>((Bits >> 22) & 0xFF));
		}
		case PF_FloatRGBA:
			return FLinearColor(reinterpret_cast<const FFloat16Color*>(Row)[X]).ToFColor(/*bSRGB*/ true);
		default:
			return FColor::Black;
		}
	}
}

TArray<FColor> FSLSaveImage::Shrink(const void* Source, EPixelFormat Format, const FIntPoint& Size, int32 RowPitch)
{
	constexpr int32 Width = FSLSaveHeader::PreviewWidth;
	constexpr int32 Height = FSLSaveHeader::PreviewHeight;

	const bool bKnown = Format == PF_B8G8R8A8 || Format == PF_R8G8B8A8 || Format == PF_A2B10G10R10 || Format == PF_FloatRGBA;
	if (Source == nullptr || !bKnown || Size.X <= 0 || Size.Y <= 0 || RowPitch < Size.X)
	{
		return TArray<FColor>();
	}
	const int32 PixelBytes = Format == PF_FloatRGBA ? sizeof(FFloat16Color) : sizeof(uint32);

	// Breitere Bildschirme verlieren links und rechts etwas, höhere oben und unten.
	const double Scale = FMath::Min(static_cast<double>(Size.X) / Width, static_cast<double>(Size.Y) / Height);
	const double Left = (Size.X - Width * Scale) / 2.0;
	const double Top = (Size.Y - Height * Scale) / 2.0;

	TArray<FColor> Result;
	Result.SetNumUninitialized(Width * Height);
	for (int32 Y = 0; Y < Height; ++Y)
	{
		// Vier Proben je Bildpunkt glätten genug, und das Lesen bleibt weit unter einer Millisekunde.
		const uint8* Rows[2];
		for (int32 Sample = 0; Sample < 2; ++Sample)
		{
			const int32 SourceY = FMath::Clamp(static_cast<int32>(Top + (Y + 0.25 + 0.5 * Sample) * Scale), 0, Size.Y - 1);
			Rows[Sample] = static_cast<const uint8*>(Source) + static_cast<int64>(SourceY) * RowPitch * PixelBytes;
		}
		for (int32 X = 0; X < Width; ++X)
		{
			uint32 Red = 0;
			uint32 Green = 0;
			uint32 Blue = 0;
			for (int32 Sample = 0; Sample < 4; ++Sample)
			{
				const int32 SourceX = FMath::Clamp(static_cast<int32>(Left + (X + 0.25 + 0.5 * (Sample % 2)) * Scale), 0, Size.X - 1);
				const FColor Color = ReadPixel(Rows[Sample / 2], Format, SourceX);
				Red += Color.R;
				Green += Color.G;
				Blue += Color.B;
			}
			Result[Y * Width + X] = FColor(static_cast<uint8>(Red / 4), static_cast<uint8>(Green / 4), static_cast<uint8>(Blue / 4));
		}
	}
	return Result;
}
