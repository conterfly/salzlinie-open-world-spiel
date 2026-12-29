#include "SLCreateAssetsCommandlet.h"

#include "Data/SLCharacterDef.h"
#include "Data/SLIdRedirects.h"
#include "Data/SLItemDef.h"
#include "Data/SLMissionDef.h"
#include "Data/SLRegionDef.h"
#include "Data/SLShopDef.h"
#include "Data/SLVehicleDef.h"
#include "Debug/SLDebugTeleports.h"
#include "Engine/Blueprint.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Events/SLEventPolicy.h"
#include "Graphics/SLQualityPresets.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Input/SLInputConfig.h"
#include "Input/SLInputDefaults.h"
#include "Misc/Paths.h"
#include "Perf/SLPerfBudgets.h"
#include "Perf/SLPerfRoute.h"
#include "Save/SLSaveSettings.h"
#include "SLAssetWriter.h"
#include "SLBuildingAssets.h"
#include "SLBuildingDef.h"
#include "SLCameraAssets.h"
#include "SLCarAssets.h"
#include "SLCharacterAssets.h"
#include "SLClockSettings.h"
#include "SLCsvImporter.h"
#include "SLFxAssets.h"
#include "SLFxDef.h"
#include "SLGraphicsAssets.h"
#include "SLLightAssets.h"
#include "SLLightDef.h"
#include "SLLocomotionStyleDef.h"
#include "SLLog.h"
#include "SLMaterialAssets.h"
#include "SLMotionAssets.h"
#include "SLNightLightAssets.h"
#include "SLPartitionAssets.h"
#include "SLPerfRouteTable.h"
#include "SLRoadAssets.h"
#include "SLRoadType.h"
#include "SLSeatAssets.h"
#include "SLSkyAssets.h"
#include "SLSkyDef.h"
#include "SLTeleportTable.h"
#include "SLTerrainAssets.h"
#include "SLVegetationAssets.h"
#include "SLVegetationDef.h"
#include "SLVehicleAssets.h"
#include "SLWeatherAssets.h"
#include "SLWetnessAssets.h"
#include "SLWeatherDef.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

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
	StoredCount = 0;
	ExistingCount = 0;

	const bool bBuilt = CreateClockSettings() && CreateSaveSettings() && CreateEventPolicy() && CreateTeleports() && CreatePerfAssets() && CreateInput() && CreateDefinitions()
		&& CreateTerrain() && CreateMaterials() && CreateBuildings() && CreateRoads() && CreateVegetation() && CreateSky() && CreateWeather() && CreateLight() && CreateWetness()
		&& CreateNightLight() && CreateFx() && CreateGraphics()
		&& CreateCamera() && CreateCharacter() && CreateMotion() && CreateVehicle() && CreateSeats() && CreateCars() && CreatePartition();
	if (!bBuilt || !SaveCreated())
	{
		UE_LOG(LogSLEditor, Error, TEXT("Assets nicht vollstaendig angelegt"));
		return 1;
	}
	UE_LOG(LogSLEditor, Display, TEXT("Assets neu: %d, schon vorhanden: %d"), Created.Num() + StoredCount, ExistingCount);
	return 0;
}

bool USLCreateAssetsCommandlet::CreateClockSettings()
{
	// Die Standardwerte der Klasse sind bereits die richtigen.
	bool bIsNew = false;
	return FindOrCreate(TEXT("/Game/SL/Core/002_Architektur"), USLClockSettings::StaticClass(), TEXT("DA_ClockSettings"), bIsNew) != nullptr;
}

bool USLCreateAssetsCommandlet::CreateSaveSettings()
{
	// Die Standardwerte der Klasse sind bereits die richtigen.
	bool bIsNew = false;
	return FindOrCreate(TEXT("/Game/SL/Core/004_Speichern"), USLSaveSettings::StaticClass(), TEXT("DA_SaveSettings"), bIsNew) != nullptr;
}

