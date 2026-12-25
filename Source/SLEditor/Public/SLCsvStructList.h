// Füllt eine Liste von Structs in einem Asset aus einer CSV-Datei, z. B. USLSurfaceTable::Rows.

#pragma once

#include "CoreMinimal.h"

struct SLEDITOR_API FSLCsvStructList
{
	/**
	 * Kopfzeile = Feldnamen des Structs, je Zeile ein Eintrag. Ersetzt den bisherigen Inhalt.
	 * Bei einem Fehler bleibt die Liste, wie sie war, und das Log nennt Datei, Zeile und Grund.
	 */
	static bool ReadFile(const FString& FileName, UObject& Asset, FName ListName);
};
