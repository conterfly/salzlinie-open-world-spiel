#include "SLNightLightAssets.h"

#include "Engine/Blueprint.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureLightProfile.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/Paths.h"
#include "SLAssetWriter.h"
#include "SLBuildingAssets.h"
#include "SLCsvStructList.h"
#include "SLFarLightMaterial.h"
#include "SLLampComponent.h"
#include "SLLampShapes.h"
#include "SLLightDef.h"
#include "SLLightProfileReader.h"
#include "SLMaterialAssets.h"
#include "SLMaterialParams.h"
#include "SLNightLightSettings.h"
#include "SLSkyDome.h"
#include "SLStaticMeshWriter.h"
#include "SLStreetLamp.h"

namespace
{
	/** Lichter mit eigener IES-Datei. Leuchtreklame strahlt als einfacher Kegel. */
	const TCHAR* const ProfileNames[] = { TEXT("StreetLED"), TEXT("Sodium"), TEXT("Shop"), TEXT("Headlight"), TEXT("HeadlightHigh") };

	struct FNeon
	{
		const TCHAR* Name;
		FColor Color;
	};

	// Kein Kanal unter 45 oder über 240, das ist der erlaubte Bereich für Grundfarben (SL.Render.025.AlbedoRange).
	const FNeon NeonColors[] =
	{
		{ TEXT("Red"), FColor(240, 50, 45) }, { TEXT("Pink"), FColor(240, 60, 165) }, { TEXT("Cyan"), FColor(45, 225, 240) },
		{ TEXT("Amber"), FColor(240, 150, 45) }, { TEXT("Violet"), FColor(140, 70, 240) }, { TEXT("Mint"), FColor(60, 240, 150) }
	};

	FString GetProfileFile(const TCHAR* Name)
	{
		return FPaths::ProjectDir() / TEXT("SourceData/027_Nachtlicht/IES") / FString(Name) + TEXT(".ies");
	}

	bool BuildProfiles(FSLNightLightAssets::FObjectSource Source)
	{
		for (const TCHAR* const Name : ProfileNames)
		{
			bool bIsNew = false;
			auto* const Texture = Cast<UTextureLightProfile>(Source(UTextureLightProfile::StaticClass(), FString(TEXT("T_IES_")) + Name, bIsNew));
			USLLightDef* const Def = FSLNightLightAssets::LoadLight(Name);
			if (Texture == nullptr || Def == nullptr)
			{
				return false;
			}
			if (!bIsNew)
			{
				continue;
			}
			if (!FSLLightProfileReader::WriteTexture(*Texture, GetProfileFile(Name)) || !FSLLightProfileReader::Read(GetProfileFile(Name), Def->Profile))
			{
				return false;
			}
			Def->ProfileTexture = Texture;
			Def->ProfileFluxLm = static_cast<float>(Def->Profile.GetFluxLm());
			Def->MarkPackageDirty();
			// Der CSV-Import hat die Definition schon gespeichert, das Profil kam erst jetzt dazu.
			if (!FSLAssetWriter::Save(*Def))
			{
				return false;
			}
		}
		return true;
	}

