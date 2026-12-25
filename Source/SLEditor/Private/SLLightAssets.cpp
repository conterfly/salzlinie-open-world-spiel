#include "SLLightAssets.h"

#include "Engine/Blueprint.h"
#include "Misc/Paths.h"
#include "SLAssetWriter.h"
#include "SLCsvStructList.h"
#include "SLLightSettings.h"
#include "SLSkyRig.h"

bool FSLLightAssets::Build(FObjectSource Source, FBlueprintSource BlueprintSource)
{
	bool bIsNew = false;
	USLLightSettings* const Settings = Cast<USLLightSettings>(Source(USLLightSettings::StaticClass(), TEXT("DA_LightSettings"), bIsNew));
	if (Settings == nullptr)
	{
		return false;
	}
	const FString CurveFile = FPaths::ProjectDir() / TEXT("SourceData/021_Beleuchtung/SLLightCurve.csv");
	if (bIsNew && !FSLCsvStructList::ReadFile(CurveFile, *Settings, GET_MEMBER_NAME_CHECKED(USLLightSettings, Curve)))
	{
		return false;
	}
	return BlueprintSource(ASLSkyRig::StaticClass(), TEXT("BP_SkyRig")) != nullptr;
}

UClass* FSLLightAssets::LoadSkyRigClass()
{
	const UBlueprint* const Blueprint = Cast<UBlueprint>(FSLAssetWriter::Load(GetFolder() / TEXT("BP_SkyRig"), UBlueprint::StaticClass()));
	return Blueprint != nullptr ? Blueprint->GeneratedClass.Get() : nullptr;
}
