#include "SLSkyAssets.h"

#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/VolumeTexture.h"
#include "Materials/Material.h"
#include "Materials/MaterialParameterCollection.h"
#include "SLAssetWriter.h"
#include "SLCloudSettings.h"
#include "SLSkyDef.h"
#include "SLSkyDome.h"
#include "SLSkyImages.h"
#include "SLSkyMaterials.h"
#include "SLStarTable.h"

namespace
{
	const TCHAR* const CloudSettingsName = TEXT("DA_CloudSettings");

	/** Gilt beim Start der Karte. Ein paar Wolken zeigen gleich, ob alles läuft. */
	const TCHAR* const StartSkyName = TEXT("DA_Sky_Fair");

	/** nullptr, wenn das Asset nicht anlegbar ist. */
	template <typename AssetType>
	AssetType* FindOrCreateSky(FSLSkyAssets::FObjectSource Source, const TCHAR* Name, bool& bOutIsNew)
	{
		bOutIsNew = false;
		return Cast<AssetType>(Source(AssetType::StaticClass(), Name, bOutIsNew));
	}

	UTexture2D* BuildWeather(FSLSkyAssets::FObjectSource Source, TConstArrayView<FColor> Pixels)
	{
		bool bIsNew = false;
		UTexture2D* const Texture = FindOrCreateSky<UTexture2D>(Source, TEXT("T_WeatherMap"), bIsNew);
		if (Texture != nullptr && bIsNew)
		{
			FImage Image(USLCloudSettings::WeatherSize, USLCloudSettings::WeatherSize, ERawImageFormat::BGRA8, EGammaSpace::Linear);
			const TArrayView64<FColor> Target = Image.AsBGRA8();
			for (int32 Index = 0; Index < Pixels.Num(); ++Index)
			{
				Target[Index] = Pixels[Index];
			}
			Texture->Source.Init(Image);
			Texture->SRGB = false;
			// Unkomprimiert, sonst rechnet die CPU andere Wolken als die Grafikkarte.
			Texture->CompressionSettings = TC_VectorDisplacementmap;
			Texture->MipGenSettings = TMGS_NoMipmaps;
			Texture->NeverStream = true;
			Texture->PostEditChange();
		}
		return Texture;
	}

	UVolumeTexture* BuildNoise(FSLSkyAssets::FObjectSource Source, const TCHAR* Name, int32 Size, const TArray<uint8>& Voxels)
	{
		bool bIsNew = false;
		UVolumeTexture* const Texture = FindOrCreateSky<UVolumeTexture>(Source, Name, bIsNew);
		if (Texture != nullptr && bIsNew)
		{
			Texture->SRGB = false;
			Texture->CompressionSettings = TC_Grayscale;
			Texture->MipGenSettings = TMGS_NoMipmaps;
			Texture->NeverStream = true;
			const auto Read = [&Voxels, Size](int32 X, int32 Y, int32 Z, void* OutValue)
			{
				*static_cast<uint8*>(OutValue) = Voxels[(Z * Size + Y) * Size + X];
			};
			// Ruft PostEditChange selbst auf.
			if (!Texture->UpdateSourceFromFunction(Read, Size, Size, Size, TSF_G8))
			{
				return nullptr;
			}
		}
		return Texture;
	}

	UTexture2D* BuildPicture(FSLSkyAssets::FObjectSource Source, const TCHAR* Name, FImage (*Draw)(), bool bColor)
	{
		bool bIsNew = false;
		UTexture2D* const Texture = FindOrCreateSky<UTexture2D>(Source, Name, bIsNew);
		if (Texture != nullptr && bIsNew)
		{
			Texture->Source.Init(Draw());
			Texture->SRGB = true;
			Texture->CompressionSettings = bColor ? TC_Default : TC_Grayscale;
			// Das Material liest immer die feinste Stufe.
			Texture->MipGenSettings = TMGS_NoMipmaps;
			Texture->NeverStream = true;
			Texture->PostEditChange();
		}
		return Texture;
	}

