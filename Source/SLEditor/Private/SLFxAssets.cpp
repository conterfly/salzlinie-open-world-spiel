#include "SLFxAssets.h"

#include "Data/SLSurfaceTable.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameplayTagsManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/Paths.h"
#include "SLAssetWriter.h"
#include "SLCsvStructList.h"
#include "SLFxBurstComponent.h"
#include "SLFxDef.h"
#include "SLFxMaterials.h"
#include "SLFxSettings.h"
#include "SLFxTags.h"
#include "SLLog.h"
#include "SLMaterialAssets.h"
#include "SLRainSplashComponent.h"
#include "SLSkyDome.h"
#include "SLSmokeBook.h"
#include "SLTerrainAssets.h"

namespace
{
	UTexture2D* BuildBook(FSLFxAssets::FObjectSource Source, const TCHAR* Name, FImage (*MakeImage)())
	{
		bool bIsNew = false;
		auto* const Texture = Cast<UTexture2D>(Source(UTexture2D::StaticClass(), Name, bIsNew));
		if (Texture != nullptr && bIsNew)
		{
			UE_LOG(LogSLEditor, Display, TEXT("Rechne die Stroemung fuer %s, das dauert etwa eine Minute"), Name);
			Texture->Source.Init(MakeImage());
			// Es sind Zahlen, keine Farben.
			Texture->SRGB = false;
			Texture->CompressionSettings = TC_BC7;
			Texture->LODGroup = TEXTUREGROUP_Effects;
			Texture->PostEditChange();
		}
		return Texture;
	}

	/** Lauter gleiche Vierecke am Nullpunkt. In der Farbe steht die Nummer, den Rest macht das Material. */
	UStaticMesh* BuildQuads(FSLFxAssets::FObjectSource Source, const FString& Name, int32 Count, UMaterialInterface& Material, FName Slot)
	{
		bool bIsNew = false;
		auto* const Mesh = Cast<UStaticMesh>(Source(UStaticMesh::StaticClass(), Name, bIsNew));
		if (Mesh == nullptr || !bIsNew)
		{
			return Mesh;
		}
		constexpr int32 ByteCount = 256;
		TArray<FSLSkyDome::FQuad> Quads;
		Quads.Reserve(Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Quads.Add({ { FVector3f(-1.0f, 0.0f, 1.0f), FVector3f(-1.0f, 0.0f, -1.0f), FVector3f(1.0f, 0.0f, -1.0f), FVector3f(1.0f, 0.0f, 1.0f) },
				FColor(static_cast<uint8>(Index % ByteCount), static_cast<uint8>(Index / ByteCount), 0, 0) });
		}
		return FSLSkyDome::Write(*Mesh, Quads, Material, Slot) ? Mesh : nullptr;
	}

	bool LoadEffects(TArray<TObjectPtr<USLFxDef>>& OutEffects)
	{
		constexpr int32 GroupDepth = 3;
		for (const FGameplayTag& Tag : UGameplayTagsManager::Get().RequestGameplayTagChildren(SLFxTags::Fx))
		{
			TArray<FString> Levels;
			Tag.ToString().ParseIntoArray(Levels, TEXT("."));
			// SL.Fx.Tire ist nur eine Überschrift, SL.Fx.Tire.Smoke ein Effekt.
			if (Levels.Num() <= GroupDepth)
			{
				continue;
			}
			USLFxDef* const Def = FSLFxAssets::LoadEffect(Levels[GroupDepth - 1] + Levels[GroupDepth]);
			if (Def == nullptr)
			{
				return false;
			}
			OutEffects.Add(Def);
		}
		return !OutEffects.IsEmpty();
	}
}