bool USLCreateAssetsCommandlet::CreateEventPolicy()
{
	bool bIsNew = false;
	USLEventPolicy* const Policy = Cast<USLEventPolicy>(
		FindOrCreate(TEXT("/Game/SL/Core/005_Ereignisse"), USLEventPolicy::StaticClass(), TEXT("DA_EventPolicy"), bIsNew));
	if (bIsNew && Policy != nullptr)
	{
		Policy->Rules = USLEventPolicy::GetDefaultRules();
	}
	return Policy != nullptr;
}

bool USLCreateAssetsCommandlet::CreateTeleports()
{
	bool bIsNew = false;
	USLDebugTeleports* const Teleports = Cast<USLDebugTeleports>(
		FindOrCreate(FSLTeleportTable::GetFolder(), USLDebugTeleports::StaticClass(), TEXT("DA_DebugTeleports"), bIsNew));
	if (bIsNew && Teleports != nullptr)
	{
		Teleports->Places = FSLTeleportTable::GetPrototypePlaces();
	}
	return Teleports != nullptr;
}

bool USLCreateAssetsCommandlet::CreatePerfAssets()
{
	// Die Standardwerte der Budgets sind bereits die aus Master 5.
	const FString Folder = TEXT("/Game/SL/Core/008_Automatische-Tests");
	bool bIsNew = false;
	if (FindOrCreate(Folder, USLPerfBudgets::StaticClass(), TEXT("DA_PerfBudgets"), bIsNew) == nullptr)
	{
		return false;
	}
	USLPerfRoute* const Route = Cast<USLPerfRoute>(FindOrCreate(Folder, USLPerfRoute::StaticClass(), TEXT("DA_PerfRoute_M1"), bIsNew));
	if (bIsNew && Route != nullptr)
	{
		Route->Points = FSLPerfRouteTable::GetM1Points();
	}
	return Route != nullptr;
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

bool USLCreateAssetsCommandlet::CreateDefinitions()
{
	const FString Folder = TEXT("/Game/SL/Core/006_Datenmodell");
	bool bIsNew = false;
	bool bOk = FindOrCreate(Folder, USLIdRedirects::StaticClass(), TEXT("DA_IdRedirects"), bIsNew) != nullptr;

	// Alle Zahlen stehen in den CSV-Dateien, nicht im Code.
	UClass* const Classes[] =
	{
		USLRegionDef::StaticClass(), USLVehicleDef::StaticClass(), USLCharacterDef::StaticClass(),
		USLItemDef::StaticClass(), USLMissionDef::StaticClass(), USLShopDef::StaticClass()
	};
	for (UClass* const Class : Classes)
	{
		bOk &= ImportDefinitions(TEXT("SourceData/006_Datenmodell"), *Class, Folder);
	}
	return bOk;
}

bool USLCreateAssetsCommandlet::ImportDefinitions(const FString& SourceFolder, UClass& Class, const FString& Folder)
{
	const FString FileName = FPaths::ProjectDir() / SourceFolder / Class.GetName() + TEXT(".csv");
	const FSLCsvResult Result = NewObject<USLCsvImporter>()->ImportFile(FileName, Class, Folder, ESLCsvMode::OnlyNew);
	StoredCount += Result.CreatedCount;
	ExistingCount += Result.SkippedCount;
	return Result.Errors.IsEmpty();
}

bool USLCreateAssetsCommandlet::CreateTerrain()
{
	return FSLTerrainAssets::Build([this](UClass* Class, const FString& Name, bool& bOutFill)
	{
		return FindOrCreate(FSLTerrainAssets::GetFolder(), Class, Name, bOutFill);
	});
}

bool USLCreateAssetsCommandlet::CreateMaterials()
{
	UE_LOG(LogSLEditor, Display, TEXT("Zeichne Texturen und baue Materialien, das dauert einige Minuten"));
	return FSLMaterialAssets::Build([this](UClass* Class, const FString& Name, bool& bOutFill)
	{
		return FindOrCreate(FSLMaterialAssets::GetFolder(), Class, Name, bOutFill);
	});
}

bool USLCreateAssetsCommandlet::CreateBuildings()
{
	const FString Folder = FSLBuildingAssets::GetFolder();
	return ImportDefinitions(TEXT("SourceData/013_Gebaeude"), *USLBuildingDef::StaticClass(), Folder)
		&& FSLBuildingAssets::Build([this, &Folder](UClass* Class, const FString& Name, bool& bOutFill)
		{
			return FindOrCreate(Folder, Class, Name, bOutFill);
		});
}

bool USLCreateAssetsCommandlet::CreateRoads()
{
	const FString Folder = FSLRoadAssets::GetFolder();
	return ImportDefinitions(TEXT("SourceData/011_Strassennetz"), *USLRoadType::StaticClass(), Folder)
		&& FSLRoadAssets::Build(
			[this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); },
			[this, &Folder](UClass* ParentClass, const FString& Name) { return FindOrCreateBlueprint(Folder, ParentClass, Name); });
}

