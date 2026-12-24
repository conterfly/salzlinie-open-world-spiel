#include "SLCoreModule.h"

#include "Modules/ModuleManager.h"
#include "SLCoreCsv.h"
#include "SLLog.h"

CSV_DEFINE_CATEGORY(SLCore, true);

void FSLCoreModule::StartupModule()
{
	UE_LOG(LogSLCore, Log, TEXT("Modul SLCore gestartet"));
}

void FSLCoreModule::ShutdownModule()
{
	UE_LOG(LogSLCore, Log, TEXT("Modul SLCore beendet"));
}

// Das Projekt braucht genau ein primäres Spielmodul. SLCore ist von allen anderen unabhängig.
IMPLEMENT_PRIMARY_GAME_MODULE(FSLCoreModule, SLCore, "Salzlinie");
