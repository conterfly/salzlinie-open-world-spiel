// Module 069-076: Nahkampf, Waffenwerte, Deckung und Treffer.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/** Einstiegspunkt des Moduls SLCombat. */
class FSLCombatModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** Enthält Spielcode, daher wie ein Spielmodul behandeln. */
	virtual bool IsGameModule() const override { return true; }
};