	/** Leuchtendes Material. nullptr mit Log-Fehler, wenn M_Emissive fehlt. */
	UMaterialInterface* BuildGlow(FSLNightLightAssets::FObjectSource Source, const FString& Name, const FLinearColor& Color, float CdPerM2)
	{
		UMaterialInterface* const Master = FSLMaterialAssets::LoadMaterial(TEXT("M_Emissive"));
		bool bIsNew = false;
		auto* const Instance = Cast<UMaterialInstanceConstant>(Source(UMaterialInstanceConstant::StaticClass(), Name, bIsNew));
		if (Master == nullptr || Instance == nullptr)
		{
			return nullptr;
		}
		if (bIsNew)
		{
			Instance->SetParentEditorOnly(Master);
			Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::Color), Color);
			Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::SecondColor), Color);
			Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::LitBrightness), CdPerM2);
			Instance->PostEditChange();
		}
		return Instance;
	}

	/** Farbe einer Lampe, so hell wie eine Grundfarbe sein darf. */
	FLinearColor MakeLampColor(float ColorKelvin)
	{
		constexpr float Brightest = 0.85f;
		constexpr float Darkest = 0.04f;
		const FLinearColor Color = FLinearColor::MakeFromColorTemperature(ColorKelvin);
		const float Scale = Brightest / FMath::Max3(Color.R, Color.G, Color.B);
		return FLinearColor(FMath::Max(Color.R * Scale, Darkest), FMath::Max(Color.G * Scale, Darkest), FMath::Max(Color.B * Scale, Darkest));
	}

	UStaticMesh* BuildLampMesh(FSLNightLightAssets::FObjectSource Source, const TCHAR* Name, const FSLMeshShape& Shape, UMaterialInterface* Glow)
	{
		UMaterialInterface* const Metal = Cast<UMaterialInterface>(FSLAssetWriter::Load(FSLBuildingAssets::GetFolder() / TEXT("MI_Metal"), UMaterialInterface::StaticClass()));
		bool bIsNew = false;
		auto* const Mesh = Cast<UStaticMesh>(Source(UStaticMesh::StaticClass(), Name, bIsNew));
		if (Mesh == nullptr || Metal == nullptr || Glow == nullptr)
		{
			return nullptr;
		}
		const auto FindMaterial = [Metal, Glow](FName Slot) { return Slot == FSLLampShapes::GlowSlot ? Glow : Metal; };
		return !bIsNew || FSLStaticMeshWriter::Write(*Mesh, Shape, FindMaterial, /*Surface*/ nullptr) ? Mesh : nullptr;
	}

	bool BuildStreetLamp(FSLNightLightAssets::FObjectSource Source, FSLNightLightAssets::FBlueprintSource BlueprintSource, bool bSodium)
	{
		const TCHAR* const Suffix = bSodium ? TEXT("_Sodium") : TEXT("");
		const USLLightDef* const Light = FSLNightLightAssets::LoadLight(bSodium ? TEXT("Sodium") : TEXT("StreetLED"));
		if (Light == nullptr)
		{
			return false;
		}
		UMaterialInterface* const Glow = BuildGlow(Source, FString(TEXT("MI_StreetLamp_Glow")) + Suffix, MakeLampColor(Light->ColorKelvin), Light->GlowCdM2);
		UStaticMesh* const Pole = BuildLampMesh(Source, *(FString(TEXT("SM_StreetLamp")) + Suffix), FSLLampShapes::MakeStreetLamp(bSodium), Glow);
		UStaticMesh* const Glass = BuildLampMesh(Source, *(FString(TEXT("SM_StreetLamp_Glass")) + Suffix), FSLLampShapes::MakeStreetGlass(bSodium), Glow);
		UBlueprint* const Blueprint = Cast<UBlueprint>(BlueprintSource(ASLStreetLamp::StaticClass(), FString(TEXT("BP_StreetLamp")) + Suffix));
		if (Pole == nullptr || Glass == nullptr || Blueprint == nullptr || Blueprint->GeneratedClass == nullptr)
		{
			return false;
		}
		// Nur einen leeren Blueprint füllen, eigene Änderungen bleiben.
		auto* const Defaults = CastChecked<ASLStreetLamp>(Blueprint->GeneratedClass->GetDefaultObject());
		if (Defaults->GetLamp().GetLightDef() == nullptr)
		{
			Defaults->SetUp(Pole, Glass, Light);
			Blueprint->MarkPackageDirty();
		}
		return true;
	}

	/** Winziges Viereck. M_FarLight zieht es auf, deshalb braucht die Engine einen großzügigen Umriss. */
	UStaticMesh* BuildFarMesh(FSLNightLightAssets::FObjectSource Source)
	{
		bool bIsNew = false;
		auto* const Material = Cast<UMaterial>(Source(UMaterial::StaticClass(), FSLFarLightMaterial::MaterialName, bIsNew));
		if (Material == nullptr || (bIsNew && !FSLFarLightMaterial::Build(*Material)))
		{
			return nullptr;
		}
		auto* const Mesh = Cast<UStaticMesh>(Source(UStaticMesh::StaticClass(), TEXT("SM_FarLight"), bIsNew));
		if (Mesh == nullptr || !bIsNew)
		{
			return Mesh;
		}
		constexpr float HalfCm = 0.5f;
		constexpr double ReachCm = 1000.0;
		const FSLSkyDome::FQuad Quad =
		{
			{ FVector3f(0.0f, -HalfCm, HalfCm), FVector3f(0.0f, -HalfCm, -HalfCm), FVector3f(0.0f, HalfCm, -HalfCm), FVector3f(0.0f, HalfCm, HalfCm) }, FColor::White
		};
		if (!FSLSkyDome::Write(*Mesh, MakeArrayView(&Quad, 1), *Material, TEXT("Far")))
		{
			return nullptr;
		}
		Mesh->SetPositiveBoundsExtension(FVector(ReachCm));
		Mesh->SetNegativeBoundsExtension(FVector(ReachCm));
		Mesh->CalculateExtendedBounds();
		return Mesh;
	}
}

