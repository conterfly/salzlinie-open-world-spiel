#include "SLWorldModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLWorldModule::StartupModule()
{
	UE_LOG(LogSLWorld, Log, TEXT("Modul SLWorld gestartet"));
}

void FSLWorldModule::ShutdownModule()
{
	UE_LOG(LogSLWorld, Log, TEXT("Modul SLWorld beendet"));
}

IMPLEMENT_MODULE(FSLWorldModule, SLWorld)
