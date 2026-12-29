// Stellt Laternen an alle Straßen der geöffneten Karte und teilt das Stromnetz in Viertel (Modul 027).
//
// Aufruf im Editor: Tools > Salzlinie > Build Street Lamps oder Konsolenbefehl sl.Light.Build
// Nach jeder Änderung an Straßen oder Häusern wiederholen. Laternen im Ordner Laternen werden ersetzt, von Hand gestellte bleiben.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLLampTool.generated.h"

class UWorld;
class USLNightLightSettings;

UCLASS()
class SLEDITOR_API USLLampTool : public UObject
{
	GENERATED_BODY()

public:
	struct FClasses
	{
		UClass* Led = nullptr;
		UClass* Sodium = nullptr;
	};

	/** Liefert die Zahl der Laternen. false mit Grund, wenn die Karte weder Straßen noch einen Baublock hat. */
	static bool Build(UWorld& World, const FClasses& Classes, const USLNightLightSettings& Settings, int32& OutLampCount, FString& OutProblem);

	/** Mit den Blueprints und Werten aus dem Projekt. */
	static bool BuildFromAssets(UWorld& World, int32& OutLampCount, FString& OutProblem);

	/** Für den Menüpunkt: wirkt auf die geöffnete Karte, das Ergebnis steht im Log. */
	static void RunFromMenu();
};
