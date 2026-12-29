#include "SLBuildingAssets.h"

#include "Engine/StaticMesh.h"
#include "MaterialEditingLibrary.h"
#include "Materials/MaterialInstanceConstant.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLAssetWriter.h"
#include "SLBuildingKit.h"
#include "SLMaterialAssets.h"
#include "SLMaterialParams.h"
#include "SLMeshShape.h"
#include "SLPartCatalog.h"
#include "SLPartShapes.h"
#include "SLPartShapeTable.h"
#include "SLStaticMeshWriter.h"
#include "SLTerrainAssets.h"

namespace
{
	using FMaterialMap = TMap<FName, TObjectPtr<UMaterialInterface>>;

	UPhysicalMaterial* LoadSurface(const TCHAR* Name)
	{
		return Cast<UPhysicalMaterial>(FSLAssetWriter::Load(FSLTerrainAssets::GetFolder() / (FString(TEXT("PM_")) + Name), UPhysicalMaterial::StaticClass()));
	}

	bool FillInstance(UMaterialInstanceConstant& Instance, UMaterialInterface& Master, const FSLFacadeMaterialRow& Row)
	{
		Instance.SetParentEditorOnly(&Master);
		Instance.SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::Color), Row.Color);
		Instance.SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::SecondColor), Row.SecondColor);
		Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::RoughnessFactor), Row.RoughnessFactor);
		Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::MetallicFactor), Row.MetallicFactor);
		Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::TextureSizeM), Row.TextureSizeM);
		Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::PuddleShare01), Row.PuddleShare01);
		Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::PrintShare01), Row.PrintShare01);
		const bool bComplete = FSLMaterialAssets::SetTextures(Instance, Row.TextureSet.ToString());
		Instance.PostEditChange();
		return bComplete;
	}

	/** Fensterglas: Zimmer hinter dem Glas statt einer Textur. */
	void FillGlass(UMaterialInstanceConstant& Instance, UMaterialInterface& Master)
	{
		constexpr float GlassRoughness = 0.08f;
		/** Leuchtdichte einer weißen Wand in einem hellen Zimmer, in cd/m². */
		constexpr float RoomCdPerM2 = 150.0f;
		Instance.SetParentEditorOnly(&Master);
		Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::RoughnessFactor), GlassRoughness);
		Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::LitBrightness), RoomCdPerM2);
		Instance.SetStaticSwitchParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::UseRoom), true);
		// Übersetzt das Material mit dem umgelegten Schalter neu.
		UMaterialEditingLibrary::UpdateMaterialInstance(&Instance);
	}

	bool BuildMaterials(FSLBuildingAssets::FObjectSource Source, const USLPartShapeTable& Table, FMaterialMap& OutMaterials)
	{
		UMaterialInterface* const Opaque = FSLMaterialAssets::LoadMaterial(TEXT("M_Opaque"));
		UMaterialInterface* const Emissive = FSLMaterialAssets::LoadMaterial(TEXT("M_Emissive"));
		if (Opaque == nullptr || Emissive == nullptr)
		{
			return false;
		}
		for (const FSLFacadeMaterialRow& Row : Table.Materials)
		{
			bool bIsNew = false;
			auto* const Instance = Cast<UMaterialInstanceConstant>(Source(UMaterialInstanceConstant::StaticClass(), TEXT("MI_") + Row.Name.ToString(), bIsNew));
			if (Instance == nullptr || (bIsNew && !FillInstance(*Instance, *Opaque, Row)))
			{
				return false;
			}
			OutMaterials.Add(Row.Name, Instance);
		}

		bool bIsNew = false;
		auto* const Glass = Cast<UMaterialInstanceConstant>(Source(UMaterialInstanceConstant::StaticClass(), TEXT("MI_") + FSLMeshShape::GlassSlot.ToString(), bIsNew));
		if (Glass == nullptr)
		{
			return false;
		}
		if (bIsNew)
		{
			FillGlass(*Glass, *Emissive);
		}
		OutMaterials.Add(FSLMeshShape::GlassSlot, Glass);
		return true;
	}

	/** Vorgabe für Teile, die es nur einmal gibt. ASLPartActor setzt später das Material des Gebäudes ein. */
	ESLBuildingStyle FindStyle(FName Part)
	{
		for (const ESLBuildingStyle Style : FSLPartCatalog::GetStyles())
		{
			if (Part.ToString().Contains(FSLPartCatalog::GetStyleName(Style)))
			{
				return Style;
			}
		}
		return ESLBuildingStyle::Brick;
	}

	bool BuildMeshes(FSLBuildingAssets::FObjectSource Source, const USLPartShapeTable& Table, const FMaterialMap& Materials, TMap<FName, TObjectPtr<UStaticMesh>>& OutMeshes)
	{
		UPhysicalMaterial* const Asphalt = LoadSurface(TEXT("Asphalt"));
		UPhysicalMaterial* const Concrete = LoadSurface(TEXT("Concrete"));
		UPhysicalMaterial* const Cobble = LoadSurface(TEXT("Cobble"));
		if (Asphalt == nullptr || Concrete == nullptr || Cobble == nullptr)
		{
			return false;
		}

		for (const FSLPartInfo& Part : FSLPartCatalog::GetAll())
		{
			const FString Name = Part.Name.ToString();
			bool bIsNew = false;
			UStaticMesh* const Mesh = Cast<UStaticMesh>(Source(UStaticMesh::StaticClass(), TEXT("SM_") + Name, bIsNew));
			if (Mesh == nullptr)
			{
				return false;
			}
			if (bIsNew)
			{
				const ESLBuildingStyle Style = FindStyle(Part.Name);
				const auto FindMaterial = [&Materials, Style](FName Slot) -> UMaterialInterface*
				{
					const TObjectPtr<UMaterialInterface>* const Found = Materials.Find(FSLPartCatalog::GetMaterialName(Slot, Style));
					return Found != nullptr ? Found->Get() : nullptr;
				};
				UPhysicalMaterial* const Surface = Name.StartsWith(TEXT("Road_")) ? Asphalt : Name == TEXT("Yard") ? Cobble : Concrete;
				if (!FSLStaticMeshWriter::Write(*Mesh, FSLPartShapes::Make(Part.Name, Table), FindMaterial, Surface))
				{
					return false;
				}
			}
			OutMeshes.Add(Part.Name, Mesh);
		}
		return true;
	}
}

