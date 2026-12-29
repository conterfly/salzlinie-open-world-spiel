#include "SLMaterialAssets.h"

#include "Data/SLSurfaceTable.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialFunction.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialParameterCollection.h"
#include "SLAssetWriter.h"
#include "SLMasterMaterials.h"
#include "SLMaterialFunctions.h"
#include "SLMaterialParams.h"
#include "SLPrintMap.h"
#include "SLPuddleMap.h"
#include "SLRippleTexture.h"
#include "SLRoofMap.h"
#include "SLSurfaceTypes.h"
#include "SLTerrainAssets.h"
#include "SLTextureMaker.h"
#include "SLTextureSetTable.h"
#include "SLTrackMap.h"

namespace
{
	using FObjectSource = FSLMaterialAssets::FObjectSource;

	FString GetTextureName(const FString& Set, const TCHAR* Suffix)
	{
		return FString::Printf(TEXT("T_%s_%s"), *Set, Suffix);
	}

	/** nullptr, wenn das Asset nicht anlegbar ist. */
	template <typename AssetType>
	AssetType* FindOrCreate(FObjectSource Source, const FString& Name, bool& bOutIsNew)
	{
		bOutIsNew = false;
		return Cast<AssetType>(Source(AssetType::StaticClass(), Name, bOutIsNew));
	}

	bool BuildTextures(FObjectSource Source, const FSLTextureSetRow& Row)
	{
		bool bIsNew = false;
		const FString Set = Row.Name.ToString();
		if (Row.bMaskOnly)
		{
			UTexture2D* const Mask = FindOrCreate<UTexture2D>(Source, TEXT("T_") + Set, bIsNew);
			if (bIsNew && Mask != nullptr)
			{
				FSLTextureMaker::Write(*Mask, FSLTextureMaker::MakeMask(Row), FSLTextureMaker::EKind::Data);
			}
			return Mask != nullptr;
		}

		bool bIsNormalNew = false;
		bool bIsOrmNew = false;
		UTexture2D* const Color = FindOrCreate<UTexture2D>(Source, GetTextureName(Set, SLMaterialParams::BaseColor), bIsNew);
		UTexture2D* const Normal = FindOrCreate<UTexture2D>(Source, GetTextureName(Set, SLMaterialParams::Normal), bIsNormalNew);
		UTexture2D* const Orm = FindOrCreate<UTexture2D>(Source, GetTextureName(Set, SLMaterialParams::Orm), bIsOrmNew);
		if (Color == nullptr || Normal == nullptr || Orm == nullptr)
		{
			return false;
		}
		if (bIsNew || bIsNormalNew || bIsOrmNew)
		{
			const FSLTextureMaker::FImages Images = FSLTextureMaker::MakeImages(Row);
			if (bIsNew)
			{
				FSLTextureMaker::Write(*Color, Images.BaseColor, FSLTextureMaker::EKind::BaseColor);
			}
			if (bIsNormalNew)
			{
				FSLTextureMaker::Write(*Normal, Images.Normal, FSLTextureMaker::EKind::Normal);
			}
			if (bIsOrmNew)
			{
				FSLTextureMaker::Write(*Orm, Images.Orm, FSLTextureMaker::EKind::Data);
			}
		}
		return true;
	}

	struct FMapLook
	{
		const TCHAR* Name;
		ETextureRenderTargetFormat Format;
		int32 PixelCount;
		/** Wert, bis das Spiel den ersten schreibt. */
		FLinearColor Empty;
		TextureFilter Filter;
	};

	/** Läuft an allen Rändern um wie TSLWanderMap. nullptr, wenn das Asset nicht anlegbar ist. */
	UTextureRenderTarget2D* BuildMap(FObjectSource Source, const FMapLook& Look)
	{
		bool bIsNew = false;
		auto* const Map = FindOrCreate<UTextureRenderTarget2D>(Source, Look.Name, bIsNew);
		if (bIsNew && Map != nullptr)
		{
			Map->RenderTargetFormat = Look.Format;
			Map->ClearColor = Look.Empty;
			Map->AddressX = TA_Wrap;
			Map->AddressY = TA_Wrap;
			Map->Filter = Look.Filter;
			Map->bAutoGenerateMips = false;
			Map->InitAutoFormat(Look.PixelCount, Look.PixelCount);
			Map->UpdateResourceImmediate(/*bClearRenderTarget*/ true);
		}
		return Map;
	}

