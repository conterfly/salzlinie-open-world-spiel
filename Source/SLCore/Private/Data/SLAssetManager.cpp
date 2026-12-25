#include "Data/SLAssetManager.h"

#include "Data/SLDefinition.h"

USLAssetManager* USLAssetManager::GetActive()
{
	return Cast<USLAssetManager>(UAssetManager::GetIfInitialized());
}

void USLAssetManager::VisitDefinitions(TFunctionRef<void(const FPrimaryAssetId&, const FSoftObjectPath&)> Visitor) const
{
	TArray<FPrimaryAssetTypeInfo> Types;
	GetPrimaryAssetTypeInfoList(Types);
	for (const FPrimaryAssetTypeInfo& Type : Types)
	{
		// [PRÜFEN] Feldname AssetBaseClassLoaded in 5.9
		const UClass* const BaseClass = Type.AssetBaseClassLoaded;
		if (BaseClass == nullptr || !BaseClass->IsChildOf(USLDefinition::StaticClass()))
		{
			continue;
		}

		TArray<FPrimaryAssetId> AssetIds;
		GetPrimaryAssetIdList(FPrimaryAssetType(Type.PrimaryAssetType), AssetIds);
		for (const FPrimaryAssetId& AssetId : AssetIds)
		{
			Visitor(AssetId, GetPrimaryAssetPath(AssetId));
		}
	}
}

bool USLAssetManager::ScansClass(const UClass& DefinitionClass) const
{
	FPrimaryAssetTypeInfo Info;
	return GetPrimaryAssetTypeInfo(FPrimaryAssetType(DefinitionClass.GetFName()), Info);
}
