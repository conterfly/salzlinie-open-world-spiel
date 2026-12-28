// Befehlsregister: findet alle Konsolenbefehle mit dem Präfix sl. und führt sie aus.
// Wer einen Befehl anlegt, meldet ihn damit an. Eine zweite Liste gibt es nicht, sie könnte veralten.

#pragma once

#include "CoreMinimal.h"
#include "Debug/SLDebugCommand.h"

class UWorld;

class SLCORE_API FSLDebugRegistry
{
public:
	static constexpr const TCHAR* Prefix = TEXT("sl.");

	/** Alle Befehle und Schalter nach Namen sortiert. World liefert Werte wie die Orte der offenen Karte und kann nullptr sein. */
	static TArray<FSLDebugCommand> Collect(const UWorld* World);

	/** Kategorie aus sl.<Kategorie>.<Aktion>, leer bei jedem anderen Aufbau. */
	static FString ReadCategory(const FString& Name);

	/**
	 * Führt eine Zeile wie „sl.Time.Set 12“ aus, als stünde sie in der Konsole. false, wenn es den Befehl nicht gibt.
	 * OutLines bekommt, was der Befehl dabei ins Log schreibt.
	 */
	static bool Run(UWorld* World, const FString& Line, TArray<FString>& OutLines);
};
