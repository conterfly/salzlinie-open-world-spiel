#include "SLAudioModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLAudioModule::StartupModule()
{
	UE_LOG(LogSLAudio, Log, TEXT("Modul SLAudio gestartet"));
}

void FSLAudioModule::ShutdownModule()
{
	UE_LOG(LogSLAudio, Log, TEXT("Modul SLAudio beendet"));
}

IMPLEMENT_MODULE(FSLAudioModule, SLAudio)
