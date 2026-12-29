#include "SLLightProfileReader.h"

#include "Engine/TextureLightProfile.h"
#include "IESConverter.h"
#include "Misc/FileHelper.h"
#include "SLLightProfile.h"
#include "SLLog.h"

namespace
{
	bool ReadAngles(const TArray<double>& Values, int32 First, int32 Count, TArray<float>& OutAngles)
	{
		for (int32 Index = First; Index < First + Count; ++Index)
		{
			if (Index > First && Values[Index] <= Values[Index - 1])
			{
				return false;
			}
			OutAngles.Add(static_cast<float>(Values[Index]));
		}
		return true;
	}
}

bool FSLLightProfileReader::Parse(const FString& Text, FSLLightProfile& OutProfile, FString& OutProblem)
{
	OutProfile = FSLLightProfile();
	const FString TiltLine = TEXT("TILT=NONE");
	const int32 Tilt = Text.Find(TiltLine, ESearchCase::CaseSensitive);
	if (!Text.StartsWith(TEXT("IESNA")) || Tilt == INDEX_NONE)
	{
		OutProblem = TEXT("Kein IESNA-Kopf oder keine Zeile TILT=NONE");
		return false;
	}
	TArray<FString> Words;
	Text.Mid(Tilt + TiltLine.Len()).ParseIntoArrayWS(Words);
	TArray<double> Values;
	for (const FString& Word : Words)
	{
		if (!Word.IsNumeric())
		{
			OutProblem = FString::Printf(TEXT("\"%s\" ist keine Zahl"), *Word);
			return false;
		}
		Values.Add(FCString::Atod(*Word));
	}

	// Kopf: Lampen, Lumen, Faktor, Zahl der Winkel, Art des Profils, Einheit, drei Masse, dann drei weitere Zahlen.
	constexpr int32 HeadCount = 13;
	if (Values.Num() < HeadCount)
	{
		OutProblem = TEXT("Der Kopf ist unvollstaendig");
		return false;
	}
	const int32 VerticalCount = FMath::RoundToInt32(Values[3]);
	const int32 HorizontalCount = FMath::RoundToInt32(Values[4]);
	if (VerticalCount < 1 || HorizontalCount < 1 || Values.Num() != HeadCount + VerticalCount + HorizontalCount + VerticalCount * HorizontalCount)
	{
		OutProblem = FString::Printf(TEXT("%d Zahlen passen nicht zu %d mal %d Winkeln"), Values.Num(), VerticalCount, HorizontalCount);
		return false;
	}
	if (!ReadAngles(Values, HeadCount, VerticalCount, OutProfile.VerticalDeg) || !ReadAngles(Values, HeadCount + VerticalCount, HorizontalCount, OutProfile.HorizontalDeg))
	{
		OutProblem = TEXT("Die Winkel steigen nicht");
		return false;
	}
	const double Factor = Values[2] * Values[10] * Values[11];
	for (int32 Index = HeadCount + VerticalCount + HorizontalCount; Index < Values.Num(); ++Index)
	{
		OutProfile.IntensityCd.Add(static_cast<float>(Values[Index] * Factor));
	}
	return true;
}

bool FSLLightProfileReader::Read(const FString& FileName, FSLLightProfile& OutProfile)
{
	FString Text;
	FString Problem = TEXT("Datei fehlt");
	if (!FFileHelper::LoadFileToString(Text, *FileName) || !Parse(Text, OutProfile, Problem))
	{
		UE_LOG(LogSLEditor, Error, TEXT("Lichtprofil %s nicht lesbar: %s"), *FileName, *Problem);
		return false;
	}
	return true;
}

bool FSLLightProfileReader::WriteTexture(UTextureLightProfile& Texture, const FString& FileName)
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *FileName))
	{
		UE_LOG(LogSLEditor, Error, TEXT("Lichtprofil %s fehlt"), *FileName);
		return false;
	}
	// Dieselben Schritte wie in UTextureFactory (EditorFactories.cpp), nur ohne Dialog.
	const FIESConverter Converter(Bytes.GetData(), static_cast<uint32>(Bytes.Num()));
	if (!Converter.IsValid())
	{
		UE_LOG(LogSLEditor, Error, TEXT("Lichtprofil %s: %s"), *FileName, Converter.GetError());
		return false;
	}
	const int32 Width = static_cast<int32>(Converter.GetWidth());
	const int32 Height = static_cast<int32>(Converter.GetHeight());
	Texture.Source.Init(Width, Height, /*NewNumSlices*/ 1, /*NewNumMips*/ 1, TSF_RGBA16F, Converter.GetRawData().GetData());
	Texture.AddressX = TA_Clamp;
	Texture.AddressY = TA_Clamp;
	Texture.CompressionSettings = TC_HDR;
	Texture.SRGB = false;
	Texture.MipGenSettings = TMGS_NoMipmaps;
	Texture.Brightness = Converter.GetBrightness();
	Texture.TextureMultiplier = Converter.GetMultiplier();
	Texture.PostEditChange();
	return true;
}
