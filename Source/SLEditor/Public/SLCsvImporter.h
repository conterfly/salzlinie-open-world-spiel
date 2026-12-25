// Importiert Definitionen aus CSV-Dateien. Aufruf über Tools/ImportCsv.ps1 oder aus Editor-Code.

#pragma once

#include "CoreMinimal.h"
#include "SLCsvResult.h"
#include "UObject/Object.h"

#include "SLCsvImporter.generated.h"

class FSLCsvTable;

/**
 * Kopfzeile = Feldnamen der Klasse, die Spalte Id ist Pflicht. Je Zeile entsteht ein Asset DA_Bereich_Name.
 * Leere Zellen lassen den bisherigen Wert stehen. Listen und Tags in einer Zelle mit | trennen.
 * Eine fehlerhafte Zeile ändert nichts und hält die übrigen nicht auf.
 */
UCLASS()
class SLEDITOR_API USLCsvImporter : public UObject
{
	GENERATED_BODY()

public:
	/** Folder ist ein Inhaltsordner, z. B. /Game/SL/Economy/076_Ausruestung. */
	FSLCsvResult ImportFile(const FString& FileName, UClass& DefinitionClass, const FString& Folder, ESLCsvMode Mode);

	FSLCsvResult ImportText(const FString& Text, UClass& DefinitionClass, const FString& Folder, ESLCsvMode Mode);

private:
	/** Leer bei Erfolg, sonst alle Fehler der Zeile. */
	TArray<FString> ImportRow(const TArray<FString>& Cells, UClass& DefinitionClass, const FString& Folder, ESLCsvMode Mode, FSLCsvResult& Result);

	/** Überträgt alle Zellen einer Zeile in das Objekt. */
	TArray<FString> FillObject(UObject& Object, const TArray<FString>& Cells) const;

	/** Je Spalte das Feld der Klasse, nullptr bei unbekannter Spalte. */
	TArray<const FProperty*> Columns;
	int32 IdColumn = INDEX_NONE;
	bool bDecimalComma = false;

	/** IDs aus dieser Datei, für die es schon ein Asset gibt, mit dessen Paket. */
	TMap<FName, FString> PackagesById;

	/** Schon gelesene IDs dieser Datei. */
	TSet<FName> IdsInFile;
};
