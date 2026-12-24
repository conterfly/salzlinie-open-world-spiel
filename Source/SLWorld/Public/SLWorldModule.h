// Module 009-020: Terrain, Stadt, Vegetation, Wasser und Zerstörung.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/** Einstiegspunkt des Moduls SLWorld. */
class FSLWorldModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** Enthält Spielcode, daher wie ein Spielmodul behandeln. */
	virtual bool IsGameModule() const override { return true; }
};
