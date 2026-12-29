#include "SLMovementSettings.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

double USLMovementSettings::GetSpeedCmPerSec(ESLGait Gait) const
{
	switch (Gait)
	{
	case ESLGait::Walk:
		return WalkMps * 100.0;
	case ESLGait::Sprint:
		return SprintMps * 100.0;
	default:
		return JogMps * 100.0;
	}
}

float USLMovementSettings::GetSurfaceFactor(const FGameplayTag& Type) const
{
	const FSLSurfaceSpeed* const Row = SurfaceSpeeds.FindByPredicate([&Type](const FSLSurfaceSpeed& Item) { return Item.Type == Type; });
	return Row != nullptr ? Row->SpeedFactor : 1.0f;
}

float USLMovementSettings::GetSinkFactor(float SinkCm) const
{
	return FMath::Lerp(1.0f, DeepSpeedFactor, FMath::Clamp(SinkCm / DeepSinkCm, 0.0f, 1.0f));
}

#if WITH_EDITOR
EDataValidationResult USLMovementSettings::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};

	if (WalkMps >= JogMps || JogMps >= SprintMps)
	{
		AddProblem(TEXT("WalkMps, JogMps und SprintMps muessen in dieser Reihenfolge groesser werden"));
	}
	for (int32 Index = 0; Index < SurfaceSpeeds.Num(); ++Index)
	{
		const FGameplayTag& Type = SurfaceSpeeds[Index].Type;
		if (SurfaceSpeeds.IndexOfByPredicate([&Type](const FSLSurfaceSpeed& Item) { return Item.Type == Type; }) != Index)
		{
			AddProblem(FString::Printf(TEXT("SurfaceSpeeds[%d]: %s steht schon weiter oben"), Index, *Type.ToString()));
		}
	}
	return Result;
}
#endif
