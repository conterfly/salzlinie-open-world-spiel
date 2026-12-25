// Prüft Designer-Felder von Data Assets anhand ihrer Metadaten. Nur im Editor, im Spiel gibt es keine Metadaten.
//
// meta = (SLRequired)                  Pflichtfeld, darf nicht leer sein
// meta = (ClampMin = "1", ClampMax = "9")  Grenzen, für jede Zahl vorgeschrieben
// meta = (SLDefinitionId = "Region")   FName ist die ID einer Definition aus diesem Bereich
// Die Einheit jeder Zahl steht im Namen: MassKg, TimeSec, StackCount (Master 2.4).

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class FProperty;
class UStruct;

#if WITH_EDITOR

/** Ein Wert in einem Asset, auch tief in Structs und Listen. */
struct FSLFieldView
{
	const FProperty& Property;

	/** Trägt Name und Metadaten. Bei Listen die Liste selbst, sonst gleich Property. */
	const FProperty& Declaration;

	const void* Value;

	/** Für Meldungen, z. B. Steps[2].TimeSec */
	FString Path;
};

struct SLCORE_API FSLDataRules
{
	/** Leere Pflichtfelder, Werte außerhalb der Grenzen, Zahlen ohne Grenzen oder ohne Einheit. */
	static TArray<FString> FindProblems(const UObject& Object);

	/** Besucht alle im Editor änderbaren Felder, die in einem SL-Modul deklariert sind. */
	static void VisitFields(const UObject& Object, TFunctionRef<void(const FSLFieldView&)> Visitor);

	/** true für Klassen und Structs aus den Modulen SLCore, SLWorld usw. */
	static bool IsProjectType(const UStruct* Struct);
};

#endif
