#include "SLVegetationAssets.h"

#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialParameterCollection.h"
#include "PCGGraph.h"
#include "SLAssetWriter.h"
#include "SLLog.h"
#include "SLMaterialAssets.h"
#include "SLMaterialParams.h"
#include "SLMeshShape.h"
#include "SLPlantMesh.h"
#include "SLPlantGraphs.h"
#include "SLPlantShapes.h"
#include "SLPlantShapeTable.h"
#include "SLStaticMeshWriter.h"
#include "SLVegetationDef.h"
#include "SLVegetationSettings.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	using FObjectSource = FSLVegetationAssets::FObjectSource;

	const TCHAR* const MeshPrefix = TEXT("SM_Veg_");
	const TCHAR* const LookPrefix = TEXT("MI_Veg_");
	const TCHAR* const SpeciesPrefix = TEXT("DA_Veg_");
	const TCHAR* const PitMeshName = TEXT("SM_TreePit");
	const TCHAR* const SettingsName = TEXT("DA_VegetationSettings");

	/** Rauheit von Blättern und Rinde. Beide glänzen kaum. */
	constexpr float PlantRoughness = 0.7f;

	/** nullptr, wenn das Asset nicht anlegbar ist. */
	template <typename AssetType>
	AssetType* FindOrCreateAsset(FObjectSource Source, const FString& Name, bool& bOutIsNew)
	{
		bOutIsNew = false;
		return Cast<AssetType>(Source(AssetType::StaticClass(), Name, bOutIsNew));
	}

	template <typename AssetType>
	AssetType* LoadAsset(const FString& Name)
	{
		return Cast<AssetType>(FSLAssetWriter::Load(FSLVegetationAssets::GetFolder() / Name, AssetType::StaticClass()));
	}

	UMaterialInstanceConstant* BuildLook(FObjectSource Source, UMaterialInterface& Master, const FSLPlantLookRow& Row)
	{
		bool bIsNew = false;
		auto* const Instance = FindOrCreateAsset<UMaterialInstanceConstant>(Source, LookPrefix + Row.Name.ToString(), bIsNew);
		if (Instance == nullptr || !bIsNew)
		{
			return Instance;
		}
		Instance->SetParentEditorOnly(&Master);
		Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::Color), Row.Color);
		Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::SecondColor), Row.SecondColor);
		Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::DryColor), Row.DryColor);
		Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::DryShare01), Row.DryShare01);
		Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::LeafLight), Row.LeafLight);
		Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::TextureSizeM), Row.TextureSizeM);
		Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::RoughnessFactor), PlantRoughness);
		Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::SwayShare01), Row.SwayShare01);
		Instance->SetStaticSwitchParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::UseTracks), Row.bBendsUnderFeet);
		if (!FSLMaterialAssets::SetTextures(*Instance, Row.TextureSet.ToString()))
		{
			return nullptr;
		}
		// Jedes Blatt ist eine echte Fläche, eine Maske bräuchte nur Rechenzeit. Fertige Pflanzen mit Blatt-Texturen nehmen M_Foliage unverändert.
		Instance->BasePropertyOverrides.bOverride_BlendMode = true;
		Instance->BasePropertyOverrides.BlendMode = BLEND_Opaque;
		Instance->PostEditChange();
		return Instance;
	}
}

