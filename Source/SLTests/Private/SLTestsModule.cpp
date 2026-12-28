#include "SLTestsModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"
#include "SLTestConditions.h"

FSLTestsModule::FSLTestsModule() = default;
FSLTestsModule::~FSLTestsModule() = default;

void FSLTestsModule::StartupModule()
{
	Conditions = MakeUnique<FSLTestConditions>();
	Conditions->Register();
	UE_LOG(LogSLTests, Log, TEXT("Modul SLTests gestartet"));
}

void FSLTestsModule::ShutdownModule()
{
	Conditions->Unregister();
	Conditions.Reset();
	UE_LOG(LogSLTests, Log, TEXT("Modul SLTests beendet"));
}

IMPLEMENT_MODULE(FSLTestsModule, SLTests)
