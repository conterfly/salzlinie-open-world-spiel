// Module 021-030: Licht, Himmel, Wetterbild, Materialien, Kamera und Grafikoptionen.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/** Einstiegspunkt des Moduls SLRender. */
class FSLRenderModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** Enthält Spielcode, daher wie ein Spielmodul behandeln. */
	virtual bool IsGameModule() const override { return true; }
};
