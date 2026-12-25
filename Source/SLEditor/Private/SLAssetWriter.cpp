#include "SLAssetWriter.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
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

UObject* FSLAssetWriter::CreateBlueprint(const FString& PackageName, UClass* ParentClass)
{
	UPackage* const Package = CreatePackage(*PackageName);
	UBlueprint* const Blueprint = FKismetEditorUtilities::CreateBlueprint(ParentClass, Package, FName(*GetAssetName(PackageName)), BPTYPE_Normal,
		UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass());
	if (Blueprint == nullptr)
	{
		UE_LOG(LogSLEditor, Error, TEXT("Blueprint nicht angelegt: %s"), *PackageName);
		return nullptr;
	}
	Blueprint->SetFlags(RF_Public | RF_Standalone);
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	FAssetRegistryModule::AssetCreated(Blueprint);
	return Blueprint;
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
