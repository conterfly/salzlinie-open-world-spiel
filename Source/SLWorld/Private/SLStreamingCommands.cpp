// Konsolenbefehle zum Nachladen:
//
//   sl.Streaming.Status           Zellen, Vorhersage und fehlende Zellen rund um die Figur ins Log
//   sl.Streaming.Preload X Y R    Ort in Metern vorladen, R ist der Umkreis in Metern
//
// Das Bild der Zellen zeigt die Engine: wp.Runtime.ToggleDrawRuntimeHash2D

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "SLLog.h"
#include "SLStreamingPredictor.h"
#include "SLStreamingSettings.h"
#include "SLStreamingSubsystem.h"

namespace
{
	/** In diesem Umkreis darf nach Modul 010 keine Zelle fehlen. */
	constexpr double CheckRadiusCm = 40000.0;

	constexpr double DefaultPreloadRadiusM = 300.0;

	/** nullptr mit Hinweis im Log, wenn die Karte nicht nachlädt. */
	USLStreamingSubsystem* FindStreaming(const UWorld* World)
	{
		USLStreamingSubsystem* const Streaming = World != nullptr ? World->GetSubsystem<USLStreamingSubsystem>() : nullptr;
		if (Streaming == nullptr || !Streaming->IsStreaming())
		{
			UE_LOG(LogSLWorld, Warning, TEXT("Hier laedt nichts nach. L_Veyara oeffnen und Play druecken"));
			return nullptr;
		}
		return Streaming;
	}

	void PrintStatus(UWorld* World)
	{
		const USLStreamingSubsystem* const Streaming = FindStreaming(World);
		if (Streaming == nullptr)
		{
			return;
		}
		for (const FSLStreamingGrid& Grid : Streaming->GetSettings().Grids)
		{
			const FSLCellCount Count = Streaming->CountCells(Grid.Name);
			UE_LOG(LogSLWorld, Display, TEXT("%s: %d von %d Zellen geladen"), *Grid.Name.ToString(), Count.Loaded, Count.Total);
		}
		UE_LOG(LogSLWorld, Display, TEXT("Tempo %.0f km/h, %d Orte vorhergesagt, %d Orte vorgeladen, Spiel belegt %.0f MB"),
			Streaming->GetPredictor().GetSpeedKmh(), Streaming->GetPath().Num(), Streaming->GetPreloadCount(),
			static_cast<double>(FPlatformMemory::GetStats().UsedPhysical) / (1024.0 * 1024.0));
		if (const APlayerController* const Player = World->GetFirstPlayerController())
		{
			FVector Location;
			FRotator Rotation;
			Player->GetPlayerViewPoint(Location, Rotation);
			const FSLCellCount Count = Streaming->CountCells(Location, CheckRadiusCm);
			UE_LOG(LogSLWorld, Display, TEXT("Im Umkreis von %.0f m fehlen %d von %d Zellen"), CheckRadiusCm / 100.0, Count.GetMissing(), Count.Total);
		}
	}

	void Preload(const TArray<FString>& Args, UWorld* World)
	{
		USLStreamingSubsystem* const Streaming = FindStreaming(World);
		if (Streaming == nullptr)
		{
			return;
		}
		if (Args.Num() < 2)
		{
			UE_LOG(LogSLWorld, Warning, TEXT("Es fehlen X und Y in Metern, z. B. sl.Streaming.Preload 0 0 300"));
			return;
		}
		const FVector Location(FCString::Atod(*Args[0]) * 100.0, FCString::Atod(*Args[1]) * 100.0, 0.0);
		const double RadiusM = Args.IsValidIndex(2) ? FCString::Atod(*Args[2]) : DefaultPreloadRadiusM;
		Streaming->RequestPreload(Location, static_cast<float>(RadiusM * 100.0));
		UE_LOG(LogSLWorld, Display, TEXT("Vorladen angefordert, jetzt %s"), Streaming->IsReady(Location) ? TEXT("schon fertig") : TEXT("noch nicht fertig"));
	}

	const FAutoConsoleCommandWithWorld StatusCommand(
		TEXT("sl.Streaming.Status"),
		TEXT("Schreibt geladene und fehlende Zellen ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&PrintStatus));

	const FAutoConsoleCommandWithWorldAndArgs PreloadCommand(
		TEXT("sl.Streaming.Preload"),
		TEXT("Laedt einen Ort vor: X Y in Metern, danach der Umkreis in Metern"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Preload));

	const FSLDebugPresets PreloadPresets(TEXT("sl.Streaming.Preload"), { TEXT("0 0 300") });
}

#endif
