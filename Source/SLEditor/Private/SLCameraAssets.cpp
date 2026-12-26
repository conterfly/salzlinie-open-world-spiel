#include "SLCameraAssets.h"

#include "SLCameraMode.h"
#include "SLCameraModeTable.h"
#include "SLCameraSettings.h"

bool FSLCameraAssets::Build(FObjectSource Source)
{
	const USLCameraModeTable* const Table = USLCameraModeTable::Load();
	bool bIsNew = false;
	USLCameraSettings* const Settings = Cast<USLCameraSettings>(Source(USLCameraSettings::StaticClass(), TEXT("DA_CameraSettings"), bIsNew));
	if (Table == nullptr || Settings == nullptr)
	{
		return false;
	}

	for (const FSLCameraModeValues& Values : Table->Modes)
	{
		// SL.Camera.OnFoot wird zu DA_CameraMode_OnFoot.
		FString Name = Values.Mode.ToString();
		int32 DotIndex = INDEX_NONE;
		if (Name.FindLastChar(TEXT('.'), DotIndex))
		{
			Name.RightChopInline(DotIndex + 1);
		}
		bool bIsNewMode = false;
		USLCameraMode* const Mode = Cast<USLCameraMode>(Source(USLCameraMode::StaticClass(), TEXT("DA_CameraMode_") + Name, bIsNewMode));
		if (Mode == nullptr)
		{
			return false;
		}
		if (bIsNewMode)
		{
			Mode->Values = Values;
		}
		if (bIsNew)
		{
			Settings->Modes.Add(Mode);
		}
	}
	return true;
}
