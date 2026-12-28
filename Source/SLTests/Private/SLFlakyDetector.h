// Urteil über einen oft wiederholten Test: stabil, wackelt oder immer rot.

#pragma once

#include "CoreMinimal.h"

class FSLFlakyDetector
{
public:
	enum class EVerdict : uint8
	{
		Stable,
		Flaky,
		Broken
	};

	static constexpr int32 DefaultRunCount = 50;

	/** Erlaubter Anteil roter Läufe. Bei 50 Läufen ist damit schon einer zu viel. */
	static constexpr double MaxFailurePct = 1.0;

	/** Hält einen Lauf fest. Von mehreren Meldungen bleibt die erste. */
	void AddRun(bool bGood, const FString& Message);

	int32 GetRunCount() const { return RunCount; }
	int32 GetFailureCount() const { return FailureCount; }
	const FString& GetMessage() const { return FirstMessage; }

	EVerdict GetVerdict() const;

	/** „stabil“, „wackelt“ oder „immer rot“. Tools/TestReport.py kennt diese Wörter. */
	const TCHAR* GetVerdictName() const;

private:
	FString FirstMessage;
	int32 RunCount = 0;
	int32 FailureCount = 0;
};
