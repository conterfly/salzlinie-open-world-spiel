#include "SLCombatModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLCombatModule::StartupModule()
{
	UE_LOG(LogSLCombat, Log, TEXT("Modul SLCombat gestartet"));
}

void FSLCombatModule::ShutdownModule()
{
	UE_LOG(LogSLCombat, Log, TEXT("Modul SLCombat beendet"));
}

IMPLEMENT_MODULE(FSLCombatModule, SLCombat)
