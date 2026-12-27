#include "SLCharacterAssets.h"

#include "Misc/Paths.h"
#include "SLCharacter.h"
#include "SLCsvStructList.h"
#include "SLMovementSettings.h"

bool FSLCharacterAssets::Build(FObjectSource Source, FBlueprintSource BlueprintSource)
{
	bool bIsNew = false;
	USLMovementSettings* const Settings = Cast<USLMovementSettings>(Source(USLMovementSettings::StaticClass(), TEXT("DA_Movement_Default"), bIsNew));
	if (Settings == nullptr)
	{
		return false;
	}
	const FString SpeedFile = FPaths::ProjectDir() / TEXT("SourceData/031_Laufen/SLSurfaceSpeeds.csv");
	if (bIsNew && !FSLCsvStructList::ReadFile(SpeedFile, *Settings, GET_MEMBER_NAME_CHECKED(USLMovementSettings, SurfaceSpeeds)))
	{
		return false;
	}
	return BlueprintSource(ASLCharacter::StaticClass(), TEXT("BP_Character_Mara")) != nullptr;
}
