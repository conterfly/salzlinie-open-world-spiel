#include "SLDefinitionValidator.h"

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "CoreGlobals.h"
#include "Data/SLAssetManager.h"
#include "Data/SLDataRules.h"
#include "Data/SLDefinition.h"
#include "Data/SLIdRedirects.h"
#include "Data/SLIdRules.h"
#include "Engine/DataAsset.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

bool USLDefinitionValidator::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const
{
	return InObject != nullptr && InObject->IsA<UDataAsset>() && FSLDataRules::IsProjectType(InObject->GetClass());
}

EDataValidationResult USLDefinitionValidator::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	const TArray<FString> Problems = FindProblems(*InAsset);
	for (const FString& Problem : Problems)
	{
		AssetFails(InAsset, FText::FromString(Problem));
	}
	if (Problems.IsEmpty())
	{
		AssetPasses(InAsset);
	}
	return Problems.IsEmpty() ? EDataValidationResult::Valid : EDataValidationResult::Invalid;
}

TArray<FString> USLDefinitionValidator::FindProblems(const UObject& Asset)
{
	TArray<FString> Problems;
	if (const USLDefinition* const Definition = Cast<USLDefinition>(&Asset))
	{
		// Felder und Grenzen prüft USLDefinition::IsDataValid, das der Editor vorher selbst aufruft.
		CheckDefinition(*Definition, Problems);
	}
	else
	{
		Problems = FSLDataRules::FindProblems(Asset);
	}
	if (const USLIdRedirects* const Redirects = Cast<USLIdRedirects>(&Asset))
	{
		CheckRedirects(*Redirects, Problems);
	}
	CheckReferences(Asset, Problems);
	CheckHardReferences(Asset, Problems);
	return Problems;
}

void USLDefinitionValidator::CheckDefinition(const USLDefinition& Definition, TArray<FString>& OutProblems)
{
	const TArray<FString> Paths = GetIdMap().FindPaths(Definition.Id);
	if (Paths.Num() > 1)
	{
		OutProblems.Add(FString::Printf(TEXT("ID %s ist mehrfach vergeben: %s"), *Definition.Id.ToString(), *FString::Join(Paths, TEXT(", "))));
	}

	const USLAssetManager* const Manager = USLAssetManager::GetActive();
	if (Manager == nullptr || !Manager->ScansClass(*Definition.GetClass()))
	{
		OutProblems.Add(FString::Printf(TEXT("Klasse %s fehlt unter PrimaryAssetTypesToScan in Config/DefaultGame.ini"), *Definition.GetClass()->GetName()));
	}
}

void USLDefinitionValidator::CheckRedirects(const USLIdRedirects& Redirects, TArray<FString>& OutProblems)
{
	const FSLDefinitionIdMap& Ids = GetIdMap();
	for (const TPair<FName, FName>& Redirect : Redirects.Redirects)
	{
		if (Ids.Contains(Redirect.Key))
		{
			OutProblems.Add(FString::Printf(TEXT("%s wird weitergeleitet, ist aber noch die ID von %s"), *Redirect.Key.ToString(), *Ids.FindPaths(Redirect.Key)[0]));
		}
		if (!Ids.Contains(Redirect.Value) && !Redirects.Redirects.Contains(Redirect.Value))
		{
			OutProblems.Add(FString::Printf(TEXT("Ziel %s von %s gibt es nicht"), *Redirect.Value.ToString(), *Redirect.Key.ToString()));
		}
	}
}

void USLDefinitionValidator::CheckReferences(const UObject& Asset, TArray<FString>& OutProblems)
{
	FSLDataRules::VisitFields(Asset, [this, &OutProblems](const FSLFieldView& Field)
	{
		const FNameProperty* const Name = CastField<FNameProperty>(&Field.Property);
		if (Name == nullptr || !Field.Declaration.HasMetaData(TEXT("SLDefinitionId")))
		{
			return;
		}
		const FName Id = Name->GetPropertyValue(Field.Value);
		if (Id.IsNone())
		{
			// Ob das Feld leer sein darf, sagt SLRequired.
			return;
		}

		const FString& Domain = Field.Declaration.GetMetaData(TEXT("SLDefinitionId"));
		if (!Domain.IsEmpty() && !FSLIdRules::HasDomain(Id, Domain))
		{
			OutProblems.Add(FString::Printf(TEXT("%s: %s ist keine ID aus dem Bereich %s"), *Field.Path, *Id.ToString(), *Domain));
		}
		else if (!GetIdMap().Contains(Id))
		{
			OutProblems.Add(FString::Printf(TEXT("%s: Die ID %s gibt es nicht. Nach einer Umbenennung hier die neue ID eintragen"), *Field.Path, *Id.ToString()));
		}
	});
}

void USLDefinitionValidator::CheckHardReferences(const UObject& Asset, TArray<FString>& OutProblems)
{
	const IAssetRegistry& AssetRegistry = IAssetRegistry::GetChecked();
	const FName OwnPackage = Asset.GetOutermost()->GetFName();

	TSet<FName> Visited = { OwnPackage };
	TArray<FName> Pending = { OwnPackage };
	int64 TotalBytes = 0;
	int64 LargestBytes = 0;
	FName LargestPackage;
	while (!Pending.IsEmpty())
	{
		TArray<FName> Dependencies;
		AssetRegistry.GetDependencies(Pending.Pop(), Dependencies, UE::AssetRegistry::EDependencyCategory::Package, UE::AssetRegistry::EDependencyQuery::Hard);
		for (const FName Package : Dependencies)
		{
			const FString PackageName = Package.ToString();
			bool bAlreadyVisited = false;
			Visited.Add(Package, &bAlreadyVisited);
			// Klassen und Engine-Inhalte sind ohnehin geladen.
			if (bAlreadyVisited || PackageName.StartsWith(TEXT("/Script/")) || PackageName.StartsWith(TEXT("/Engine/")))
			{
				continue;
			}
			Pending.Add(Package);

			const TOptional<FAssetPackageData> PackageData = AssetRegistry.GetAssetPackageDataCopy(Package);
			const int64 Bytes = PackageData.IsSet() ? FMath::Max<int64>(PackageData->DiskSize, 0) : 0;
			TotalBytes += Bytes;
			if (Bytes > LargestBytes)
			{
				LargestBytes = Bytes;
				LargestPackage = Package;
			}
		}
	}

	if (TotalBytes > MaxHardReferenceBytes)
	{
		constexpr double BytesPerMb = 1024.0 * 1024.0;
		OutProblems.Add(FString::Printf(TEXT("Harte Referenzen laden %.1f MB mit, erlaubt sind %.0f MB. Groesstes Paket: %s. TSoftObjectPtr benutzen"),
			static_cast<double>(TotalBytes) / BytesPerMb, static_cast<double>(MaxHardReferenceBytes) / BytesPerMb, *LargestPackage.ToString()));
	}
}

const FSLDefinitionIdMap& USLDefinitionValidator::GetIdMap()
{
	if (IdMapFrame != GFrameCounter)
	{
		IdMap = FSLDefinitionIdMap::Build();
		IdMapFrame = GFrameCounter;
	}
	return IdMap;
}
