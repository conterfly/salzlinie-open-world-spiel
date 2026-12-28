// Schreibt ein ZIP ohne Kompression in den Arbeitsspeicher. In jedem Thread benutzbar.
//
// Die Engine hat FZipArchiveWriter, aber nur in einem Modul für den Editor. Im Test-Build fehlt es.

#pragma once

#include "CoreMinimal.h"
#include "Misc/DateTime.h"

class SLCORE_API FSLZipWriter
{
public:
	/** Time steht als Datum bei jeder Datei. */
	explicit FSLZipWriter(const FDateTime& InTime);

	/** Name ohne Umlaute, Ordner mit Schrägstrich. */
	void Add(const FString& Name, TConstArrayView<uint8> Data);

	/** Text als UTF-8 mit BOM, damit der Windows-Editor die Umlaute richtig zeigt. */
	void AddText(const FString& Name, const FString& Text);

	/** Schließt das Archiv ab. Danach ist der Schreiber leer. */
	TArray<uint8> Finish();

private:
	struct FEntry
	{
		TArray<uint8> Name;
		uint32 Crc = 0;
		uint32 Size = 0;
		uint32 Offset = 0;
	};

	void Write16(uint16 Value);
	void Write32(uint32 Value);

	/** Felder, die im Kopf vor den Daten und im Verzeichnis gleich sind. */
	void WriteCommon(const FEntry& Entry);

	TArray<uint8> Bytes;
	TArray<FEntry> Entries;
	uint16 DosTime = 0;
	uint16 DosDate = 0;
};
