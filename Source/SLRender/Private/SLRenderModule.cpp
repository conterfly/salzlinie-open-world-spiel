#include "SLRenderModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLRenderModule::StartupModule()
{
	UE_LOG(LogSLRender, Log, TEXT("Modul SLRender gestartet"));
}

void FSLRenderModule::ShutdownModule()
{
	UE_LOG(LogSLRender, Log, TEXT("Modul SLRender beendet"));
}

IMPLEMENT_MODULE(FSLRenderModule, SLRender)
