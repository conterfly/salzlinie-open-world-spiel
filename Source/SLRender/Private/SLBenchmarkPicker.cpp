#include "SLBenchmarkPicker.h"

#include "Graphics/SLQualityPresets.h"

FSLBenchmarkPicker::FSLBenchmarkPicker(const USLQualityPresets& InPresets, const TMap<FName, FName>& Choices, double ScreenPixelCount)
	: Presets(InPresets)
{
	for (int32 Level = 0; Level < USLQualityPresets::PresetCount; ++Level)
	{
		TMap<FName, FName> LevelChoices = Choices;
		Presets.SetPreset(static_cast<ESLGraphicsPreset>(Level), LevelChoices);
		ReferenceMs.Add(FMath::Max(Presets.GetGpuMs(LevelChoices, ScreenPixelCount), UE_DOUBLE_SMALL_NUMBER));
	}
}

TArray<int32> FSLBenchmarkPicker::GetSceneOrder(const USLQualityPresets& Presets)
{
	TArray<int32> Order;
	for (int32 Index = 0; Index < Presets.Scenes.Num(); ++Index)
	{
		Order.Add(Index);
	}
	Order.StableSort([&Presets](int32 Left, int32 Right) { return Presets.Scenes[Left].LoadFactor > Presets.Scenes[Right].LoadFactor; });
	return Order;
}

void FSLBenchmarkPicker::Add(ESLGraphicsPreset Preset, int32 Scene, double PercentileMs)
{
	const int32 Level = static_cast<int32>(Preset);
	if (ensureMsgf(ReferenceMs.IsValidIndex(Level) && Presets.Scenes.IsValidIndex(Scene), TEXT("Einmessung: Stufe %d oder Szene %d gibt es nicht"), Level, Scene))
	{
		Samples.Add({ Level, PercentileMs / (ReferenceMs[Level] * Presets.Scenes[Scene].LoadFactor) });
	}
}

double FSLBenchmarkPicker::Predict(ESLGraphicsPreset Preset) const
{
	// Keine Karte ist in allem gleich schnell. Deshalb zählen nur die Messungen, die der gefragten Stufe am nächsten liegen.
	const int32 Level = static_cast<int32>(Preset);
	int32 NearestGap = MAX_int32;
	double Sum = 0.0;
	int32 Count = 0;
	for (const FSample& Sample : Samples)
	{
		const int32 Gap = FMath::Abs(Sample.Level - Level);
		if (Gap < NearestGap)
		{
			NearestGap = Gap;
			Sum = 0.0;
			Count = 0;
		}
		if (Gap == NearestGap)
		{
			Sum += Sample.SlowFactor;
			++Count;
		}
	}
	return ReferenceMs[Level] * Sum / FMath::Max(Count, 1);
}

ESLGraphicsPreset FSLBenchmarkPicker::GetBest() const
{
	if (Samples.IsEmpty())
	{
		return ESLGraphicsPreset::High;
	}
	for (int32 Level = USLQualityPresets::PresetCount - 1; Level > 0; --Level)
	{
		if (Predict(static_cast<ESLGraphicsPreset>(Level)) <= Presets.TargetPercentileMs)
		{
			return static_cast<ESLGraphicsPreset>(Level);
		}
	}
	return ESLGraphicsPreset::Low;
}

ESLGraphicsPreset FSLBenchmarkPicker::GetNextPreset() const
{
	/** So nah am Ziel ist die Vorhersage zu unsicher, die Stufe wird selbst gemessen: 25 Prozent. */
	constexpr double UnsureLog = 0.25;
	const ESLGraphicsPreset Best = GetBest();
	int32 Closest = INDEX_NONE;
	double ClosestGap = UnsureLog;
	for (int32 Level = 0; Level < USLQualityPresets::PresetCount && !Samples.IsEmpty(); ++Level)
	{
		const bool bIsKnown = Samples.ContainsByPredicate([Level](const FSample& Sample) { return Sample.Level == Level; });
		const double Gap = FMath::Abs(FMath::Loge(FMath::Max(Predict(static_cast<ESLGraphicsPreset>(Level)), UE_DOUBLE_SMALL_NUMBER) / Presets.TargetPercentileMs));
		if (!bIsKnown && Gap < ClosestGap)
		{
			Closest = Level;
			ClosestGap = Gap;
		}
	}
	return Closest != INDEX_NONE ? static_cast<ESLGraphicsPreset>(Closest) : Best;
}
