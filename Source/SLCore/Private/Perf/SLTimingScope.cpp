#include "Perf/SLTimingScope.h"

#include "HAL/PlatformTime.h"

#include <atomic>

namespace
{
	constexpr int32 CategoryCount = static_cast<int32>(ESLPerfCategory::Count);

	std::atomic<uint64> UsedCycles[CategoryCount];

	/** Innerste laufende Messung dieses Threads. */
	thread_local FSLTimingScope* InnermostScope = nullptr;
}

FSLTimingScope::FSLTimingScope(ESLPerfCategory InCategory)
	: Outer(InnermostScope)
	, Category(InCategory)
{
	InnermostScope = this;
	StartCycles = FPlatformTime::Cycles64();
}

FSLTimingScope::~FSLTimingScope()
{
	const uint64 AllCycles = FPlatformTime::Cycles64() - StartCycles;
	UsedCycles[static_cast<int32>(Category)].fetch_add(AllCycles - FMath::Min(AllCycles, InnerCycles), std::memory_order_relaxed);
	if (Outer != nullptr)
	{
		Outer->InnerCycles += AllCycles;
	}
	InnermostScope = Outer;
}

double FSLTimingScope::TakeMs(ESLPerfCategory InCategory)
{
	return FPlatformTime::ToMilliseconds64(UsedCycles[static_cast<int32>(InCategory)].exchange(0, std::memory_order_relaxed));
}
