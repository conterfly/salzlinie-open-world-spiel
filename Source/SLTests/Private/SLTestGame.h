// Kleines Spiel für Tests: Spielinstanz mit allen Subsystemen und eine leere Welt, ohne Karte und ohne PIE.

#pragma once

#include "CoreMinimal.h"

class UGameInstance;
class UWorld;

/** Baut im Konstruktor auf und im Destruktor ab. Die Welt tickt nicht von selbst. */
class FSLTestGame
{
public:
	FSLTestGame();
	~FSLTestGame();

	FSLTestGame(const FSLTestGame&) = delete;
	FSLTestGame& operator=(const FSLTestGame&) = delete;

	UGameInstance* GetGameInstance() const { return GameInstance; }
	UWorld* GetWorld() const { return World; }

private:
	/** Über AddToRoot vor der Speicherbereinigung geschützt. */
	UGameInstance* GameInstance = nullptr;

	/** Gehört dem Weltkontext der Engine, bis der Destruktor sie zerstört. */
	UWorld* World = nullptr;
};
