#include "SLEconomyModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLEconomyModule::StartupModule()
{
	UE_LOG(LogSLEconomy, Log, TEXT("Modul SLEconomy gestartet"));
}

void FSLEconomyModule::ShutdownModule()
{
	UE_LOG(LogSLEconomy, Log, TEXT("Modul SLEconomy beendet"));
}

IMPLEMENT_MODULE(FSLEconomyModule, SLEconomy)