bool FSLVegetationAssets::BuildMeshes(FObjectSource Source, FMeshStore Store)
{
	// Store räumt zwischendurch auf, die Tabelle muss das überleben.
	const TStrongObjectPtr<const USLPlantShapeTable> Table(USLPlantShapeTable::Load());
	UMaterialInterface* const Master = FSLMaterialAssets::LoadMaterial(TEXT("M_Foliage"));
	if (!Table.IsValid() || Master == nullptr)
	{
		return false;
	}
	TMap<FName, UMaterialInterface*> Looks;
	for (const FSLPlantLookRow& Row : Table->Looks)
	{
		UMaterialInstanceConstant* const Look = BuildLook(Source, *Master, Row);
		if (Look == nullptr)
		{
			return false;
		}
		Looks.Add(Row.Name, Look);
	}
	const auto FindLook = [&Looks](FName Slot) { return Looks.FindRef(Slot); };

	bool bOk = true;
	int32 DoneCount = 0;
	for (const FSLPlantShapeRow& Row : Table->Plants)
	{
		for (int32 Variant = 0; Variant < Row.GetVariantCount(); ++Variant)
		{
			bOk &= Store(MeshPrefix + Row.GetVariantName(Variant), [&Table, &Row, Variant, &FindLook](UStaticMesh& Mesh)
			{
				const FSLPlantMesh Plant = FSLPlantShapes::Build(*Table, Row, Variant);
				UE_LOG(LogSLEditor, Display, TEXT("Baue %s mit %d Dreiecken"), *Mesh.GetName(), Plant.Triangles.Num());
				return FSLStaticMeshWriter::Write(Mesh, Plant, FindLook);
			});
		}
		++DoneCount;
		UE_LOG(LogSLEditor, Display, TEXT("Pflanzen: Art %d von %d fertig (%s)"), DoneCount, Table->Plants.Num(), *Row.Name.ToString());
	}
	// Die Baumscheibe ist etwas schmaler als der Pflanzstreifen, damit sie nicht in den Bordstein ragt.
	const double PitSizeCm = GetDefault<USLVegetationSettings>()->PlantingStripCm * 0.9;
	return Store(PitMeshName, [PitSizeCm, &FindLook](UStaticMesh& Mesh)
	{
		return FSLStaticMeshWriter::Write(Mesh, FSLPlantShapes::BuildPit(PitSizeCm), FindLook, /*Surface*/ nullptr);
	}) && bOk;
}

bool FSLVegetationAssets::BuildSettings(FObjectSource Source)
{
	bool bIsNew = false;
	auto* const Settings = FindOrCreateAsset<USLVegetationSettings>(Source, SettingsName, bIsNew);
	if (Settings == nullptr)
	{
		return false;
	}
	if (bIsNew)
	{
		const USLPlantShapeTable* const Table = USLPlantShapeTable::Load();
		UStaticMesh* const Pit = LoadAsset<UStaticMesh>(PitMeshName);
		auto* const World = Cast<UMaterialParameterCollection>(FSLAssetWriter::Load(FSLMaterialAssets::GetFolder() / TEXT("MPC_World"), UMaterialParameterCollection::StaticClass()));
		auto* const Tracks = Cast<UTextureRenderTarget2D>(FSLAssetWriter::Load(FSLMaterialAssets::GetFolder() / FSLMaterialAssets::TrackTextureName, UTextureRenderTarget2D::StaticClass()));
		if (Table == nullptr || Pit == nullptr || World == nullptr || Tracks == nullptr)
		{
			return false;
		}
		for (const FSLPlantShapeRow& Row : Table->Plants)
		{
			USLVegetationDef* const Species = LoadSpecies(Row.Name.ToString());
			if (Species == nullptr)
			{
				return false;
			}
			Settings->Species.Add(Species);
		}
		Settings->PitMesh = Pit;
		Settings->WorldParams = World;
		Settings->TrackTexture = Tracks;
		Settings->TrackParameter = SLWorldParams::GrassTracks;
	}
	for (const ESLPlantSet Set : { ESLPlantSet::Woody, ESLPlantSet::Ground, ESLPlantSet::Street })
	{
		auto* const Graph = FindOrCreateAsset<UPCGGraph>(Source, GetGraphName(Set), bIsNew);
		if (Graph == nullptr || (bIsNew && !FSLPlantGraphs::Fill(*Graph, Set, *Settings)))
		{
			return false;
		}
	}
	return true;
}

USLVegetationDef* FSLVegetationAssets::LoadSpecies(const FString& Name)
{
	return LoadAsset<USLVegetationDef>(SpeciesPrefix + Name);
}

USLVegetationSettings* FSLVegetationAssets::LoadSettings()
{
	return LoadAsset<USLVegetationSettings>(SettingsName);
}

UPCGGraph* FSLVegetationAssets::LoadGraph(ESLPlantSet Set)
{
	return LoadAsset<UPCGGraph>(GetGraphName(Set));
}

const TCHAR* FSLVegetationAssets::GetGraphName(ESLPlantSet Set)
{
	switch (Set)
	{
	case ESLPlantSet::Ground:
		return TEXT("PCG_Meadow");
	case ESLPlantSet::Street:
		return TEXT("PCG_StreetTrees");
	default:
		return TEXT("PCG_Forest");
	}
}
