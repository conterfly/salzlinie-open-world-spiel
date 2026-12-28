#include "Perf/SLBudgetCsv.h"

#include "Perf/SLTimingScope.h"
#include "ProfilingDebugging/CsvProfiler.h"

#if CSV_PROFILER

CSV_DEFINE_CATEGORY(SLBudget, true);

bool FSLBudgetCsv::Update()
{
	const bool bWasCapturing = bCapturing;
	bCapturing = FCsvProfiler::IsCapturing();
	if (!bCapturing)
	{
		return false;
	}
	const auto Take = [](ESLPerfCategory Category) { return static_cast<float>(FSLTimingScope::TakeMs(Category)); };
	const float AiMs = Take(ESLPerfCategory::Ai);
	const float PhysicsMs = Take(ESLPerfCategory::Physics);
	const float AnimationMs = Take(ESLPerfCategory::Animation);
	const float GameplayMs = Take(ESLPerfCategory::Gameplay);
	const float StreamingMs = Take(ESLPerfCategory::Streaming);
	const float UiAudioMs = Take(ESLPerfCategory::UiAudio);
	if (bWasCapturing)
	{
		// Beim ersten Bild enthalten die Zähler noch die Zeit vor der Aufnahme.
		CSV_CUSTOM_STAT(SLBudget, Ai, AiMs, ECsvCustomStatOp::Set);
		CSV_CUSTOM_STAT(SLBudget, Physics, PhysicsMs, ECsvCustomStatOp::Set);
		CSV_CUSTOM_STAT(SLBudget, Animation, AnimationMs, ECsvCustomStatOp::Set);
		CSV_CUSTOM_STAT(SLBudget, Gameplay, GameplayMs, ECsvCustomStatOp::Set);
		CSV_CUSTOM_STAT(SLBudget, Streaming, StreamingMs, ECsvCustomStatOp::Set);
		CSV_CUSTOM_STAT(SLBudget, UiAudio, UiAudioMs, ECsvCustomStatOp::Set);
	}
	return true;
}

#else

bool FSLBudgetCsv::Update()
{
	return false;
}

#endif
