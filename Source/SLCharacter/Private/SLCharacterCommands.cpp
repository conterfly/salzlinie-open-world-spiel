// Konsolenbefehle zum Prüfen der Figur.
//
//   sl.Character.Status    Gangart, Tempo, Untergrund, Füße und Ziel der Interaktion ins Log
//   sl.Character.Debug 1   Boden unter jedem Fuß zeichnen, siehe SLFootIKComponent.cpp

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "SLCharacter.h"
#include "SLLog.h"

namespace
{
	void RunStatus(UWorld* World)
	{
		const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		const ASLCharacter* const Character = Player != nullptr ? Cast<ASLCharacter>(Player->GetPawn()) : nullptr;
		if (Character == nullptr)
		{
			UE_LOG(LogSLCharacter, Error, TEXT("Keine laufende Figur. Erst Play druecken und aussteigen"));
			return;
		}
		TArray<FString> Lines;
		Character->AddDebugLines(Lines);
		for (const FString& Line : Lines)
		{
			UE_LOG(LogSLCharacter, Display, TEXT("%s"), *Line);
		}
	}

	const FAutoConsoleCommandWithWorld StatusCommand(
		TEXT("sl.Character.Status"),
		TEXT("Schreibt Gangart, Tempo, Untergrund und Fuesse der Figur ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunStatus));
}

#endif
