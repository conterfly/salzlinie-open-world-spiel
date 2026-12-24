#include "SLEditorModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLEditorModule::StartupModule()
{
	UE_LOG(LogSLEditor, Log, TEXT("Modul SLEditor gestartet"));
}

void FSLEditorModule::ShutdownModule()
{
	UE_LOG(LogSLEditor, Log, TEXT("Modul SLEditor beendet"));
}

IMPLEMENT_MODULE(FSLEditorModule, SLEditor)
