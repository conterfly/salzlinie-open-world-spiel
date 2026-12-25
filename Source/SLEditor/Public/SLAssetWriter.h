// Legt Data Assets an und speichert sie. Gemeinsam für Asset-Erzeuger und CSV-Import.

#pragma once

#include "CoreMinimal.h"

struct SLEDITOR_API FSLAssetWriter
{
	/** true, wenn das Paket auf der Platte oder schon im Speicher liegt. */
	static bool Exists(const FString& PackageName);

	/** nullptr mit Log-Fehler, wenn das Asset fehlt oder eine andere Klasse hat. */
	static UObject* Load(const FString& PackageName, UClass* Class);

	/** Neues Asset, noch nicht gespeichert. Der Name ist der letzte Teil des Paketnamens. */
	static UObject* Create(const FString& PackageName, UClass* Class);

	/** Neuer Blueprint mit dieser Elternklasse, fertig übersetzt und noch nicht gespeichert. nullptr mit Log-Fehler, wenn das nicht geht. */
	static UObject* CreateBlueprint(const FString& PackageName, UClass* ParentClass);

	/** false mit Log-Fehler, z. B. bei schreibgeschützter Datei. */
	static bool Save(UObject& Asset);
};
