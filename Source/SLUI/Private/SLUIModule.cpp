#include "SLUIModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLUIModule::StartupModule()
{
	UE_LOG(LogSLUI, Log, TEXT("Modul SLUI gestartet"));
}

void FSLUIModule::ShutdownModule()
{
	UE_LOG(LogSLUI, Log, TEXT("Modul SLUI beendet"));
}

IMPLEMENT_MODULE(FSLUIModule, SLUI)
