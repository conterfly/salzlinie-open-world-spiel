// Tabelle mit Messwerten und Grenzen unter Saved/Messwerte/<Ordner>/<Test>.csv.

#pragma once

#include "CoreMinimal.h"

class FSLMeasureFile
{
public:
	/** Folder z. B. 041_Fahrphysik, Name z. B. BrakeDry. */
	FSLMeasureFile(const FString& Folder, const FString& Name);

	/** Ordner eines Moduls unter Saved/Messwerte. */
	static FString GetFolder(const FString& Folder);

	/** Fügt eine Zeile an. true, wenn der Wert in den Grenzen liegt, beide eingeschlossen. */
	bool Add(const FString& What, double Value, const FString& Unit, double Min, double Max);

	bool Save() const;

	const FString& GetFileName() const { return FileName; }

	/** Drei Nachkommastellen mit Komma wie in allen CSV-Dateien des Projekts. */
	static FString ToCsvNumber(double Value);

private:
	FString FileName;
	TArray<FString> Lines;
};
