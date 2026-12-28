// Konsolenbefehl zum Ereignisbus:
//
//   sl.Events.Dump     die letzten 10.000 Ereignisse als CSV nach Saved/SL/Events
//   sl.Events.Show 1   Live-Liste auf dem Bildschirm, steht in SLEventBus.cpp

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "SLEventBus.h"
#include "SLLog.h"

namespace
{
	void DumpEvents(UWorld* World)
	{
		if (USLEventBus* const Bus = USLEventBus::Get(World))
		{
			Bus->GetLog().ExportCsv(FPaths::ProjectSavedDir() / TEXT("SL/Events"));
			return;
		}
		UE_LOG(LogSLCore, Error, TEXT("Kein laufendes Spiel. Zuerst Play druecken"));
	}

	const FAutoConsoleCommandWithWorld DumpEventsCommand(
		TEXT("sl.Events.Dump"),
		TEXT("Schreibt die letzten Ereignisse als CSV nach Saved/SL/Events"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&DumpEvents));
}

#endif
