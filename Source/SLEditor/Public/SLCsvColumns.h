// Ordnet die Spalten einer CSV-Tabelle den Feldern einer Klasse oder eines Structs zu.
// Ein Punkt führt in ein Struct hinein: State.Coverage01 ist das Feld Coverage01 im Feld State.

#pragma once

#include "CoreMinimal.h"
#include "SLCsvResult.h"

class FProperty;
class FSLCsvTable;
class UStruct;

class SLEDITOR_API FSLCsvColumns
{
public:
	/** Unbekannte und doppelte Spalten werden gemeldet und danach ignoriert. Spalten vor FirstColumn gehören zu keinem Feld, z. B. ein Schlüssel. */
	void Map(const UStruct& Type, const FSLCsvTable& Table, TArray<FSLCsvError>& OutErrors, int32 FirstColumn = 0);

	int32 Num() const { return Fields.Num(); }

	/** Nummer der Spalte zu diesem Feld der Klasse selbst oder INDEX_NONE. */
	int32 Find(FName FieldName) const;

	/** Überträgt eine Zeile und liefert alle ihre Fehler. Leere Zellen lassen den bisherigen Wert stehen. */
	TArray<FString> Fill(void* Container, const TArray<FString>& Cells, const FString& TextKey) const;

private:
	/** Weg von der Klasse bis zum Feld, meist nur ein Schritt. */
	using FPath = TArray<const FProperty*>;

	/** Leer, wenn es das Feld nicht gibt oder es im Editor nicht änderbar ist. */
	static FPath FindPath(const UStruct& Type, const FString& Name);

	/** Je Spalte das Feld, leer bei einer ignorierten Spalte. */
	TArray<FPath> Fields;
	bool bDecimalComma = false;
};
