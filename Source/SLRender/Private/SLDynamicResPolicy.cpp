#include "SLDynamicResPolicy.h"

#include "Graphics/SLGraphicsSettings.h"
#include "Graphics/SLQualityPresets.h"
#include "HAL/IConsoleManager.h"
#include "SLLog.h"

namespace
{
	/** Ohne Bildgrenze gilt das Ziel des Spiels: 60 Bilder pro Sekunde. */
	constexpr float DefaultFps = 60.0f;

	float GetChosenNumber(const USLGraphicsSettings& Settings, ESLGraphicsKind Kind, float Fallback)
	{
		const USLQualityPresets& Presets = Settings.GetCatalog();
		const FSLGraphicsOption* const Option = Presets.FindOption(Kind);
		const FSLGraphicsStep* const Step = Option != nullptr ? Presets.FindStep(Option->Id, Settings.GetStep(Option->Id)) : nullptr;
		return Step != nullptr ? Step->SettingNumber : Fallback;
	}

	void SetDynamicRes(const TCHAR* Name, float Value)
	{
		IConsoleVariable* const Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		if (Variable == nullptr)
		{
			UE_LOG(LogSLRender, Warning, TEXT("%s gibt es in dieser Engine nicht, die dynamische Aufloesung laeuft mit ihren eigenen Werten"), Name);
			return;
		}
		Variable->Set(Value, ECVF_SetByGameSetting);
	}
}

void USLDynamicResPolicy::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	AppliedHandle = USLGraphicsSettings::OnApplied().AddStatic(&USLDynamicResPolicy::Apply);
}

void USLDynamicResPolicy::Deinitialize()
{
	USLGraphicsSettings::OnApplied().Remove(AppliedHandle);
	Super::Deinitialize();
}

FSLDynamicResValues USLDynamicResPolicy::MakeValues(const USLGraphicsSettings& Settings)
{
	constexpr float MsPerSec = 1000.0f;
	const USLQualityPresets& Presets = Settings.GetCatalog();
	const float LimitFps = GetChosenNumber(Settings, ESLGraphicsKind::FrameLimit, 0.0f);
	FSLDynamicResValues Values;
	Values.MaxPct = GetChosenNumber(Settings, ESLGraphicsKind::RenderScale, Presets.ReferenceScalePct);
	Values.MinPct = Values.MaxPct * Presets.MinScaleFactor;
	Values.FrameMs = MsPerSec / (LimitFps > 0.0f ? LimitFps : DefaultFps);
	Values.HeadroomPct = FMath::Clamp(100.0f * (1.0f - Presets.TargetGpuMs * DefaultFps / MsPerSec), 0.0f, 90.0f);
	return Values;
}

void USLDynamicResPolicy::Apply(const USLGraphicsSettings& Settings)
{
	const FSLDynamicResValues Values = MakeValues(Settings);
	SetDynamicRes(TEXT("r.DynamicRes.MinScreenPercentage"), Values.MinPct);
	SetDynamicRes(TEXT("r.DynamicRes.MaxScreenPercentage"), Values.MaxPct);
	SetDynamicRes(TEXT("r.DynamicRes.FrameTimeBudget"), Values.FrameMs);
	SetDynamicRes(TEXT("r.DynamicRes.TargetedGPUHeadRoomPercentage"), Values.HeadroomPct);
}
