#include "SLVehicleModule.h"

#include "Modules/ModuleManager.h"
#include "SLLog.h"
#include "SLVehicleCsv.h"

CSV_DEFINE_CATEGORY(SLVehicle, true);

void FSLVehicleModule::StartupModule()
{
	UE_LOG(LogSLVehicle, Log, TEXT("Modul SLVehicle gestartet"));
}

void FSLVehicleModule::ShutdownModule()
{
	UE_LOG(LogSLVehicle, Log, TEXT("Modul SLVehicle beendet"));
}

IMPLEMENT_MODULE(FSLVehicleModule, SLVehicle)
