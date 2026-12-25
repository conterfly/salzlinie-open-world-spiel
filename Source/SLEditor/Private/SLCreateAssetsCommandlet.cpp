#include "SLCreateAssetsCommandlet.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Input/SLInputConfig.h"
#include "Input/SLInputDefaults.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "SLClockSettings.h"
#include "SLLog.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

USLCreateAssetsCommandlet::USLCreateAssetsCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 USLCreateAssetsCommandlet::Main(const FString& Params)
{
	Created.Reset();
	ExistingCount = 0;

	const bool bBuilt = CreateClockSettings() && CreateInput();
	if (!bBuilt || !SaveCreated())
	{
		UE_LOG(LogSLEditor, Error, TEXT("Assets nicht vollstaendig angelegt"));
		return 1;
	}
	UE_LOG(LogSLEditor, Display, TEXT("Assets neu: %d, schon vorhanden: %d"), Created.Num(), ExistingCount);
	return 0;
}

bool USLCreateAssetsCommandlet::CreateClockSettings()
{
	// Die Standardwerte der Klasse sind bereits die richtigen.
	bool bIsNew = false;
	return FindOrCreate(TEXT("/Game/SL/Core/002_Architektur"), USLClockSettings::StaticClass(), TEXT("DA_ClockSettings"), bIsNew) != nullptr;
}

bool USLCreateAssetsCommandlet::CreateInput()
{
	const FString Folder = TEXT("/Game/SL/Core/003_Eingabe");
	USLInputConfig* const Config = FSLInputDefaults::Build([this, &Folder](UClass* Class, const FString& Name, bool& bOutFill)
	{
		return FindOrCreate(Folder, Class, Name, bOutFill);
	});
	if (Config == nullptr)
	{
		return false;
	}
	// Eine vorhandene Konfiguration gehört dem Nutzer und bleibt, wie sie ist.
	return !Created.Contains(Config) || CreateKeyIcons(*Config, Folder);
}

bool USLCreateAssetsCommandlet::CreateKeyIcons(USLInputConfig& Config, const FString& Folder)
{
	Config.KeyCapIcon = FindOrCreateIcon(Folder, TEXT("T_Key_Cap"));
	bool bOk = !Config.KeyCapIcon.IsNull();
	for (const FSLDefaultKey& Default : FSLInputDefaults::GetKeys())
	{
		const FKey& Key = Default.Key;
		const bool bHasOwnIcon = Key.IsGamepadKey() || Key.IsMouseButton() || Key == EKeys::Mouse2D;
		if (!bHasOwnIcon || Config.KeyIcons.Contains(Key))
		{
			continue;
		}
		UTexture2D* const Icon = FindOrCreateIcon(Folder, TEXT("T_Key_") + Key.ToString());
		if (Icon != nullptr)
		{
			Config.KeyIcons.Add(Key, Icon);
		}
		bOk &= Icon != nullptr;
	}
	return bOk;
}

UTexture2D* USLCreateAssetsCommandlet::FindOrCreateIcon(const FString& Folder, const FString& Name)
{
	const FString FileName = FPaths::ProjectDir() / TEXT("SourceArt/003_Eingabe") / Name + TEXT(".png");
	FImage Image;
	// [PRÜFEN] FImageUtils::LoadImage und FTextureSource::Init(FImageView) in 5.9
	if (!FImageUtils::LoadImage(*FileName, Image))
	{
		UE_LOG(LogSLEditor, Error, TEXT("Symbol nicht lesbar: %s. Mit Git LFS geladen?"), *FileName);
		return nullptr;
	}

	bool bIsNew = false;
	UTexture2D* const Texture = Cast<UTexture2D>(FindOrCreate(Folder, UTexture2D::StaticClass(), Name, bIsNew));
	if (Texture != nullptr && bIsNew)
	{
		Image.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB);
		Texture->Source.Init(Image);
		Texture->SRGB = true;
		Texture->LODGroup = TEXTUREGROUP_UI;
		Texture->CompressionSettings = TC_EditorIcon;
		Texture->MipGenSettings = TMGS_NoMipmaps;
		Texture->NeverStream = true;
		Texture->PostEditChange();
	}
	return Texture;
}

UObject* USLCreateAssetsCommandlet::FindOrCreate(const FString& Folder, UClass* Class, const FString& Name, bool& bOutIsNew)
{
	bOutIsNew = false;
	const FString PackageName = Folder / Name;
	if (FPackageName::DoesPackageExist(PackageName))
	{
		UObject* const Existing = StaticLoadObject(Class, nullptr, *(PackageName + TEXT(".") + Name));
		if (Existing == nullptr)
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s ist vorhanden, aber nicht als %s ladbar"), *PackageName, *GetNameSafe(Class));
			return nullptr;
		}
		++ExistingCount;
		return Existing;
	}

	UPackage* const Package = CreatePackage(*PackageName);
	UObject* const Asset = NewObject<UObject>(Package, Class, FName(*Name), RF_Public | RF_Standalone);
	FAssetRegistryModule::AssetCreated(Asset);
	Created.Add(Asset);
	bOutIsNew = true;
	return Asset;
}

bool USLCreateAssetsCommandlet::SaveCreated()
{
	bool bOk = true;
	for (UObject* const Asset : Created)
	{
		UPackage* const Package = Asset->GetOutermost();
		const FString FileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		Package->MarkPackageDirty();
		if (UPackage::SavePackage(Package, Asset, *FileName, Args))
		{
			UE_LOG(LogSLEditor, Display, TEXT("Angelegt: %s"), *Package->GetName());
		}
		else
		{
			UE_LOG(LogSLEditor, Error, TEXT("Nicht speicherbar: %s"), *FileName);
			bOk = false;
		}
	}
	return bOk;
}
