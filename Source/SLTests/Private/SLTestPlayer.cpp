#include "SLTestPlayer.h"

#include "Engine/Engine.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerInput.h"
#include "GameplayTagContainer.h"
#include "Input/SLInputComponent.h"
#include "Input/SLInputConfig.h"
#include "Input/SLKeybindSettings.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "SLPlayerController.h"

namespace
{
	/** Glatte 10 ms, damit sich 140, 200 und 300 ms genau treffen lassen. */
	constexpr float FrameTime = 0.01f;
}

FSLTestPlayer::FSLTestPlayer()
	: OwnGame(MakeUnique<FSLTestGame>())
	, Game(*OwnGame)
{
	// Ohne diesen Aufruf bleiben neue Akteure der leeren Testwelt uninitialisiert.
	Game.GetWorld()->InitializeActorsForPlay(FURL());
	Join();
}

FSLTestPlayer::FSLTestPlayer(FSLTestGame& ExistingGame)
	: Game(ExistingGame)
{
	Join();
}

void FSLTestPlayer::Join()
{
	// Nicht über CreateLocalPlayer, das verlangt ein Spielfenster.
	LocalPlayer.Reset(NewObject<ULocalPlayer>(GEngine));
	LocalPlayer->PlayerAdded(nullptr, FPlatformUserId::CreateFromInternalId(0));

	Controller = Game.GetWorld()->SpawnActor<ASLPlayerController>();
	Controller->SetPlayer(LocalPlayer.Get());

	if (USLKeybindSettings* const Settings = Controller->GetKeybindSettings())
	{
		// Nur im Speicher, SaveChanges wird nie aufgerufen.
		Settings->ResetAllBindings();
		Settings->ResetTuning();
	}
	ApplyContexts();
	Step();
}

FSLTestPlayer::~FSLTestPlayer()
{
	Controller->Destroy();
	LocalPlayer->PlayerRemoved();
}

bool FSLTestPlayer::IsReady() const
{
	return Controller->PlayerInput != nullptr && GetInput() != nullptr && Controller->GetInputConfig() != nullptr
		&& Controller->GetContextStack() != nullptr && Controller->GetKeybindSettings() != nullptr;
}

USLInputComponent* FSLTestPlayer::GetInput() const
{
	return Cast<USLInputComponent>(Controller->InputComponent);
}

void FSLTestPlayer::Press(const FKey& Key)
{
	SendKey(Key, true);
}

void FSLTestPlayer::Release(const FKey& Key)
{
	SendKey(Key, false);
}

void FSLTestPlayer::InjectAxis(const FGameplayTag& Tag, const FVector2D& Axis)
{
	if (UEnhancedInputLocalPlayerSubsystem* const Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
	{
		Subsystem->InjectInputForAction(Controller->GetInputConfig()->FindAction(Tag), FInputActionValue(Axis), {}, {});
	}
}

void FSLTestPlayer::SendKey(const FKey& Key, bool bDown)
{
	// [PRÜFEN] Parameter von CreateSimulated in 5.9
	Controller->InputKey(FInputKeyEventArgs::CreateSimulated(Key, bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f));
}

void FSLTestPlayer::Step(float Seconds)
{
	const int32 Frames = FMath::Max(1, FMath::RoundToInt32(Seconds / FrameTime));
	for (int32 Frame = 0; Frame < Frames; ++Frame)
	{
		StepFrame(FrameTime);
	}
}

void FSLTestPlayer::StepFrame(float FrameSec)
{
	// Wie im Spiel: Die Figur liegt unter der Steuerung und bekommt ihre Tasten danach.
	TArray<UInputComponent*> InputStack;
	const APawn* const Pawn = Controller->GetPawn();
	if (Pawn != nullptr && Pawn->InputComponent != nullptr)
	{
		InputStack.Add(Pawn->InputComponent);
	}
	InputStack.Add(Controller->InputComponent);
	if (OwnGame.IsValid())
	{
		Game.GetWorld()->RealTimeSeconds += FrameSec;
	}
	Controller->PlayerInput->Tick(FrameSec);
	Controller->PlayerInput->ProcessInputStack(InputStack, FrameSec, /*bGamePaused*/ false);
}

void FSLTestPlayer::ApplyContexts()
{
	if (UEnhancedInputLocalPlayerSubsystem* const Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
	{
		FModifyContextOptions Options;
		Options.bIgnoreAllPressedKeysUntilRelease = true;
		Options.bForceImmediately = true;
		Subsystem->RequestRebuildControlMappings(Options);
	}
}
