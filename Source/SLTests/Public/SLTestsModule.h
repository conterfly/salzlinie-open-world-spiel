// Module 099-100: Tests aller Module, nicht im Shipping-Build.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"
#include "Templates/UniquePtr.h"

class FSLTestConditions;

/** Einstiegspunkt des Moduls SLTests. */
class FSLTestsModule final : public IModuleInterface
{
public:
	FSLTestsModule();
	virtual ~FSLTestsModule() override;

	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** Enthält Spielcode, daher wie ein Spielmodul behandeln. */
	virtual bool IsGameModule() const override { return true; }

private:
	TUniquePtr<FSLTestConditions> Conditions;
};
