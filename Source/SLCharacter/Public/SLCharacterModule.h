// Module 031-040: Bewegung, Animation, Aussehen und Figurenwechsel.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/** Einstiegspunkt des Moduls SLCharacter. */
class FSLCharacterModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** Enthält Spielcode, daher wie ein Spielmodul behandeln. */
	virtual bool IsGameModule() const override { return true; }
};