bool USLCreateAssetsCommandlet::CreateVegetation()
{
	// Erst die Meshes, dann die Arten aus der CSV-Datei, sie verweisen darauf. Die Graphen brauchen beides.
	const FString Folder = FSLVegetationAssets::GetFolder();
	const auto Source = [this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); };
	const auto Store = [this, &Folder](const FString& Name, TFunctionRef<bool(UStaticMesh& Mesh)> Fill) { return StoreMesh(Folder, Name, Fill); };
	UE_LOG(LogSLEditor, Display, TEXT("Lasse Pflanzen wachsen, das dauert beim ersten Mal 10 bis 30 Minuten"));
	return FSLVegetationAssets::BuildMeshes(Source, Store) && ImportDefinitions(TEXT("SourceData/015_Vegetation"), *USLVegetationDef::StaticClass(), Folder)
		&& FSLVegetationAssets::BuildSettings(Source);
}

bool USLCreateAssetsCommandlet::CreateSky()
{
	const FString Folder = FSLSkyAssets::GetFolder();
	return ImportDefinitions(TEXT("SourceData/022_Himmel-und-Wolken"), *USLSkyDef::StaticClass(), Folder)
		&& FSLSkyAssets::Build([this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); });
}

bool USLCreateAssetsCommandlet::CreateWeather()
{
	const FString Folder = FSLWeatherAssets::GetFolder();
	return ImportDefinitions(TEXT("SourceData/023_Wetter"), *USLWeatherDef::StaticClass(), Folder)
		&& FSLWeatherAssets::Build([this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); });
}

bool USLCreateAssetsCommandlet::CreateLight()
{
	const FString Folder = FSLLightAssets::GetFolder();
	return FSLLightAssets::Build(
		[this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); },
		[this, &Folder](UClass* ParentClass, const FString& Name) { return FindOrCreateBlueprint(Folder, ParentClass, Name); });
}

bool USLCreateAssetsCommandlet::CreateWetness()
{
	return FSLWetnessAssets::Build([this](UClass* Class, const FString& Name, bool& bOutFill)
	{
		return FindOrCreate(FSLWetnessAssets::GetFolder(), Class, Name, bOutFill);
	});
}

bool USLCreateAssetsCommandlet::CreateNightLight()
{
	const FString Folder = FSLNightLightAssets::GetFolder();
	return ImportDefinitions(TEXT("SourceData/027_Nachtlicht"), *USLLightDef::StaticClass(), Folder)
		&& FSLNightLightAssets::Build(
			[this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); },
			[this, &Folder](UClass* ParentClass, const FString& Name) { return FindOrCreateBlueprint(Folder, ParentClass, Name); });
}

