// Füllt einzelne Data Assets aus einer gemeinsamen CSV-Datei: Die erste Spalte ist der Name, alle anderen sind Felder der Klasse.
// Für Klassen ohne eigene ID. Mit ID gilt USLCsvImporter.

#pragma once

#include "CoreMinimal.h"
#include "SLCsvColumns.h"
#include "SLCsvTable.h"

class SLEDITOR_API FSLCsvObjects
{
public:
	/** false mit Log-Fehler, wenn die Datei nicht lesbar ist oder eine Spalte nicht zur Klasse passt. */
	bool Read(const FString& InFileName, const UClass& Class);

	/** Namen aller Zeilen. */
	TArray<FString> GetNames() const;

	/** Überträgt die Zeile mit diesem Namen. false mit Log-Fehler, wenn es sie nicht gibt oder ein Wert nicht passt. */
	bool Fill(const FString& Name, UObject& Asset) const;

private:
	FString FileName;
	FSLCsvTable Table;
	FSLCsvColumns Columns;
};
