// Liest Mittelwerte aus einer Datei des CSV Profilers. Für alle Tests mit Leistungsmessung.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct FSLProfileCsv
{
	/**
	 * Mittlere GPU-Zeit je Bild in ms, Summe aller Spalten „GPU/…“, deren Name Part enthält.
	 * false, wenn es keine passende Spalte oder kein Bild gibt.
	 */
	static bool ReadGpuMs(const TArray<FString>& Lines, const TCHAR* Part, double& OutMeanMs);

	/** Mittel einer einzelnen Spalte, z. B. FrameTime. false, wenn es die Spalte oder ein Bild nicht gibt. */
	static bool ReadColumn(const TArray<FString>& Lines, const TCHAR* Name, double& OutMean);

private:
	static bool ReadMean(const TArray<FString>& Lines, TFunctionRef<bool(const FString&)> IsWanted, double& OutMean);
};
