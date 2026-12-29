#include "SLWetnessAssets.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/Paths.h"
#include "SLAssetWriter.h"
#include "SLCsvStructList.h"
#include "SLMaterialAssets.h"
#include "SLWetnessSettings.h"

bool FSLWetnessAssets::Build(FObjectSource Source)
{
	bool bIsNew = false;
	auto* const Settings = Cast<USLWetnessSettings>(Source(USLWetnessSettings::StaticClass(), TEXT("DA_WetnessSettings"), bIsNew));
	if (Settings == nullptr || !bIsNew)
	{
		return Settings != nullptr;
	}
	const auto LoadMap = [](const TCHAR* Name)
	{
		return Cast<UTextureRenderTarget2D>(FSLAssetWriter::Load(FSLMaterialAssets::GetFolder() / Name, UTextureRenderTarget2D::StaticClass()));
	};
	Settings->WorldParams = Cast<UMaterialParameterCollection>(FSLAssetWriter::Load(FSLMaterialAssets::GetFolder() / TEXT("MPC_World"), UMaterialParameterCollection::StaticClass()));
	Settings->RoofTexture = LoadMap(FSLMaterialAssets::RoofTextureName);
	Settings->PuddleTexture = LoadMap(FSLMaterialAssets::PuddleTextureName);
	Settings->TireTexture = LoadMap(FSLMaterialAssets::TireTextureName);
	Settings->PrintTexture = LoadMap(FSLMaterialAssets::PrintTextureName);
	if (Settings->PrintTexture == nullptr || Settings->WorldParams == nullptr || Settings->RoofTexture == nullptr || Settings->PuddleTexture == nullptr || Settings->TireTexture == nullptr)
	{
		return false;
	}
	const FString Folder = FPaths::ProjectDir() / TEXT("SourceData/026_Nasse-Oberflaechen");
	return FSLCsvStructList::ReadFile(Folder / TEXT("SLWetFriction.csv"), *Settings, GET_MEMBER_NAME_CHECKED(USLWetnessSettings, WetFrictions))
		&& FSLCsvStructList::ReadFile(Folder / TEXT("SLSoils.csv"), *Settings, GET_MEMBER_NAME_CHECKED(USLWetnessSettings, Soils));
}
