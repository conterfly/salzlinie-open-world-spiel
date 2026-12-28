#include "Perf/SLPerfBudgets.h"

#include "Misc/PackageName.h"
#include "UObject/SoftObjectPath.h"

const USLPerfBudgets* USLPerfBudgets::Load()
{
	const FSoftObjectPath Path(TEXT("/Game/SL/Core/008_Automatische-Tests/DA_PerfBudgets.DA_PerfBudgets"));
	const USLPerfBudgets* const Asset = FPackageName::DoesPackageExist(Path.GetLongPackageName()) ? Cast<USLPerfBudgets>(Path.TryLoad()) : nullptr;
	return Asset != nullptr ? Asset : GetDefault<USLPerfBudgets>();
}

float USLPerfBudgets::GetCpuMs(ESLPerfCategory Category) const
{
	switch (Category)
	{
	case ESLPerfCategory::Ai: return AiMs;
	case ESLPerfCategory::Physics: return PhysicsMs;
	case ESLPerfCategory::Animation: return AnimationMs;
	case ESLPerfCategory::Gameplay: return GameplayMs;
	case ESLPerfCategory::Streaming: return StreamingMs;
	case ESLPerfCategory::UiAudio: return UiAudioMs;
	default: return 0.0f;
	}
}

FString USLPerfBudgets::GetCategoryName(ESLPerfCategory Category)
{
	switch (Category)
	{
	case ESLPerfCategory::Ai: return TEXT("KI");
	case ESLPerfCategory::Physics: return TEXT("Physik");
	case ESLPerfCategory::Animation: return TEXT("Animation");
	case ESLPerfCategory::Gameplay: return TEXT("Gameplay");
	case ESLPerfCategory::Streaming: return TEXT("Streaming");
	case ESLPerfCategory::UiAudio: return TEXT("UI und Audio");
	default: return TEXT("?");
	}
}
