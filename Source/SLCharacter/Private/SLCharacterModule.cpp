#include "SLCharacterModule.h"

#include "Modules/ModuleManager.h"
#include "SLCharacterCsv.h"
#include "SLLog.h"

CSV_DEFINE_CATEGORY(SLCharacter, true);

void FSLCharacterModule::StartupModule()
{
	UE_LOG(LogSLCharacter, Log, TEXT("Modul SLCharacter gestartet"));
}

void FSLCharacterModule::ShutdownModule()
{
	UE_LOG(LogSLCharacter, Log, TEXT("Modul SLCharacter beendet"));
}

IMPLEMENT_MODULE(FSLCharacterModule, SLCharacter)
