// Dateien der Spielstände: schreiben, prüfen, umbenennen, Sicherungen drehen. In jedem Thread benutzbar, je Ordner nur einer zugleich.
//
//   SL_Slot01.sav            aktueller Stand
//   SL_Slot01.bak1 bis bak3  die drei Stände davor, bak1 ist der jüngste
//   SL_Slot01.tmp            halbfertig, wird nie gelesen

#pragma once

#include "CoreMinimal.h"
#include "Save/SLSaveTypes.h"
#include "Templates/Function.h"

struct FSLSaveData;
struct FSLSaveHeader;

class SLCORE_API FSLSaveStore
{
public:
	/** Bekommt den Fortschritt von 0 bis 1. false bricht genau dort ab, als wäre der Strom weg. Nur Tests brauchen das. */
	using FKeepGoing = TFunctionRef<bool(double /*Share01*/)>;

	/** Folder ist absolut oder relativ zum Projekt, z. B. FPaths::ProjectSavedDir() / "SaveGames". */
	FSLSaveStore(const FString& InFolder, int32 InBackupCount, int64 InMaxBytes);

	/** Ordner für das laufende Spiel. */
	static FString GetDefaultFolder();

	/** Der alte Stand bleibt lesbar, egal an welcher Stelle etwas schiefgeht. */
	ESLSaveResult Write(const FSLSaveSlot& Slot, const FSLSaveData& Data) const;
	ESLSaveResult Write(const FSLSaveSlot& Slot, const FSLSaveData& Data, FKeepGoing KeepGoing) const;

	/** Nimmt die jüngste heile Datei und ersetzt damit eine defekte. Ok, Restored, NotFound oder Damaged. Prüft keine Fassung. */
	ESLSaveResult Read(const FSLSaveSlot& Slot, FSLSaveData& OutData) const;

	/** Kopf für Listen. false, wenn der Platz leer oder unlesbar ist. */
	bool ReadHeader(const FSLSaveSlot& Slot, FSLSaveHeader& OutHeader) const;

	/** Leerer automatischer Platz, sonst der älteste. */
	FSLSaveSlot FindOldestAuto(int32 AutoSlotCount) const;

	/** BackupIndex 0 ist der aktuelle Stand, ab 1 die Sicherungen. */
	FString GetFileName(const FSLSaveSlot& Slot, int32 BackupIndex = 0) const;

private:
	ESLSaveResult WriteTemp(const FString& FileName, const TArray<uint8>& Bytes, FKeepGoing KeepGoing) const;
	bool Rotate(const FSLSaveSlot& Slot, FKeepGoing KeepGoing) const;

	FString Folder;
	int32 BackupCount = 0;
	int64 MaxBytes = 0;
};
