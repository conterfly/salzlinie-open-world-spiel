// Startet jeden passenden Test viele Male hintereinander und meldet, welche wackeln.
//
// Konsolenbefehl im Editor: sl.Test.Repeat SL.Core 50
// Mit „Quit“ am Ende beendet sich der Editor danach selbst, so ruft ihn Tools/Test.ps1 -Repeat auf.
// Ergebnis: Saved/Messwerte/008_Automatische-Tests/Wiederholungen.csv

#pragma once

#include "CoreMinimal.h"

#if WITH_SL_DEBUG && WITH_DEV_AUTOMATION_TESTS

#include "Containers/Ticker.h"
#include "SLFlakyDetector.h"

class FSLFlakyRun : public TSharedFromThis<FSLFlakyRun>
{
public:
	/** Beginnt mit dem nächsten Bild. false, wenn kein Test passt oder schon ein Lauf oder Test aktiv ist. */
	static bool Start(const FString& Filter, int32 RunCount, bool bQuit);

private:
	struct FEntry
	{
		FString DisplayName;

		/** Name der Testklasse mit Parametern, damit startet das Testsystem. */
		FString TestName;
		FString FullPath;
		FSLFlakyDetector Detector;
	};

	bool HandleTicker(float DeltaSec);
	void FinishTest();
	void AddRun(bool bGood, const FString& Message);
	void SaveResult() const;

	TArray<FEntry> Entries;
	int32 EntryIndex = 0;
	int32 RunCount = 0;
	bool bQuit = false;
	bool bTestRunning = false;
};

#endif
