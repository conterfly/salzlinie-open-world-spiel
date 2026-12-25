#include "SLTestContent.h"

#if WITH_EDITOR

#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Object.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"

namespace
{
	const TCHAR* const MountPoint = TEXT("/SLTestContent/");

	TArray<UPackage*> FindTestPackages()
	{
		TArray<UPackage*> Packages;
		for (TObjectIterator<UPackage> It; It; ++It)
		{
			if (It->GetName().StartsWith(MountPoint))
			{
				Packages.Add(*It);
			}
		}
		return Packages;
	}
}

FSLTestContent::FSLTestContent()
	: Directory(FPaths::ProjectSavedDir() / TEXT("SLTestContent/"))
{
	// Reste eines abgebrochenen Laufs entfernen. Der Ordner gehört nur diesem Test.
	IFileManager::Get().DeleteDirectory(*Directory, /*RequireExists*/ false, /*Tree*/ true);
	IFileManager::Get().MakeDirectory(*Directory, /*Tree*/ true);
	FPackageName::RegisterMountPoint(MountPoint, Directory);
}

FSLTestContent::~FSLTestContent()
{
	Unload();
	FPackageName::UnRegisterMountPoint(MountPoint, Directory);
	IFileManager::Get().DeleteDirectory(*Directory, /*RequireExists*/ false, /*Tree*/ true);
}

void FSLTestContent::Unload()
{
	for (UPackage* const Package : FindTestPackages())
	{
		// Gibt die Dateien frei, sonst lassen sie sich unter Windows nicht löschen.
		ResetLoaders(Package);
		ForEachObjectWithPackage(Package, [](UObject* Object)
		{
			Object->ClearFlags(RF_Public | RF_Standalone);
			return true;
		});
		Package->ClearFlags(RF_Public | RF_Standalone);
		Package->SetDirtyFlag(false);
	}
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
}

int32 FSLTestContent::CountLoaded() const
{
	int32 Count = 0;
	for (UPackage* const Package : FindTestPackages())
	{
		ForEachObjectWithPackage(Package, [&Count](UObject* Object)
		{
			Count += Object->IsAsset() ? 1 : 0;
			return true;
		});
	}
	return Count;
}

#endif
