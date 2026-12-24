#include "SLLawModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLLawModule::StartupModule()
{
	UE_LOG(LogSLLaw, Log, TEXT("Modul SLLaw gestartet"));
}

void FSLLawModule::ShutdownModule()
{
	UE_LOG(LogSLLaw, Log, TEXT("Modul SLLaw beendet"));
}

IMPLEMENT_MODULE(FSLLawModule, SLLaw)
