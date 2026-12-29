// Editor-Werkzeuge, nur im Editor.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/** Einstiegspunkt des Moduls SLEditor. */
class FSLEditorModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	/** Menü Tools, Abschnitt Salzlinie. */
	void RegisterMenus();
};
