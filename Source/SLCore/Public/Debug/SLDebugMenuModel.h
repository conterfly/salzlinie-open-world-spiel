// Inhalt des Debug-Menüs ohne Oberfläche: Suche, Kategorien und die letzten Befehle.

#pragma once

#include "CoreMinimal.h"
#include "Debug/SLDebugCommand.h"
#include "Templates/SharedPointer.h"

/** Eine Zeile im Menü. */
struct FSLDebugEntry
{
	/** Fertige Konsolenzeile, z. B. sl.Weather.Set Rain. */
	FString Line;

	/** Text der Zeile, z. B. Weather Set Rain. */
	FString Label;

	FString Category;
	FString Help;

	/** Kleingeschrieben und mit Leerzeichen: Darin sucht das Menü. */
	FString SearchText;
};

class SLCORE_API FSLDebugMenuModel
{
public:
	static constexpr int32 MaxRecentCount = 10;

	/** Übernimmt die Befehle. Suche und Kategorie bleiben. */
	void SetCommands(const TArray<FSLDebugCommand>& Commands);

	/**
	 * Mehrere Wörter in beliebiger Reihenfolge, z. B. „rain weather“. Endet die Suche mit einer Zahl, wird sie zum Wert:
	 * „time 21.5“ ergibt sl.Time.Set 21.5. Was mit sl. beginnt, läuft genau so wie getippt.
	 */
	void SetSearch(const FString& NewSearch);

	/** Eine Kategorie weiter oder zurück, am Ende geht es von vorn los. */
	void StepCategory(int32 Direction);

	/** 0 steht für alle. */
	const TArray<FString>& GetCategories() const { return Categories; }
	int32 GetCategoryIndex() const { return CategoryIndex; }

	/** Treffer im Namen stehen vor Treffern im Hilfetext. Ohne Suche stehen die letzten Befehle oben. */
	const TArray<TSharedPtr<FSLDebugEntry>>& GetEntries() const { return Entries; }

	/** Merkt sich den Befehl vorn in der Liste. Sie gilt bis zum Beenden des Programms, auch über mehrere Spiele im Editor. */
	static void AddRecent(const FString& Line);
	static const TArray<FString>& GetRecent();

private:
	void Update();

	/** Zeilen für Befehle, die auf Wörter passen und eine Zahl als Wert bekommen. */
	void AddTypedValue(const TArray<FString>& Words);
	static TSharedPtr<FSLDebugEntry> MakeEntry(const FSLDebugCommand& Command, const FString& Value);

	TArray<FSLDebugCommand> KnownCommands;
	TArray<TSharedPtr<FSLDebugEntry>> AllEntries;
	TArray<TSharedPtr<FSLDebugEntry>> Entries;
	TArray<FString> Categories;
	FString Search;
	int32 CategoryIndex = 0;
};