bool FSLNightLightAssets::Build(FObjectSource Source, FBlueprintSource BlueprintSource)
{
	if (!BuildProfiles(Source) || !BuildStreetLamp(Source, BlueprintSource, /*bSodium*/ false) || !BuildStreetLamp(Source, BlueprintSource, /*bSodium*/ true))
	{
		return false;
	}
	USLLightDef* const Shop = LoadLight(TEXT("Shop"));
	USLLightDef* const Neon = LoadLight(TEXT("Neon"));
	USLLightDef* const LowBeam = LoadLight(TEXT("Headlight"));
	USLLightDef* const HighBeam = LoadLight(TEXT("HeadlightHigh"));
	if (Shop == nullptr || Neon == nullptr || LowBeam == nullptr || HighBeam == nullptr)
	{
		return false;
	}
	TArray<TObjectPtr<UMaterialInterface>> NeonMaterials;
	for (const FNeon& Entry : NeonColors)
	{
		NeonMaterials.Add(BuildGlow(Source, FString(TEXT("MI_Neon_")) + Entry.Name, FLinearColor::FromSRGBColor(Entry.Color), Neon->GlowCdM2));
	}
	UMaterialInterface* const ShopGlow = BuildGlow(Source, TEXT("MI_ShopLamp_Glow"), MakeLampColor(Shop->ColorKelvin), Shop->GlowCdM2);
	UStaticMesh* const ShopLamp = BuildLampMesh(Source, TEXT("SM_ShopLamp"), FSLLampShapes::MakeShopLamp(), ShopGlow);
	UStaticMesh* const NeonFrame = BuildLampMesh(Source, TEXT("SM_NeonFrame"), FSLLampShapes::MakeNeonFrame(), NeonMaterials[0]);
	UStaticMesh* const FarMesh = BuildFarMesh(Source);
	if (ShopLamp == nullptr || NeonFrame == nullptr || FarMesh == nullptr || NeonMaterials.Contains(nullptr))
	{
		return false;
	}

	bool bIsNew = false;
	auto* const Settings = Cast<USLNightLightSettings>(Source(USLNightLightSettings::StaticClass(), TEXT("DA_NightLightSettings"), bIsNew));
	if (Settings == nullptr || !bIsNew)
	{
		return Settings != nullptr;
	}
	Settings->ShopLight = Shop;
	Settings->ShopLampMesh = ShopLamp;
	Settings->NeonLight = Neon;
	Settings->NeonMesh = NeonFrame;
	Settings->NeonMaterials = NeonMaterials;
	Settings->LowBeam = LowBeam;
	Settings->HighBeam = HighBeam;
	Settings->FarMesh = FarMesh;
	return FSLCsvStructList::ReadFile(FPaths::ProjectDir() / TEXT("SourceData/027_Nachtlicht/SLWindowHours.csv"), *Settings, GET_MEMBER_NAME_CHECKED(USLNightLightSettings, WindowHours));
}

USLLightDef* FSLNightLightAssets::LoadLight(const TCHAR* Name)
{
	return Cast<USLLightDef>(FSLAssetWriter::Load(GetFolder() / (FString(TEXT("DA_Light_")) + Name), USLLightDef::StaticClass()));
}

UClass* FSLNightLightAssets::LoadLampClass(bool bSodium)
{
	const UBlueprint* const Blueprint = Cast<UBlueprint>(FSLAssetWriter::Load(GetFolder() / (bSodium ? TEXT("BP_StreetLamp_Sodium") : TEXT("BP_StreetLamp")), UBlueprint::StaticClass()));
	return Blueprint != nullptr ? Blueprint->GeneratedClass.Get() : nullptr;
}

USLNightLightSettings* FSLNightLightAssets::LoadSettings()
{
	return Cast<USLNightLightSettings>(FSLAssetWriter::Load(GetFolder() / TEXT("DA_NightLightSettings"), USLNightLightSettings::StaticClass()));
}
