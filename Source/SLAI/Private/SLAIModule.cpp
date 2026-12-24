#include "SLAIModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLAIModule::StartupModule()
{
	UE_LOG(LogSLAI, Log, TEXT("Modul SLAI gestartet"));
}

void FSLAIModule::ShutdownModule()
{
	UE_LOG(LogSLAI, Log, TEXT("Modul SLAI beendet"));
}

IMPLEMENT_MODULE(FSLAIModule, SLAI)
