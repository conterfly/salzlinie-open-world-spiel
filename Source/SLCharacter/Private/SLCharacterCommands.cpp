// Konsolenbefehle zum Prüfen der Figur.
//
//   sl.Character.Status         Gangart, Tempo, Aufnahme, Untergrund, Füße und Ziel der Interaktion ins Log
//   sl.Character.Style Drunk    Gangart der eigenen Figur wechseln. Ohne Namen stehen alle im Log
//   sl.Character.Motion 0       ohne Aufnahmen laufen, zum Vergleich, siehe SLMotionComponent.cpp
//   sl.Character.Debug 1        Boden unter jedem Fuß zeichnen, siehe SLFootIKComponent.cpp

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "SLCharacter.h"
#include "SLLocomotionStyleDef.h"
#include "SLLog.h"
#include "SLMotionChooser.h"
#include "SLMotionComponent.h"

namespace
{
	/** nullptr mit Log-Fehler, wenn der Spieler gerade keine Figur steuert. */
	const ASLCharacter* FindPlayerCharacter(const UWorld* World)
	{
		const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		const ASLCharacter* const Character = Player != nullptr ? Cast<ASLCharacter>(Player->GetPawn()) : nullptr;
		if (Character == nullptr)
		{
			UE_LOG(LogSLCharacter, Error, TEXT("Keine laufende Figur. Erst Play druecken und aussteigen"));
		}
		return Character;
	}

	void RunStatus(UWorld* World)
	{
		const ASLCharacter* const Character = FindPlayerCharacter(World);
		if (Character == nullptr)
		{
			return;
		}
		TArray<FString> Lines;
		Character->AddDebugLines(Lines);
		for (const FString& Line : Lines)
		{
			UE_LOG(LogSLCharacter, Display, TEXT("%s"), *Line);
		}
	}

	void RunStyle(const TArray<FString>& Args, UWorld* World)
	{
		const ASLCharacter* const Character = FindPlayerCharacter(World);
		if (Character == nullptr)
		{
			return;
		}
		USLMotionComponent& Motion = *Character->GetMotion();
		if (Motion.GetMotion() == nullptr)
		{
			UE_LOG(LogSLCharacter, Error, TEXT("Noch keine Aufnahmen geladen. Fehlt CHT_Locomotion, legt Tools/CreateAssets.ps1 es an"));
			return;
		}
		if (Args.Num() == 1)
		{
			// Falsche Namen meldet SetStyle.
			Motion.SetStyle(FName(*Args[0]));
			return;
		}
		if (Args.Num() > 1)
		{
			UE_LOG(LogSLCharacter, Warning, TEXT("Aufruf: sl.Character.Style <Name>, z. B. sl.Character.Style Drunk"));
			return;
		}
		for (const USLLocomotionStyleDef* const Style : Motion.GetMotion()->Styles)
		{
			UE_LOG(LogSLCharacter, Display, TEXT("%s%s"), *Style->Id.ToString(), Style == Motion.GetStyle() ? TEXT("  <- jetzt") : TEXT(""));
		}
	}

	const FAutoConsoleCommandWithWorldAndArgs StyleCommand(
		TEXT("sl.Character.Style"),
		TEXT("Wechselt die Gangart der Figur, z. B. sl.Character.Style Drunk. Ohne Namen stehen alle im Log"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunStyle));

	const FAutoConsoleCommandWithWorld StatusCommand(
		TEXT("sl.Character.Status"),
		TEXT("Schreibt Gangart, Tempo, Untergrund und Fuesse der Figur ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunStatus));
}

#endif
