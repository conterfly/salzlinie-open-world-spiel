#include "SLCoreModule.h"

#include "Debug/SLGameplayDebuggerCategory.h"
#include "Modules/ModuleManager.h"
#include "SLCoreCsv.h"
#include "SLLog.h"

CSV_DEFINE_CATEGORY(SLCore, true);

void FSLCoreModule::StartupModule()
{
#if WITH_SL_DEBUG && WITH_GAMEPLAY_DEBUGGER
	FSLGameplayDebuggerCategory_SL::Register();
#endif
	UE_LOG(LogSLCore, Log, TEXT("Modul SLCore gestartet"));
}

void FSLCoreModule::ShutdownModule()
{
#if WITH_SL_DEBUG && WITH_GAMEPLAY_DEBUGGER
	FSLGameplayDebuggerCategory_SL::Unregister();
#endif
	UE_LOG(LogSLCore, Log, TEXT("Modul SLCore beendet"));
}

// Das Projekt braucht genau ein primäres Spielmodul. SLCore ist von allen anderen unabhängig.
IMPLEMENT_PRIMARY_GAME_MODULE(FSLCoreModule, SLCore, "Salzlinie");
