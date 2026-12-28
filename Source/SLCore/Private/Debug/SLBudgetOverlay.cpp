#include "Debug/SLBudgetOverlay.h"

#include "DynamicRHI.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Perf/SLPerfBudgets.h"
#include "Perf/SLTimingScope.h"
#include "RHIStats.h"
#include "RenderTimer.h"

namespace
{
	constexpr double BytesPerMB = 1024.0 * 1024.0;
}

FSLBudgetOverlay::FSLBudgetOverlay(const USLPerfBudgets& InBudgets)
	: Budgets(InBudgets)
{
}

bool FSLBudgetOverlay::Update(double NowSec, uint64 FrameNumber)
{
	if (LastSec >= 0.0 && NowSec - LastSec < UpdateSec)
	{
		return false;
	}
	const bool bFirst = LastSec < 0.0;
	const uint64 FrameCount = FMath::Max<uint64>(1, FrameNumber - LastFrame);
	const double FrameMs = (NowSec - LastSec) * 1000.0 / FrameCount;
	LastSec = NowSec;
	LastFrame = FrameNumber;

	Rows.Reset();
	double CategoryMs[static_cast<int32>(ESLPerfCategory::Count)];
	for (int32 Index = 0; Index < static_cast<int32>(ESLPerfCategory::Count); ++Index)
	{
		CategoryMs[Index] = FSLTimingScope::TakeMs(static_cast<ESLPerfCategory>(Index)) / FrameCount;
	}
	if (bFirst)
	{
		// Noch keine Zeitspanne: Die Zähler stammen aus der Zeit vor dem Einschalten.
		return false;
	}

	AddRow(TEXT("Bild"), FrameMs, Budgets.FrameMs, 1, TEXT("ms"));
	AddRow(TEXT("Game Thread"), FPlatformTime::ToMilliseconds(GGameThreadTime), Budgets.FrameMs, 1, TEXT("ms"));
	AddRow(TEXT("Render Thread"), FPlatformTime::ToMilliseconds(GRenderThreadTime), Budgets.FrameMs, 1, TEXT("ms"));
	for (int32 Index = 0; Index < static_cast<int32>(ESLPerfCategory::Count); ++Index)
	{
		const ESLPerfCategory Category = static_cast<ESLPerfCategory>(Index);
		AddRow(TEXT("  ") + USLPerfBudgets::GetCategoryName(Category), CategoryMs[Index], Budgets.GetCpuMs(Category), 2, TEXT("ms"));
	}

	FRHIMemoryStats VideoMemory;
	if (GDynamicRHI != nullptr)
	{
		// Einzelne GPU-Kategorien gibt die Engine nur über stat GPU und den CSV Profiler her.
		AddRow(TEXT("GPU"), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), Budgets.FrameMs, 1, TEXT("ms"));
		RHIGetMemoryStats(VideoMemory);
	}
	AddRow(TEXT("VRAM"), VideoMemory.UsedLocal / BytesPerMB, Budgets.VideoMemoryMB, 0, TEXT("MB"));
	AddRow(TEXT("RAM"), FPlatformMemory::GetStats().UsedPhysical / BytesPerMB, Budgets.MemoryMB, 0, TEXT("MB"));
	return true;
}

void FSLBudgetOverlay::AddRow(const FString& Name, double Value, double Budget, int32 DigitCount, const TCHAR* Unit)
{
	FRow& Row = Rows.AddDefaulted_GetRef();
	Row.Text = FString::Printf(TEXT("%-16s %8.*f / %.*f %s"), *Name, DigitCount, Value, DigitCount, Budget, Unit);
	Row.bOver = Value > Budget;
}