bool USLCreateAssetsCommandlet::CreateFx()
{
	const FString Folder = FSLFxAssets::GetFolder();
	return ImportDefinitions(TEXT("SourceData/028_Partikel"), *USLFxDef::StaticClass(), Folder)
		&& FSLFxAssets::Build([this, &Folder](UClass* Class, const FString& Name, bool& bOutFill)
		{
			return FindOrCreate(Folder, Class, Name, bOutFill);
		});
}

bool USLCreateAssetsCommandlet::CreateGraphics()
{
	const FString Folder = FSLGraphicsAssets::GetFolder();
	const bool bBuilt = FSLGraphicsAssets::Build([this, &Folder](UClass* Class, const FString& Name, bool& bOutFill)
	{
		return FindOrCreate(Folder, Class, Name, bOutFill);
	});
	const USLQualityPresets* const Presets = bBuilt ? FSLGraphicsAssets::LoadPresets() : nullptr;
	if (Presets == nullptr)
	{
		return false;
	}
	for (const FSLGraphicsOption& Option : Presets->Options)
	{
		// Die Bilder entstehen erst im laufenden Spiel mit sl.Graphics.Previews.
		const FString FileName = FSLGraphicsAssets::GetSourceFolder() / TEXT("Vorschau") / Option.Id.ToString() + TEXT(".png");
		if (FPaths::FileExists(FileName) && FindOrCreateIcon(Folder, FSLGraphicsOption::GetPreviewName(Option.Id), FileName) == nullptr)
		{
			return false;
		}
	}
	return true;
}

bool USLCreateAssetsCommandlet::CreateCamera()
{
	return FSLCameraAssets::Build([this](UClass* Class, const FString& Name, bool& bOutFill)
	{
		return FindOrCreate(FSLCameraAssets::GetFolder(), Class, Name, bOutFill);
	});
}

bool USLCreateAssetsCommandlet::CreateCharacter()
{
	const FString Folder = FSLCharacterAssets::GetFolder();
	return FSLCharacterAssets::Build(
		[this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); },
		[this, &Folder](UClass* ParentClass, const FString& Name) { return FindOrCreateBlueprint(Folder, ParentClass, Name); });
}

bool USLCreateAssetsCommandlet::CreateMotion()
{
	// Erst die Gangarten aus der CSV-Datei, die Datenbanken fragen sie nach dem Spiegeln.
	const FString Folder = FSLMotionAssets::GetFolder();
	return ImportDefinitions(TEXT("SourceData/034_Motion-Matching"), *USLLocomotionStyleDef::StaticClass(), Folder)
		&& FSLMotionAssets::Build([this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); });
}

bool USLCreateAssetsCommandlet::CreateVehicle()
{
	const FString Folder = FSLVehicleAssets::GetFolder();
	return FSLVehicleAssets::Build(
		[this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); },
		[this, &Folder](UClass* ParentClass, const FString& Name) { return FindOrCreateBlueprint(Folder, ParentClass, Name); });
}

bool USLCreateAssetsCommandlet::CreateSeats()
{
	const FString Folder = FSLSeatAssets::GetFolder();
	return FSLSeatAssets::Build([this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); });
}

bool USLCreateAssetsCommandlet::CreateCars()
{
	const FString Folder = FSLCarAssets::GetFolder();
	return FSLCarAssets::Build(
			[this, &Folder](UClass* Class, const FString& Name, bool& bOutFill) { return FindOrCreate(Folder, Class, Name, bOutFill); },
			[this, &Folder](UClass* ParentClass, const FString& Name) { return FindOrCreateBlueprint(Folder, ParentClass, Name); })
		&& ImportDefinitions(FSLCarAssets::GetSourceFolder(), *USLVehicleDef::StaticClass(), Folder);
}

bool USLCreateAssetsCommandlet::CreatePartition()
{
	return FSLPartitionAssets::Build([this](UClass* Class, const FString& Name, bool& bOutFill)
	{
		return FindOrCreate(FSLPartitionAssets::GetFolder(), Class, Name, bOutFill);
	});
}

