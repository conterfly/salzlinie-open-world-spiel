// Fertige Werte für einen Konsolenbefehl. Das Debug-Menü (F1) zeigt je Wert eine Zeile, z. B. „Weather Set Rain“.
//
// Jedes Modul legt seine Werte neben dem Befehl an, in einer .cpp und innerhalb von #if WITH_SL_DEBUG:
//
//   const FSLDebugPresets WeatherPresets(TEXT("sl.Weather.Set"), { TEXT("Clear"), TEXT("Rain") });
//
// Befehle ohne Werte erscheinen von selbst im Menü, dafür reicht der Name „sl.<Kategorie>.<Aktion>“ und ein Hilfetext.

#pragma once

#include "CoreMinimal.h"

#include <initializer_list>

class UWorld;

class SLCORE_API FSLDebugPresets
{
public:
	/** Für Werte, die erst im laufenden Spiel feststehen, z. B. Orte. World kann nullptr sein. */
	using FReadValues = TArray<FString> (*)(const UWorld* World);

	FSLDebugPresets(const TCHAR* InCommand, std::initializer_list<const TCHAR*> InValues);
	FSLDebugPresets(const TCHAR* InCommand, FReadValues InReadValues);
	~FSLDebugPresets();

	FSLDebugPresets(const FSLDebugPresets&) = delete;
	FSLDebugPresets& operator=(const FSLDebugPresets&) = delete;

	/** Leer, wenn es zum Befehl keine Werte gibt. */
	static TArray<FString> Find(const FString& Command, const UWorld* World);

private:
	FString Command;
	TArray<FString> Values;
	FReadValues ReadValues = nullptr;
};
