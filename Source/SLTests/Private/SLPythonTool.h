// Startet ein Python-Skript aus Tools/ mit dem Python der Engine und wartet auf sein Ende.

#pragma once

#include "CoreMinimal.h"

struct FSLPythonTool
{
	/**
	 * Script z. B. PerfGate.py, Arguments wie auf der Kommandozeile, Pfade in Anführungszeichen.
	 * Liefert den Exitcode oder -1, wenn Python oder das Skript fehlt. OutOutput enthält alles, was das Skript ausgibt.
	 */
	static int32 Run(const TCHAR* Script, const FString& Arguments, FString& OutOutput);
};
