// Leere Welt für Logiktests: Alle Dienste sind Null-Implementierungen, bis der Test eigene anmeldet.
// Tests, die Uhr, Oberflächen oder andere Subsysteme des Spiels brauchen, nehmen stattdessen FSLTestGame.

#pragma once

#include "CoreMinimal.h"
#include "SLTestGame.h"

class USLServices;

class FSLTestWorld
{
public:
	FSLTestWorld();

	UWorld* GetWorld() const { return Game.GetWorld(); }
	USLServices& GetServices() const { return *Services; }

private:
	FSLTestGame Game;

	/** Gehört der Spielinstanz von Game und lebt so lange wie sie. */
	USLServices* Services = nullptr;
};