	UStaticMesh* BuildDome(FSLSkyAssets::FObjectSource Source, UMaterialInterface& NightSky)
	{
		bool bIsNew = false;
		UStaticMesh* const Mesh = FindOrCreateSky<UStaticMesh>(Source, TEXT("SM_SkyDome"), bIsNew);
		if (Mesh == nullptr || !bIsNew)
		{
			return Mesh;
		}
		const USLStarTable* const Table = USLStarTable::Load();
		return Table != nullptr && FSLSkyDome::Write(*Mesh, FSLSkyDome::MakeQuads(Table->Stars), NightSky, TEXT("Sky")) ? Mesh : nullptr;
	}
}

bool FSLSkyAssets::Build(FObjectSource Source)
{
	const TArray<FColor> WeatherPixels = FSLSkyImages::MakeWeather(USLCloudSettings::WeatherSize);
	UTexture2D* const Weather = BuildWeather(Source, WeatherPixels);
	const TArray<uint8> ShapeVoxels = FSLSkyImages::MakeCloudNoise(FSLSkyImages::ShapeNoiseSize, 5, 801);
	UVolumeTexture* const ShapeNoise = BuildNoise(Source, TEXT("T_CloudShape"), FSLSkyImages::ShapeNoiseSize, ShapeVoxels);
	UVolumeTexture* const DetailNoise = BuildNoise(Source, TEXT("T_CloudDetail"), FSLSkyImages::DetailNoiseSize, FSLSkyImages::MakeCloudNoise(FSLSkyImages::DetailNoiseSize, 4, 901));
	UTexture2D* const MilkyWay = BuildPicture(Source, TEXT("T_MilkyWay"), &FSLSkyImages::MakeMilkyWay, /*bColor*/ true);
	UTexture2D* const Moon = BuildPicture(Source, TEXT("T_Moon"), &FSLSkyImages::MakeMoon, /*bColor*/ false);
	if (Weather == nullptr || ShapeNoise == nullptr || DetailNoise == nullptr || MilkyWay == nullptr || Moon == nullptr)
	{
		return false;
	}

	bool bIsNew = false;
	auto* const Params = FindOrCreateSky<UMaterialParameterCollection>(Source, TEXT("MPC_Sky"), bIsNew);
	if (Params == nullptr)
	{
		return false;
	}
	if (bIsNew)
	{
		FSLSkyMaterials::FillParams(*Params);
	}
	UMaterial* const Clouds = FindOrCreateSky<UMaterial>(Source, TEXT("M_VolumetricCloud"), bIsNew);
	if (Clouds == nullptr || (bIsNew && !FSLSkyMaterials::BuildClouds(*Clouds, *Params, *Weather, *ShapeNoise, *DetailNoise)))
	{
		return false;
	}
	UMaterial* const NightSky = FindOrCreateSky<UMaterial>(Source, TEXT("M_NightSky"), bIsNew);
	if (NightSky == nullptr || (bIsNew && !FSLSkyMaterials::BuildNightSky(*NightSky, *Params, *MilkyWay, *Moon)))
	{
		return false;
	}
	UStaticMesh* const Dome = BuildDome(Source, *NightSky);
	auto* const Settings = FindOrCreateSky<USLCloudSettings>(Source, CloudSettingsName, bIsNew);
	if (Dome == nullptr || Settings == nullptr)
	{
		return false;
	}
	if (bIsNew)
	{
		Settings->WeatherPixels = WeatherPixels;
		static_assert(USLCloudSettings::NoiseSize * 2 == FSLSkyImages::ShapeNoiseSize);
		Settings->NoiseVoxels = FSLSkyImages::HalveVoxels(ShapeVoxels, FSLSkyImages::ShapeNoiseSize);
		Settings->CloudMaterial = Clouds;
		Settings->SkyParams = Params;
		Settings->DomeMesh = Dome;
		Settings->StartSky = Cast<USLSkyDef>(FSLAssetWriter::Load(GetFolder() / StartSkyName, USLSkyDef::StaticClass()));
	}
	return Settings->StartSky != nullptr;
}

USLCloudSettings* FSLSkyAssets::LoadSettings()
{
	return Cast<USLCloudSettings>(FSLAssetWriter::Load(GetFolder() / CloudSettingsName, USLCloudSettings::StaticClass()));
}