bool FSLFxAssets::Build(FObjectSource Source)
{
	auto* const World = Cast<UMaterialParameterCollection>(FSLAssetWriter::Load(FSLMaterialAssets::GetFolder() / TEXT("MPC_World"), UMaterialParameterCollection::StaticClass()));
	auto* const Roofs = Cast<UTexture>(FSLAssetWriter::Load(FSLMaterialAssets::GetFolder() / FSLMaterialAssets::RoofTextureName, UTextureRenderTarget2D::StaticClass()));
	USLSurfaceTable* const Surfaces = FSLTerrainAssets::LoadTable();
	UTexture2D* const Smoke = BuildBook(Source, TEXT("T_FxSmoke"), &FSLSmokeBook::MakeSmoke);
	UTexture2D* const Fire = BuildBook(Source, TEXT("T_FxFire"), &FSLSmokeBook::MakeFire);
	TArray<TObjectPtr<USLFxDef>> Effects;
	if (World == nullptr || Roofs == nullptr || Surfaces == nullptr || Smoke == nullptr || Fire == nullptr || !LoadEffects(Effects))
	{
		return false;
	}

	bool bIsNew = false;
	TArray<TObjectPtr<UMaterialInterface>> Materials;
	for (int32 Index = 0; Index < static_cast<int32>(ESLFxLook::Count); ++Index)
	{
		const ESLFxLook Look = static_cast<ESLFxLook>(Index);
		auto* const Material = Cast<UMaterial>(Source(UMaterial::StaticClass(), FSLFxMaterials::GetName(Look), bIsNew));
		if (Material == nullptr || (bIsNew && !FSLFxMaterials::Build(*Material, Look, *World, Look == ESLFxLook::Smoke ? Smoke : Fire)))
		{
			return false;
		}
		Materials.Add(Material);
	}
	auto* const SplashMaterial = Cast<UMaterial>(Source(UMaterial::StaticClass(), FSLFxMaterials::SplashName, bIsNew));
	if (SplashMaterial == nullptr || (bIsNew && !FSLFxMaterials::BuildSplash(*SplashMaterial, *World, *Roofs)))
	{
		return false;
	}

	TArray<TObjectPtr<UStaticMesh>> Meshes;
	for (const int32 Count : USLFxBurstComponent::QuadCounts)
	{
		UStaticMesh* const Mesh = BuildQuads(Source, FString::Printf(TEXT("SM_Fx_%d"), Count), Count, *Materials[0], TEXT("Fx"));
		if (Mesh == nullptr)
		{
			return false;
		}
		Meshes.Add(Mesh);
	}
	UStaticMesh* const SplashMesh = BuildQuads(Source, TEXT("SM_RainSplash"), USLRainSplashComponent::SplashCount, *SplashMaterial, TEXT("Splash"));
	auto* const Settings = Cast<USLFxSettings>(Source(USLFxSettings::StaticClass(), TEXT("DA_FxSettings"), bIsNew));
	if (SplashMesh == nullptr || Settings == nullptr || !bIsNew)
	{
		return SplashMesh != nullptr && Settings != nullptr;
	}
	// Die Vierecke wandern erst im Material an ihren Platz, die Engine kennt nur den Nullpunkt.
	const FVector Reach(USLRainSplashComponent::FieldSizeCm / 2.0);
	SplashMesh->SetPositiveBoundsExtension(Reach);
	SplashMesh->SetNegativeBoundsExtension(Reach);
	SplashMesh->CalculateExtendedBounds();
	Settings->Effects = Effects;
	Settings->Meshes = Meshes;
	Settings->Materials = Materials;
	Settings->Surfaces = Surfaces;
	Settings->SplashMesh = SplashMesh;
	Settings->SplashMaterial = SplashMaterial;
	return FSLCsvStructList::ReadFile(FPaths::ProjectDir() / TEXT("SourceData/028_Partikel/SLFxPart.csv"), *Settings, GET_MEMBER_NAME_CHECKED(USLFxSettings, Parts));
}

USLFxDef* FSLFxAssets::LoadEffect(const FString& Name)
{
	return Cast<USLFxDef>(FSLAssetWriter::Load(GetFolder() / (TEXT("DA_Fx_") + Name), USLFxDef::StaticClass()));
}

USLFxSettings* FSLFxAssets::LoadSettings()
{
	return Cast<USLFxSettings>(FSLAssetWriter::Load(GetFolder() / TEXT("DA_FxSettings"), USLFxSettings::StaticClass()));
}
