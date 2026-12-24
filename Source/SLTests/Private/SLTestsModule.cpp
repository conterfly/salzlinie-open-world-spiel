#include "SLTestsModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLTestsModule::StartupModule()
{
	UE_LOG(LogSLTests, Log, TEXT("Modul SLTests gestartet"));
}

void FSLTestsModule::ShutdownModule()
{
	UE_LOG(LogSLTests, Log, TEXT("Modul SLTests beendet"));
}

IMPLEMENT_MODULE(FSLTestsModule, SLTests)
