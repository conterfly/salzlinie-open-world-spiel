#include "SLVehicleModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"

void FSLVehicleModule::StartupModule()
{
	UE_LOG(LogSLVehicle, Log, TEXT("Modul SLVehicle gestartet"));
}

void FSLVehicleModule::ShutdownModule()
{
	UE_LOG(LogSLVehicle, Log, TEXT("Modul SLVehicle beendet"));
}

IMPLEMENT_MODULE(FSLVehicleModule, SLVehicle)
