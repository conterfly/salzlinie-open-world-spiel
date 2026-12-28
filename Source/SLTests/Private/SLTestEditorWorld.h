// Leere Karte wie im Editor, für Tests von Werkzeugen, die nur dort arbeiten. Wird nie gespeichert.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

class UWorld;

class FSLTestEditorWorld
{
public:
	FSLTestEditorWorld();
	~FSLTestEditorWorld();

	FSLTestEditorWorld(const FSLTestEditorWorld&) = delete;
	FSLTestEditorWorld& operator=(const FSLTestEditorWorld&) = delete;

	UWorld& GetWorld() const { return *World; }

private:
	/** Ist vor der Speicherbereinigung geschützt, bis der Destruktor sie zerstört. */
	UWorld* World = nullptr;
};

#endif