bool USLCreateAssetsCommandlet::CreateKeyIcons(USLInputConfig& Config, const FString& Folder)
{
	const FString SourceFolder = FPaths::ProjectDir() / TEXT("SourceArt/003_Eingabe");
	Config.KeyCapIcon = FindOrCreateIcon(Folder, TEXT("T_Key_Cap"), SourceFolder / TEXT("T_Key_Cap.png"));
	bool bOk = !Config.KeyCapIcon.IsNull();
	for (const FSLDefaultKey& Default : FSLInputDefaults::GetKeys())
	{
		const FKey& Key = Default.Key;
		const bool bHasOwnIcon = Key.IsGamepadKey() || Key.IsMouseButton() || Key == EKeys::Mouse2D;
		if (!bHasOwnIcon || Config.KeyIcons.Contains(Key))
		{
			continue;
		}
		const FString Name = TEXT("T_Key_") + Key.ToString();
		UTexture2D* const Icon = FindOrCreateIcon(Folder, Name, SourceFolder / Name + TEXT(".png"));
		if (Icon != nullptr)
		{
			Config.KeyIcons.Add(Key, Icon);
		}
		bOk &= Icon != nullptr;
	}
	return bOk;
}

UTexture2D* USLCreateAssetsCommandlet::FindOrCreateIcon(const FString& Folder, const FString& Name, const FString& FileName)
{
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
	if (FSLAssetWriter::Exists(PackageName))
	{
		return LoadExisting(PackageName, Class);
	}

	UObject* const Asset = FSLAssetWriter::Create(PackageName, Class);
	Created.Add(Asset);
	bOutIsNew = true;
	return Asset;
}

UObject* USLCreateAssetsCommandlet::FindOrCreateBlueprint(const FString& Folder, UClass* ParentClass, const FString& Name)
{
	const FString PackageName = Folder / Name;
	if (FSLAssetWriter::Exists(PackageName))
	{
		return LoadExisting(PackageName, UBlueprint::StaticClass());
	}

	UObject* const Asset = FSLAssetWriter::CreateBlueprint(PackageName, ParentClass);
	if (Asset != nullptr)
	{
		Created.Add(Asset);
	}
	return Asset;
}

bool USLCreateAssetsCommandlet::StoreMesh(const FString& Folder, const FString& Name, TFunctionRef<bool(UStaticMesh& Mesh)> Fill)
{
	const FString PackageName = Folder / Name;
	if (FSLAssetWriter::Exists(PackageName))
	{
		++ExistingCount;
		return true;
	}
	UStaticMesh* const Mesh = CastChecked<UStaticMesh>(FSLAssetWriter::Create(PackageName, UStaticMesh::StaticClass()));
	if (!Fill(*Mesh) || !FSLAssetWriter::Save(*Mesh))
	{
		return false;
	}
	++StoredCount;
	// Ab jetzt liegt es auf der Festplatte. Ohne dieses Kennzeichen darf die Engine es wegräumen.
	Mesh->ClearFlags(RF_Standalone);
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	return true;
}

UObject* USLCreateAssetsCommandlet::LoadExisting(const FString& PackageName, UClass* Class)
{
	UObject* const Existing = FSLAssetWriter::Load(PackageName, Class);
	if (Existing != nullptr)
	{
		++ExistingCount;
	}
	return Existing;
}

bool USLCreateAssetsCommandlet::SaveCreated()
{
	bool bOk = true;
	for (UObject* const Asset : Created)
	{
		if (FSLAssetWriter::Save(*Asset))
		{
			UE_LOG(LogSLEditor, Display, TEXT("Angelegt: %s"), *Asset->GetOutermost()->GetName());
		}
		else
		{
			bOk = false;
		}
	}
	return bOk;
}
