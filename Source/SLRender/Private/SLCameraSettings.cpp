#include "SLCameraSettings.h"

#include "SLCameraMath.h"
#include "SLCameraMode.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#include "SLGameplayTags.h"
#endif

const USLCameraMode* USLCameraSettings::FindMode(const FGameplayTag& Tag) const
{
	const TObjectPtr<USLCameraMode>* const Mode = Modes.FindByPredicate([&Tag](const TObjectPtr<USLCameraMode>& Item)
	{
		return Item != nullptr && Item->Values.Mode == Tag;
	});
	return Mode != nullptr ? Mode->Get() : nullptr;
}

#if WITH_EDITOR
EDataValidationResult USLCameraSettings::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};

	if (FindMode(SLTags::Camera_OnFoot) == nullptr)
	{
		AddProblem(TEXT("Modes braucht einen Modus mit dem Tag SL.Camera.OnFoot"));
	}
	for (const TObjectPtr<USLCameraMode>& Mode : Modes)
	{
		if (Mode == nullptr)
		{
			AddProblem(TEXT("Modes hat einen leeren Eintrag"));
			continue;
		}
		if (FindMode(Mode->Values.Mode) != Mode)
		{
			AddProblem(FString::Printf(TEXT("%s: Der Tag %s ist doppelt vergeben"), *Mode->GetName(), *Mode->Values.Mode.ToString()));
		}
		const float WidestFovDeg = FMath::Max(Mode->Values.FovDeg, Mode->Values.FastFovDeg);
		if (FSLCameraMath::GetNearPlaneRadiusCm(NearClipCm, WidestFovDeg) >= RadiusCm)
		{
			AddProblem(FString::Printf(TEXT("%s: Bei %.0f Grad ragt die Schnittebene aus der Kollisionskugel. NearClipCm verkleinern"), *Mode->GetName(), WidestFovDeg));
		}
	}
	if (MinBlendSec > MaxBlendSec)
	{
		AddProblem(TEXT("MinBlendSec muss kleiner als MaxBlendSec sein"));
	}
	if (NightFullEv100 >= NightStartEv100)
	{
		AddProblem(TEXT("NightFullEv100 muss kleiner als NightStartEv100 sein"));
	}
	return Result;
}
#endif