	bool BuildMasters(FObjectSource Source, const FSLMaterialParts& Parts)
	{
		for (const FString& Name : FSLMasterMaterials::GetNames())
		{
			bool bIsNew = false;
			UMaterial* const Material = FindOrCreate<UMaterial>(Source, Name, bIsNew);
			if (Material == nullptr || (bIsNew && !FSLMasterMaterials::Build(*Material, Name, Parts)))
			{
				return false;
			}
		}
		return true;
	}

	bool BuildInstances(FObjectSource Source)
	{
		bool bIsNew = false;
		auto* const Ground = FindOrCreate<UMaterialInstanceConstant>(Source, TEXT("MI_Landscape"), bIsNew);
		if (Ground == nullptr)
		{
			return false;
		}
		if (bIsNew)
		{
			Ground->SetParentEditorOnly(FSLMaterialAssets::LoadMaterial(TEXT("M_Landscape")));
			Ground->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::PuddleShare01), 1.0f);
			Ground->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::PrintShare01), 1.0f);
			for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
			{
				// Jede Bodenart hat einen gleichnamigen Texturensatz.
				if (!FSLMaterialAssets::SetTextures(*Ground, Type.Name, FString(Type.Name) + TEXT("_")))
				{
					return false;
				}
			}
			Ground->PostEditChange();
		}

		auto* const Concrete = FindOrCreate<UMaterialInstanceConstant>(Source, TEXT("MI_Concrete_01"), bIsNew);
		if (Concrete == nullptr)
		{
			return false;
		}
		if (bIsNew)
		{
			const FColor Color(168, 165, 158);
			Concrete->SetParentEditorOnly(FSLMaterialAssets::LoadMaterial(TEXT("M_Opaque")));
			Concrete->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::Color), FLinearColor::FromSRGBColor(Color));
			Concrete->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::SecondColor), FLinearColor::FromSRGBColor(Color));
			if (!FSLMaterialAssets::SetTextures(*Concrete, TEXT("Concrete")))
			{
				return false;
			}
			Concrete->PostEditChange();
		}
		return true;
	}
}

