// Liest GPU-Zeiten aus einer Datei des CSV Profilers. Für alle Tests mit GPU-Budget.

#pragma once

#include "CoreMinimal.h"

struct FSLGpuCsv
{
	/**
	 * Mittlere GPU-Zeit je Bild in ms, Summe aller Spalten „GPU/…“, deren Name Part enthält.
	 * false, wenn es keine passende Spalte oder kein Bild gibt.
	 */
	static bool ReadMeanMs(const TArray<FString>& Lines, const TCHAR* Part, double& OutMeanMs);
};
