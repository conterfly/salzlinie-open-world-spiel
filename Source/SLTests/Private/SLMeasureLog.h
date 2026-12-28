// Prüft Messwerte eines Tests gegen ihre Grenzen und legt sie als CSV ab: Saved/Messwerte/<Ordner>/<Test>.csv

#pragma once

#include "CoreMinimal.h"
#include "SLMeasureFile.h"

class FAutomationTestBase;

/** Schreibt die Datei im Destruktor, also auch bei einem fehlgeschlagenen Messwert. */
class FSLMeasureLog
{
public:
	/** Folder z. B. 041_Fahrphysik, Name z. B. BrakeDry. */
	FSLMeasureLog(FAutomationTestBase& InTest, const TCHAR* Folder, const TCHAR* Name);
	~FSLMeasureLog();

	FSLMeasureLog(const FSLMeasureLog&) = delete;
	FSLMeasureLog& operator=(const FSLMeasureLog&) = delete;

	/** Wert mit Ziel. Tolerance01 ist die erlaubte Abweichung, 0,05 = 5 %. */
	void AddTarget(const FString& What, double Value, const TCHAR* Unit, double Target, double Tolerance01 = 0.05);

	/** Wert mit Grenzen, beide eingeschlossen. */
	void AddRange(const FString& What, double Value, const TCHAR* Unit, double Min, double Max);

private:
	FAutomationTestBase& Test;
	FSLMeasureFile File;
};
