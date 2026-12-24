// Module 092-095: Raumklang, Fahrzeugklang, Radio und Musik.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/** Einstiegspunkt des Moduls SLAudio. */
class FSLAudioModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** Enthält Spielcode, daher wie ein Spielmodul behandeln. */
	virtual bool IsGameModule() const override { return true; }
};
