#include "SLBuildingAssets.h"

#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLAssetWriter.h"
#include "SLBuildingKit.h"
#include "SLBuildingMaterials.h"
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

	bool BuildMaterials(FSLBuildingAssets::FObjectSource Source, const USLPartShapeTable& Table, FMaterialMap& OutMaterials)
	{
		bool bIsNew = false;
		UMaterial* const Facade = Cast<UMaterial>(Source(UMaterial::StaticClass(), TEXT("M_Facade"), bIsNew));
		if (Facade == nullptr || (bIsNew && !FSLBuildingMaterials::BuildFacade(*Facade)))
		{
			return false;
		}
		UMaterial* const Window = Cast<UMaterial>(Source(UMaterial::StaticClass(), TEXT("M_WindowInterior"), bIsNew));
		if (Window == nullptr || (bIsNew && !FSLBuildingMaterials::BuildWindow(*Window)))
		{
			return false;
		}

		for (const FSLFacadeMaterialRow& Row : Table.Materials)
		{
			auto* const Instance = Cast<UMaterialInstanceConstant>(Source(UMaterialInstanceConstant::StaticClass(), TEXT("MI_") + Row.Name.ToString(), bIsNew));
			if (Instance == nullptr)
			{
				return false;
			}
			if (bIsNew)
			{
				FSLBuildingMaterials::FillInstance(*Instance, *Facade, Row);
			}
			OutMaterials.Add(Row.Name, Instance);
		}

		auto* const Glass = Cast<UMaterialInstanceConstant>(Source(UMaterialInstanceConstant::StaticClass(), TEXT("MI_") + FSLMeshShape::GlassSlot.ToString(), bIsNew));
		if (Glass == nullptr)
		{
			return false;
		}
		if (bIsNew)
		{
			Glass->SetParentEditorOnly(Window);
			Glass->PostEditChange();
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
