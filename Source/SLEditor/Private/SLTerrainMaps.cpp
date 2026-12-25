#include "SLTerrainMaps.h"

#include "ImageCore.h"
#include "ImageUtils.h"
#include "SLSurfaceTypes.h"

namespace
{
	/** Liest ein quadratisches Graubild. Leer bei Erfolg, sonst der Grund. */
	FString LoadGrayImage(const FString& FileName, int32 VertexCount, ERawImageFormat::Type Format, FImage& OutImage)
	{
		// [PRÜFEN] Liefert LoadImage für 16-Bit-Grau in 5.9 das Format G16?
		if (!FImageUtils::LoadImage(*FileName, OutImage))
		{
			return FString::Printf(TEXT("Karte nicht lesbar: %s. Mit Git LFS geladen?"), *FileName);
		}
		if (OutImage.SizeX != VertexCount || OutImage.SizeY != VertexCount)
		{
			return FString::Printf(TEXT("%s hat %d x %d Pixel, noetig sind genau %d x %d"), *FileName, OutImage.SizeX, OutImage.SizeY, VertexCount, VertexCount);
		}
		if (OutImage.Format != Format)
		{
			return FString::Printf(TEXT("%s hat das falsche Format, noetig sind %d Bit Graustufen ohne Alpha"), *FileName, Format == ERawImageFormat::G16 ? 16 : 8);
		}
		return FString();
	}
}

bool FSLTerrainMaps::Load(const FString& HeightFile, const FString& SurfaceFile, const FSLTerrainSpec& Spec, FString& OutProblem)
{
	const int32 VertexCount = Spec.GetVertexCount();
	FImage HeightImage;
	OutProblem = LoadGrayImage(HeightFile, VertexCount, ERawImageFormat::G16, HeightImage);
	if (!OutProblem.IsEmpty())
	{
		return false;
	}
	FImage SurfaceImage;
	OutProblem = LoadGrayImage(SurfaceFile, VertexCount, ERawImageFormat::G8, SurfaceImage);
	if (!OutProblem.IsEmpty())
	{
		return false;
	}

	const int32 PointCount = VertexCount * VertexCount;
	Heights = TArray<uint16>(HeightImage.AsG16().GetData(), PointCount);
	Surfaces.Reset(PointCount);
	for (const uint8 Gray : SurfaceImage.AsG8())
	{
		const int32 Surface = Gray / SurfaceGrayStep - 1;
		if (Gray % SurfaceGrayStep != 0 || Surface < 0 || Surface >= FSLSurfaceTypes::Count)
		{
			const int32 Index = Surfaces.Num();
			OutProblem = FString::Printf(TEXT("%s: Grauwert %d bei Pixel %d, %d ist keine Oberflaeche. Erlaubt sind %d bis %d in Schritten von %d"),
				*SurfaceFile, Gray, Index % VertexCount, Index / VertexCount, SurfaceGrayStep, SurfaceGrayStep * FSLSurfaceTypes::Count, SurfaceGrayStep);
			return false;
		}
		Surfaces.Add(static_cast<uint8>(Surface));
	}
	return true;
}

TArray<FString> FSLTerrainMaps::FindProblems(const FSLTerrainSpec& Spec) const
{
	const int32 VertexCount = Spec.GetVertexCount();
	const int32 PointCount = VertexCount * VertexCount;
	if (Heights.Num() != PointCount || Surfaces.Num() != PointCount)
	{
		return { FString::Printf(TEXT("Karten haben %d Hoehen und %d Oberflaechen, noetig sind je %d"), Heights.Num(), Surfaces.Num(), PointCount) };
	}

	const auto GetHeightCm = [this, &Spec, VertexCount](int32 X, int32 Y) { return Spec.GetHeightCm(Heights[Y * VertexCount + X]); };

	TArray<FString> Problems;
	double HighestCm = 0.0;
	for (const uint16 Height : Heights)
	{
		HighestCm = FMath::Max(HighestCm, FMath::Abs(Spec.GetHeightCm(Height)));
	}
	if (HighestCm > Spec.MaxHeightM * 100.0)
	{
		Problems.Add(FString::Printf(TEXT("Das Gelaende weicht %.1f m von der Bauhoehe ab, erlaubt sind %.1f m"), HighestCm / 100.0, Spec.MaxHeightM));
	}

	// Ein Feld besteht aus zwei Dreiecken, jedes hat sein eigenes Gefälle.
	const auto GetSlopePct = [&Spec](double RiseXCm, double RiseYCm) { return FMath::Sqrt(RiseXCm * RiseXCm + RiseYCm * RiseYCm) / Spec.SpacingCm * 100.0; };
	const int32 HalfZone = FMath::RoundToInt32(Spec.BuildZoneSizeM * 50.0 / Spec.SpacingCm);
	const int32 Middle = (VertexCount - 1) / 2;
	double SteepestPct = 0.0;
	for (int32 Y = Middle - HalfZone; Y < Middle + HalfZone; ++Y)
	{
		for (int32 X = Middle - HalfZone; X < Middle + HalfZone; ++X)
		{
			const double Corner = GetHeightCm(X, Y);
			const double NextX = GetHeightCm(X + 1, Y);
			const double NextY = GetHeightCm(X, Y + 1);
			const double Opposite = GetHeightCm(X + 1, Y + 1);
			SteepestPct = FMath::Max(SteepestPct, GetSlopePct(NextX - Corner, Opposite - NextX));
			SteepestPct = FMath::Max(SteepestPct, GetSlopePct(Opposite - NextY, NextY - Corner));
		}
	}
	if (SteepestPct > Spec.MaxBuildZoneSlopePct)
	{
		Problems.Add(FString::Printf(TEXT("Die Bauzone hat %.1f %% Gefaelle, erlaubt sind %.1f %%"), SteepestPct, Spec.MaxBuildZoneSlopePct));
	}

	for (int32 Surface = 0; Surface < FSLSurfaceTypes::Count; ++Surface)
	{
		if (!Surfaces.Contains(static_cast<uint8>(Surface)))
		{
			Problems.Add(FString::Printf(TEXT("Die Oberflaeche %s kommt nicht vor"), FSLSurfaceTypes::GetAll()[Surface].Name));
		}
	}
	return Problems;
}
