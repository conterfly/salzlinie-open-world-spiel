// Liest CSV-Text nach RFC 4180 und merkt sich zu jeder Zeile die Zeilennummer in der Datei.

#pragma once

#include "CoreMinimal.h"

/** Eigener Leser, weil deutsches Excel mit Semikolon trennt und FCsvParser nur Komma kennt. */
class SLEDITOR_API FSLCsvTable
{
public:
	struct FRow
	{
		/** Zeile in der Datei, die Kopfzeile ist 1. */
		int32 Line = 0;
		TArray<FString> Cells;
	};

	/** false mit Grund, wenn der Text keine Tabelle ist. Leere Zeilen werden übersprungen, aber mitgezählt. */
	bool Parse(const FString& Text, FString& OutProblem);

	const TArray<FString>& GetHeader() const { return Header; }
	const TArray<FRow>& GetRows() const { return Rows; }

	/** Bei Semikolon als Trennzeichen schreibt Excel Zahlen mit Dezimalkomma. */
	bool UsesDecimalComma() const { return Delimiter == TEXT(';'); }

private:
	/** Häufigstes Zeichen aus Semikolon, Tab und Komma in der ersten Zeile. */
	static TCHAR FindDelimiter(const FString& Text);

	TCHAR Delimiter = TEXT(',');
	TArray<FString> Header;
	TArray<FRow> Rows;
};
