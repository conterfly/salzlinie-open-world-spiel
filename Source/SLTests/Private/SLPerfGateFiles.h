// Übergabe eines Messlaufs an Tools/PerfGate.py: die Grenzen aus DA_PerfBudgets und je Lauf eine Datei des CSV Profilers.

#pragma once

#include "CoreMinimal.h"

class USLPerfBudgets;

class FSLPerfGateFiles
{
public:
	/** Leert den Ordner und schreibt Budgets.csv. */
	explicit FSLPerfGateFiles(const FString& InFolder);

	/** Budgets.csv ließ sich schreiben. */
	bool IsReady() const { return bReady; }

	/** Kopiert die Datei eines Laufs als Lauf<Nr>.csv in den Ordner. */
	bool AddRun(const FString& ProfileFile);

	const FString& GetFolder() const { return Folder; }

private:
	static TArray<FString> GetBudgetLines(const USLPerfBudgets& Budgets);

	FString Folder;
	int32 RunCount = 0;
	bool bReady = false;
};
