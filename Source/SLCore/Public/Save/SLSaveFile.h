// Dateiformat des Spielstands: Bytes aus Daten und zurück. Ohne Dateizugriff und in jedem Thread benutzbar.
//
//   4 Byte  Kennung „SLSV“
//   4 Byte  CRC32 über alles Folgende
//   4 Byte  Fassung des Formats
//   Zeit, Karte, Spieltag, Uhrzeit
//   Vorschaubild, mit Oodle gepackt
//   Blöcke, zusammen mit Oodle gepackt
//
// Die ersten 12 Byte bleiben in jeder Fassung gleich. Wer dahinter etwas ändert, erhöht die Fassung und
// ergänzt einen Schritt in USLSaveMigration::AddProjectSteps.

#pragma once

#include "CoreMinimal.h"
#include "Save/SLSaveData.h"
#include "Save/SLSaveTypes.h"

class SLCORE_API FSLSaveFile
{
public:
	/** Leer, wenn Oodle nicht packen konnte. */
	static TArray<uint8> Encode(const FSLSaveData& Data);

	/** Prüft Kennung und CRC32 und packt dann aus. Ok oder Damaged. */
	static ESLSaveResult Decode(const TArray<uint8>& File, FSLSaveData& OutData);

	/** Nur Kennung und CRC32, ohne Auspacken. */
	static bool IsIntact(const TArray<uint8>& File);

	/** Kopf ohne CRC32-Prüfung und ohne Blöcke, für Listen. */
	static bool DecodeHeader(const TArray<uint8>& File, FSLSaveHeader& OutHeader);
};
