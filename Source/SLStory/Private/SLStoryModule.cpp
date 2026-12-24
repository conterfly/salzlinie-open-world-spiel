#include "SLStoryModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLStoryModule::StartupModule()
{
	UE_LOG(LogSLStory, Log, TEXT("Modul SLStory gestartet"));
}

void FSLStoryModule::ShutdownModule()
{
	UE_LOG(LogSLStory, Log, TEXT("Modul SLStory beendet"));
}

IMPLEMENT_MODULE(FSLStoryModule, SLStory)