bool FSLMaterialAssets::Build(FObjectSource Source)
{
	const USLSurfaceTable* const Surfaces = FSLTerrainAssets::LoadTable();
	const USLTextureSetTable* const Textures = USLTextureSetTable::Load();
	if (Surfaces == nullptr || Textures == nullptr)
	{
		return false;
	}
	for (const FSLTextureSetRow& Row : Textures->Sets)
	{
		if (!BuildTextures(Source, Row))
		{
			return false;
		}
	}

	const FString DefaultSet = USLTextureSetTable::GetDefaultName();
	UObject* const Color = FSLAssetWriter::Load(GetFolder() / GetTextureName(DefaultSet, SLMaterialParams::BaseColor), UTexture2D::StaticClass());
	UObject* const Normal = FSLAssetWriter::Load(GetFolder() / GetTextureName(DefaultSet, SLMaterialParams::Normal), UTexture2D::StaticClass());
	UObject* const Orm = FSLAssetWriter::Load(GetFolder() / GetTextureName(DefaultSet, SLMaterialParams::Orm), UTexture2D::StaticClass());
	UObject* const DirtMask = FSLAssetWriter::Load(GetFolder() / (FString(TEXT("T_")) + USLTextureSetTable::GetDirtMaskName()), UTexture2D::StaticClass());
	if (Color == nullptr || Normal == nullptr || Orm == nullptr || DirtMask == nullptr)
	{
		return false;
	}

	bool bIsNew = false;
	auto* const World = FindOrCreate<UMaterialParameterCollection>(Source, TEXT("MPC_World"), bIsNew);
	if (World == nullptr)
	{
		return false;
	}
	if (bIsNew)
	{
		FSLMaterialFunctions::FillWorldParams(*World);
	}
	const FLinearColor NoTrack(FSLTrackMap::Never, 0.0f, 0.0f, 0.0f);
	// Uhren, Dachhöhen und Stockwerke haben Sprünge, dazwischen gibt es nichts zu mischen. Nur Senken sind weich.
	UTextureRenderTarget2D* const Tracks = BuildMap(Source, { TrackTextureName, RTF_R32f, FSLTrackMap::PixelCount, NoTrack, TF_Nearest });
	UTextureRenderTarget2D* const Tires = BuildMap(Source, { TireTextureName, RTF_R32f, FSLTrackMap::PixelCount, NoTrack, TF_Nearest });
	UTextureRenderTarget2D* const Roofs = BuildMap(Source, { RoofTextureName, RTF_RGBA32f, FSLRoofMap::PixelCount, FLinearColor(FSLRoofMap::OpenSky, 1.0f, 1.0f, 1.0f), TF_Nearest });
	UTextureRenderTarget2D* const Hollows = BuildMap(Source, { PuddleTextureName, RTF_R8, FSLPuddleMap::PixelCount, FLinearColor::Transparent, TF_Bilinear });
	UTextureRenderTarget2D* const Marks = BuildMap(Source, { PrintTextureName, RTF_RG8, FSLPrintMap::PixelCount, FLinearColor::Transparent, TF_Nearest });
	auto* const Ripple = FindOrCreate<UTexture2D>(Source, RainRippleName, bIsNew);
	if (Tracks == nullptr || Tires == nullptr || Roofs == nullptr || Hollows == nullptr || Marks == nullptr || Ripple == nullptr)
	{
		return false;
	}
	if (bIsNew)
	{
		FSLRippleTexture::Write(*Ripple);
	}

	auto* const Wetness = FindOrCreate<UMaterialFunction>(Source, TEXT("MF_Wetness"), bIsNew);
	if (Wetness == nullptr || (bIsNew && !FSLMaterialFunctions::BuildWetness(*Wetness, *World, *Roofs, *Tires)))
	{
		return false;
	}
	auto* const Puddle = FindOrCreate<UMaterialFunction>(Source, TEXT("MF_Puddle"), bIsNew);
	if (Puddle == nullptr || (bIsNew && !FSLMaterialFunctions::BuildPuddle(*Puddle, *World, *Hollows, *Ripple)))
	{
		return false;
	}
	auto* const Prints = FindOrCreate<UMaterialFunction>(Source, TEXT("MF_Prints"), bIsNew);
	if (Prints == nullptr || (bIsNew && !FSLMaterialFunctions::BuildPrints(*Prints, *World, *Marks)))
	{
		return false;
	}
	auto* const Dirt = FindOrCreate<UMaterialFunction>(Source, TEXT("MF_Dirt"), bIsNew);
	if (Dirt == nullptr || (bIsNew && !FSLMaterialFunctions::BuildDirt(*Dirt, *World, *CastChecked<UTexture>(DirtMask))))
	{
		return false;
	}
	auto* const Triplanar = FindOrCreate<UMaterialFunction>(Source, TEXT("MF_Triplanar"), bIsNew);
	if (Triplanar == nullptr || (bIsNew && !FSLMaterialFunctions::BuildTriplanar(*Triplanar)))
	{
		return false;
	}

	const FSLMaterialParts Parts
	{
		*World, *Wetness, *Puddle, *Prints, *Dirt, *Triplanar,
		*CastChecked<UTexture>(Color), *CastChecked<UTexture>(Normal), *CastChecked<UTexture>(Orm), *Tracks, *Surfaces
	};
	return BuildMasters(Source, Parts) && BuildInstances(Source);
}

UMaterialInterface* FSLMaterialAssets::LoadMaterial(const TCHAR* Name)
{
	return Cast<UMaterialInterface>(FSLAssetWriter::Load(GetFolder() / Name, UMaterialInterface::StaticClass()));
}

bool FSLMaterialAssets::SetTextures(UMaterialInstanceConstant& Instance, const FString& Set, const FString& Prefix)
{
	for (const TCHAR* const Suffix : { SLMaterialParams::BaseColor, SLMaterialParams::Normal, SLMaterialParams::Orm })
	{
		UTexture* const Texture = Cast<UTexture>(FSLAssetWriter::Load(GetFolder() / GetTextureName(Set, Suffix), UTexture::StaticClass()));
		if (Texture == nullptr)
		{
			return false;
		}
		Instance.SetTextureParameterValueEditorOnly(FMaterialParameterInfo(FName(*(Prefix + Suffix))), Texture);
	}
	return true;
}
