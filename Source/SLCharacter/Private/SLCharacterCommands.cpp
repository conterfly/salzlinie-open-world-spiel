// Konsolenbefehle zum Prüfen der Figur.
//
//   sl.Character.Status    Gangart, Tempo, Untergrund, Füße und Ziel der Interaktion ins Log
//   sl.Character.Debug 1   Boden unter jedem Fuß zeichnen, siehe SLFootIKComponent.cpp

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "SLCharacter.h"
#include "SLCharacterMovement.h"
#include "SLFootIKComponent.h"
#include "SLInteractionComponent.h"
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
		const USLCharacterMovement& Movement = *Character->GetSLMovement();
		const FSLFootPlacement& Feet = Character->GetFootIK()->GetPlacement();
		UE_LOG(LogSLCharacter, Display, TEXT("%s | %s mit %.2f m/s | %s, %.0f %% nass | Becken %.1f cm, Boden links %.1f cm, rechts %.1f cm | Ziel %s"),
			*Movement.GetMovementName(), *UEnum::GetValueAsString(Movement.GetGait()), Movement.Velocity.Size2D() / 100.0,
			*Movement.GetSurface().Type.ToString(), Movement.GetSurface().WetnessPct,
			Feet.PelvisCm, Feet.GroundCm[0], Feet.GroundCm[1], *GetNameSafe(Character->GetInteraction()->GetTarget()));
	}

	const FAutoConsoleCommandWithWorld StatusCommand(
		TEXT("sl.Character.Status"),
		TEXT("Schreibt Gangart, Tempo, Untergrund und Fuesse der Figur ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunStatus));
}

#endif
