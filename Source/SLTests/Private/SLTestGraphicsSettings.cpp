#include "SLTestGraphicsSettings.h"

#include "Engine/Engine.h"
#include "Graphics/SLQualityPresets.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Scalability.h"
#include "UObject/Package.h"

FSLTestGraphicsFile::FSLTestGraphicsFile()
	: OldFile(GGameUserSettingsIni)
	, OldLevels(Scalability::GetQualityLevels())
	, TestFile(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Tests/030_Grafikeinstellungen/GameUserSettings.ini")))
{
	// Das Anwenden ändert auch diese, sie stehen in keiner Option.
	TArray<FString> Names = { TEXT("t.MaxFPS"), TEXT("r.VSync"), TEXT("r.DynamicRes.MinScreenPercentage"), TEXT("r.DynamicRes.MaxScreenPercentage"),
		TEXT("r.DynamicRes.FrameTimeBudget"), TEXT("r.DynamicRes.TargetedGPUHeadRoomPercentage") };
	for (const FSLGraphicsStep& Step : GetDefault<USLTestGraphicsSettings>()->GetCatalog().Steps)
	{
		for (const FString& Variable : Step.Variables)
		{
			FString Name;
			FString Value;
			bool bRestart = false;
			if (FSLGraphicsStep::SplitVariable(Variable, Name, Value, bRestart) && !bRestart && !Name.StartsWith(TEXT("sg.")))
			{
				Names.AddUnique(Name);
			}
		}
	}
	for (const FString& Name : Names)
	{
		if (const IConsoleVariable* const Variable = IConsoleManager::Get().FindConsoleVariable(*Name))
		{
			OldValues.Add(Name, Variable->GetString());
		}
	}
	IFileManager::Get().Delete(*TestFile);
	GGameUserSettingsIni = TestFile;
}

FSLTestGraphicsFile::~FSLTestGraphicsFile()
{
	GGameUserSettingsIni = OldFile;
	IFileManager::Get().Delete(*TestFile);

	// Die Gruppen sg.* gehören der Skalierung. Mit höherem Rang gesetzt nähmen sie von ihr nichts mehr an.
	Scalability::SetQualityLevels(OldLevels);
	for (const TPair<FString, FString>& Old : OldValues)
	{
		if (IConsoleVariable* const Variable = IConsoleManager::Get().FindConsoleVariable(*Old.Key))
		{
			Variable->Set(*Old.Value, ECVF_SetByGameSetting);
		}
	}
	if (GEngine != nullptr)
	{
		GEngine->SetDynamicResolutionUserSetting(false);
	}
}

USLTestGraphicsSettings* FSLTestGraphicsFile::MakeSettings()
{
	USLTestGraphicsSettings* const Settings = NewObject<USLTestGraphicsSettings>(GetTransientPackage());
	Settings->LoadSettings(/*bForceReload*/ false);
	return Settings;
}
