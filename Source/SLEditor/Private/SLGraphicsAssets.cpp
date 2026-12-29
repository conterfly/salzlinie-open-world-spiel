#include "SLGraphicsAssets.h"

#include "Graphics/SLQualityPresets.h"
#include "Misc/Paths.h"
#include "SLAssetWriter.h"
#include "SLCsvStructList.h"

namespace
{
	constexpr const TCHAR* PresetsName = TEXT("DA_QualityPresets");
}

FString FSLGraphicsAssets::GetSourceFolder()
{
	return FPaths::ProjectDir() / TEXT("SourceData/030_Grafikeinstellungen");
}

bool FSLGraphicsAssets::Build(FObjectSource Source)
{
	bool bIsNew = false;
	auto* const Presets = Cast<USLQualityPresets>(Source(USLQualityPresets::StaticClass(), PresetsName, bIsNew));
	return Presets != nullptr && (!bIsNew || Fill(*Presets));
}

bool FSLGraphicsAssets::Fill(USLQualityPresets& Presets)
{
	const FString Folder = GetSourceFolder();
	return FSLCsvStructList::ReadFile(Folder / TEXT("SLGraphicsOption.csv"), Presets, GET_MEMBER_NAME_CHECKED(USLQualityPresets, Options))
		&& FSLCsvStructList::ReadFile(Folder / TEXT("SLGraphicsStep.csv"), Presets, GET_MEMBER_NAME_CHECKED(USLQualityPresets, Steps))
		&& FSLCsvStructList::ReadFile(Folder / TEXT("SLBenchmarkScene.csv"), Presets, GET_MEMBER_NAME_CHECKED(USLQualityPresets, Scenes));
}

USLQualityPresets* FSLGraphicsAssets::LoadPresets()
{
	return Cast<USLQualityPresets>(FSLAssetWriter::Load(GetFolder() / PresetsName, USLQualityPresets::StaticClass()));
}
