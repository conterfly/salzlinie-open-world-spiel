#include "SLAssetWriter.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "SLLog.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace
{
	FString GetAssetName(const FString& PackageName)
	{
		return FPackageName::GetShortName(PackageName);
	}
}

bool FSLAssetWriter::Exists(const FString& PackageName)
{
	return FindObject<UObject>(nullptr, *(PackageName + TEXT(".") + GetAssetName(PackageName))) != nullptr
		|| FPackageName::DoesPackageExist(PackageName);
}

UObject* FSLAssetWriter::Load(const FString& PackageName, UClass* Class)
{
	UObject* const Asset = StaticLoadObject(Class, nullptr, *(PackageName + TEXT(".") + GetAssetName(PackageName)));
	if (Asset == nullptr)
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s ist nicht als %s ladbar"), *PackageName, *GetNameSafe(Class));
	}
	return Asset;
}

UObject* FSLAssetWriter::Create(const FString& PackageName, UClass* Class)
{
	UPackage* const Package = CreatePackage(*PackageName);
	UObject* const Asset = NewObject<UObject>(Package, Class, FName(*GetAssetName(PackageName)), RF_Public | RF_Standalone);
	FAssetRegistryModule::AssetCreated(Asset);
	return Asset;
}

bool FSLAssetWriter::Save(UObject& Asset)
{
	UPackage* const Package = Asset.GetOutermost();
	const FString FileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	Package->MarkPackageDirty();
	if (!UPackage::SavePackage(Package, &Asset, *FileName, Args))
	{
		UE_LOG(LogSLEditor, Error, TEXT("Nicht speicherbar: %s. Schreibgeschuetzt? Dann zuerst git lfs lock"), *FileName);
		return false;
	}
	return true;
}