bool FSLBuildingAssets::Build(FObjectSource Source)
{
	const USLPartShapeTable* const Table = USLPartShapeTable::Load();
	FMaterialMap Materials;
	TMap<FName, TObjectPtr<UStaticMesh>> Meshes;
	if (Table == nullptr || !BuildMaterials(Source, *Table, Materials) || !BuildMeshes(Source, *Table, Materials, Meshes))
	{
		return false;
	}

	bool bIsNew = false;
	USLBuildingKit* const Kit = Cast<USLBuildingKit>(Source(USLBuildingKit::StaticClass(), TEXT("DA_BuildingKit"), bIsNew));
	if (Kit == nullptr)
	{
		return false;
	}
	if (bIsNew)
	{
		Kit->Materials = MoveTemp(Materials);
		Kit->Meshes = MoveTemp(Meshes);
		Kit->WallSurface = LoadSurface(TEXT("Concrete"));
	}
	return true;
}

bool FSLBuildingAssets::RefillMaterials(TArray<UMaterialInstanceConstant*>& OutChanged)
{
	const USLPartShapeTable* const Table = USLPartShapeTable::Load();
	UMaterialInterface* const Opaque = FSLMaterialAssets::LoadMaterial(TEXT("M_Opaque"));
	UMaterialInterface* const Emissive = FSLMaterialAssets::LoadMaterial(TEXT("M_Emissive"));
	if (Table == nullptr || Opaque == nullptr || Emissive == nullptr)
	{
		return false;
	}
	const auto LoadOld = [](FName Name, const UMaterialInterface& Master) -> UMaterialInstanceConstant*
	{
		auto* const Instance = Cast<UMaterialInstanceConstant>(FSLAssetWriter::Load(GetFolder() / (TEXT("MI_") + Name.ToString()), UMaterialInstanceConstant::StaticClass()));
		return Instance != nullptr && Instance->Parent != &Master ? Instance : nullptr;
	};
	bool bOk = true;
	for (const FSLFacadeMaterialRow& Row : Table->Materials)
	{
		if (UMaterialInstanceConstant* const Instance = LoadOld(Row.Name, *Opaque))
		{
			bOk &= FillInstance(*Instance, *Opaque, Row);
			OutChanged.Add(Instance);
		}
	}
	if (UMaterialInstanceConstant* const Glass = LoadOld(FSLMeshShape::GlassSlot, *Emissive))
	{
		FillGlass(*Glass, *Emissive);
		OutChanged.Add(Glass);
	}
	return bOk;
}
