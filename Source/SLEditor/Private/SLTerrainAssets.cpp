#include "SLTerrainAssets.h"

#include "Data/SLSurfaceTable.h"
#include "LandscapeEditTypes.h"
#include "LandscapeLayerInfoObject.h"
#include "Materials/Material.h"
#include "Misc/Paths.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLAssetWriter.h"
#include "SLCsvStructList.h"
#include "SLLandscapeMaterial.h"
#include "SLSurfaceTypes.h"

bool FSLTerrainAssets::Build(FObjectSource Source)
{
	bool bIsNew = false;
	for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
	{
		UPhysicalMaterial* const Physical = Cast<UPhysicalMaterial>(Source(UPhysicalMaterial::StaticClass(), FString(TEXT("PM_")) + Type.Name, bIsNew));
		if (Physical == nullptr)
		{
			return false;
		}
		if (bIsNew)
		{
			// Der Reibwert steht nur in DA_SurfaceTable. Zwei Stellen würden auseinanderlaufen.
			Physical->SurfaceType = Type.Surface;
			Physical->PostEditChange();
		}

		ULandscapeLayerInfoObject* const Layer = Cast<ULandscapeLayerInfoObject>(Source(ULandscapeLayerInfoObject::StaticClass(), FString(TEXT("LI_")) + Type.Name, bIsNew));
		if (Layer == nullptr)
		{
			return false;
		}
		if (bIsNew)
		{
			// [PRÜFEN] Diese drei Funktionen gibt es seit 5.7. Entspricht im Editor „Weight-Blended Layer (normal)“.
			Layer->SetLayerName(FName(Type.Name), /*bInModify*/ false);
			Layer->SetPhysicalMaterial(Physical, /*bInModify*/ false);
			Layer->SetBlendMethod(ELandscapeTargetLayerBlendMethod::FinalWeightBlending, /*bInModify*/ false);
		}
	}

	USLSurfaceTable* const Table = Cast<USLSurfaceTable>(Source(USLSurfaceTable::StaticClass(), TEXT("DA_SurfaceTable"), bIsNew));
	if (Table == nullptr)
	{
		return false;
	}
	const FString TableFile = FPaths::ProjectDir() / TEXT("SourceData/009_Terrain/SLSurfaceTable.csv");
	if (bIsNew && !FSLCsvStructList::ReadFile(TableFile, *Table, GET_MEMBER_NAME_CHECKED(USLSurfaceTable, Rows)))
	{
		return false;
	}

	UMaterial* const Material = Cast<UMaterial>(Source(UMaterial::StaticClass(), TEXT("M_Landscape"), bIsNew));
	if (Material == nullptr)
	{
		return false;
	}
	return !bIsNew || FSLLandscapeMaterial::Build(*Material, *Table);
}

TArray<ULandscapeLayerInfoObject*> FSLTerrainAssets::LoadLayerInfos()
{
	TArray<ULandscapeLayerInfoObject*> Layers;
	for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
	{
		UObject* const Layer = FSLAssetWriter::Load(GetFolder() / (FString(TEXT("LI_")) + Type.Name), ULandscapeLayerInfoObject::StaticClass());
		if (Layer == nullptr)
		{
			return {};
		}
		Layers.Add(CastChecked<ULandscapeLayerInfoObject>(Layer));
	}
	return Layers;
}

UMaterial* FSLTerrainAssets::LoadMaterial()
{
	return Cast<UMaterial>(FSLAssetWriter::Load(GetFolder() / TEXT("M_Landscape"), UMaterial::StaticClass()));
}
