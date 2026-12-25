#include "SLDefinitionIdMap.h"

#include "AssetRegistry/ARFilter.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "CoreGlobals.h"
#include "Data/SLDefinition.h"

FSLDefinitionIdMap FSLDefinitionIdMap::Build()
{
	IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	if (IsRunningCommandlet())
	{
		// Im Editor läuft die Suche von selbst, in Commandlets nicht.
		AssetRegistry.ScanPathsSynchronous({ TEXT("/Game/SL") });
	}

	FARFilter Filter;
	Filter.ClassPaths.Add(USLDefinition::StaticClass()->GetClassPathName());
	Filter.bRecursiveClasses = true;
	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	FSLDefinitionIdMap Map;
	for (const FAssetData& Asset : Assets)
	{
		FName Id;
		if (Asset.GetTagValue(GET_MEMBER_NAME_CHECKED(USLDefinition, Id), Id) && !Id.IsNone())
		{
			Map.PathsById.FindOrAdd(Id).Add(Asset.GetObjectPathString());
		}
	}
	return Map;
}

TArray<FString> FSLDefinitionIdMap::FindPaths(FName Id) const
{
	return PathsById.FindRef(Id);
}
