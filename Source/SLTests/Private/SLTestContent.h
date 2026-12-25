// Temporärer Inhaltsordner für Tests, die echte Dateien brauchen. Nur im Editor.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

/** Ordner /SLTestContent/ im Verzeichnis Saved. Der Destruktor entfernt Assets und Dateien wieder. */
class FSLTestContent
{
public:
	FSLTestContent();
	~FSLTestContent();

	FSLTestContent(const FSLTestContent&) = delete;
	FSLTestContent& operator=(const FSLTestContent&) = delete;

	/** Ohne Schrägstrich am Ende. */
	static FString GetFolder() { return TEXT("/SLTestContent"); }

	/** Entfernt alle Assets des Ordners aus dem Speicher, die Dateien bleiben. */
	void Unload();

	/** So viele Assets des Ordners liegen gerade im Speicher. */
	int32 CountLoaded() const;

private:
	FString Directory;
};

#endif
