#include "SLPlayerController.h"

#include "Camera/PlayerCameraManager.h"
#include "Debug/SLInputRecorder.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "Input/SLInputComponent.h"
#include "Input/SLInputContextStack.h"
#include "Input/SLInputDefaults.h"
#include "Input/SLKeybindSettings.h"
#include "Input/SLKeyboardLayout.h"
#include "InputAction.h"
#include "InputKeyEventArgs.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLCoreCsv.h"
#include "SLLog.h"

void ASLPlayerController::SetupInputComponent()
{
	if (InputComponent == nullptr)
	{
		// Selbst anlegen, damit die Steuerung nicht von den Projekteinstellungen abhängt.
		InputComponent = NewObject<USLInputComponent>(this, TEXT("SLInputComponent"));
		InputComponent->RegisterComponent();
	}
	Super::SetupInputComponent();

	if (ContextStack != nullptr)
	{
		// Die Engine ruft das bei einem Spielerwechsel erneut auf.
		return;
	}

	InputConfig = LoadInputConfig();
	if (!ensureMsgf(InputConfig != nullptr, TEXT("Keine Eingabe-Konfiguration, die Steuerung bleibt ohne Funktion")))
	{
		return;
	}
	Contexts = InputConfig->Contexts;
	for (FSLInputContextEntry& Entry : Contexts)
	{
		Entry.MappingContext = FSLKeyboardLayout::LocalizeContext(Entry.MappingContext, this);
	}

	USLKeybindSettings* const Settings = GetKeybindSettings();
	if (ensureMsgf(Settings != nullptr, TEXT("USLKeybindSettings ist nicht aktiv, siehe Config/DefaultInput.ini")))
	{
		Settings->SetDefaultTuning(InputConfig->DefaultTuning);
		Settings->RegisterContexts(*InputConfig, Contexts);
	}

	ContextStack = NewObject<USLInputContextStack>(this);
	ContextStack->OnChanged.AddUObject(this, &ASLPlayerController::HandleContextsChanged);
	ContextStack->AttachTo(GetInputSubsystem());
	PushInputContext(InputConfig->DefaultContext);

	BindBufferedActions();

	if (UInputDeviceSubsystem* const Devices = UInputDeviceSubsystem::Get())
	{
		Devices->OnInputHardwareDeviceChanged.AddUniqueDynamic(this, &ASLPlayerController::HandleHardwareDeviceChanged);
		UpdateInputDevice();
	}
}

void ASLPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UInputDeviceSubsystem* const Devices = UInputDeviceSubsystem::Get())
	{
		Devices->OnInputHardwareDeviceChanged.RemoveDynamic(this, &ASLPlayerController::HandleHardwareDeviceChanged);
	}
	if (ContextStack != nullptr)
	{
		ContextStack->AttachTo(nullptr);
	}
	Super::EndPlay(EndPlayReason);
}

void ASLPlayerController::PlayerTick(float DeltaTime)
{
	// Kein zusätzlicher Tick: Hier verarbeitet die Engine die Eingaben, das ist die Messung für das Budget.
	SL_TIMING_SCOPE(SLCore, Input, Gameplay);
#if WITH_SL_DEBUG
	if (InputRecorder != nullptr)
	{
		InputRecorder->BeginFrame(*this, DeltaTime);
	}
#endif
	Super::PlayerTick(DeltaTime);
}

void ASLPlayerController::SetInputRecorder(USLInputRecorder* NewRecorder)
{
	InputRecorder = NewRecorder;
}

bool ASLPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
#if WITH_SL_DEBUG
	if (InputRecorder != nullptr && !InputRecorder->HandleInput(Params))
	{
		return true;
	}
#endif
	return Super::InputKey(Params);
}

void ASLPlayerController::SpawnPlayerCameraManager()
{
	if (PlayerCameraManagerClass == nullptr && !CameraManagerClass.IsNull())
	{
		// Klasse aus einem Modul, das schon geladen ist. LoadSynchronous sucht sie nur im Speicher.
		PlayerCameraManagerClass = CameraManagerClass.LoadSynchronous();
		UE_CLOG(PlayerCameraManagerClass == nullptr, LogSLCore, Warning, TEXT("Kameraklasse %s fehlt, es gilt die Kamera der Engine"), *CameraManagerClass.ToString());
	}
	Super::SpawnPlayerCameraManager();
}

void ASLPlayerController::FlushPressedKeys()
{
	Super::FlushPressedKeys();
	InterruptInput();
}

const USLInputConfig* ASLPlayerController::LoadInputConfig()
{
	const USLInputConfig* Config = nullptr;
	if (!InputConfigAsset.IsNull() && FPackageName::DoesPackageExist(InputConfigAsset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: kleine Assets, ohne sie reagiert das Spiel auf keine Taste.
		Config = InputConfigAsset.LoadSynchronous();
	}
	if (Config != nullptr && Config->IsComplete())
	{
		return Config;
	}
	UE_LOG(LogSLCore, Warning, TEXT("DA_InputConfig_Default fehlt oder ist unvollstaendig (%s), es gilt die Standardbelegung aus dem Code"), *InputConfigAsset.ToString());
	return FSLInputDefaults::BuildTransient(this);
}

void ASLPlayerController::BindBufferedActions()
{
	USLInputComponent* const Component = Cast<USLInputComponent>(InputComponent);
	if (!ensureMsgf(Component != nullptr, TEXT("InputComponent ist keine USLInputComponent, der Eingabepuffer bleibt leer")))
	{
		return;
	}
	for (const FGameplayTag& Tag : InputConfig->BufferedActions)
	{
		Component->BindByTag(Tag, ETriggerEvent::Started, this, &ASLPlayerController::HandleBufferedAction);
	}
}

bool ASLPlayerController::PushInputContext(ESLInputContext Context)
{
	const FSLInputContextEntry* const Entry = Contexts.FindByPredicate([Context](const FSLInputContextEntry& Item) { return Item.Context == Context; });
	if (!ensureMsgf(Entry != nullptr && ContextStack != nullptr, TEXT("Eingabekontext %d fehlt in der Konfiguration"), static_cast<int32>(Context)))
	{
		return false;
	}
	return ContextStack->Push(*Entry);
}

bool ASLPlayerController::PopInputContext(ESLInputContext Context)
{
	return ContextStack != nullptr && ContextStack->Pop(Context);
}

bool ASLPlayerController::ConsumeBufferedInput(const FGameplayTag& Tag)
{
	return InputConfig != nullptr && InputBuffer.Consume(Tag, GetInputTime(), InputConfig->BufferTimeSec);
}

USLKeybindSettings* ASLPlayerController::GetKeybindSettings() const
{
	const UEnhancedInputLocalPlayerSubsystem* const Subsystem = GetInputSubsystem();
	return Subsystem != nullptr ? Cast<USLKeybindSettings>(Subsystem->GetUserSettings()) : nullptr;
}

UEnhancedInputLocalPlayerSubsystem* ASLPlayerController::GetInputSubsystem() const
{
	return ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
}

double ASLPlayerController::GetInputTime() const
{
	const UWorld* const World = GetWorld();
	return World != nullptr ? static_cast<double>(World->GetRealTimeSeconds()) : 0.0;
}

void ASLPlayerController::HandleBufferedAction(const FInputActionInstance& Instance)
{
	const FGameplayTag Tag = InputConfig->FindTag(Instance.GetSourceAction());
	if (Tag.IsValid())
	{
		InputBuffer.Press(Tag, GetInputTime());
	}
}

void ASLPlayerController::HandleContextsChanged(bool bBaseChanged)
{
	if (bBaseChanged)
	{
		InterruptInput();
	}
}

void ASLPlayerController::InterruptInput()
{
	InputBuffer.Clear();
	LastInterruptTime = GetInputTime();
	OnInputInterrupted.Broadcast();
}

void ASLPlayerController::UpdateInputDevice()
{
	const ULocalPlayer* const LocalPlayer = GetLocalPlayer();
	const UInputDeviceSubsystem* const Devices = UInputDeviceSubsystem::Get();
	if (LocalPlayer == nullptr || Devices == nullptr)
	{
		return;
	}

	const FHardwareDeviceIdentifier Hardware = Devices->GetMostRecentlyUsedHardwareDevice(LocalPlayer->GetPlatformUserId());
	const ESLInputDevice NewDevice = Hardware.PrimaryDeviceType == EHardwareDevicePrimaryType::Gamepad ? ESLInputDevice::Gamepad : ESLInputDevice::KeyboardMouse;
	if (NewDevice != InputDevice)
	{
		InputDevice = NewDevice;
		OnInputDeviceChanged.Broadcast(NewDevice);
	}
}

void ASLPlayerController::HandleHardwareDeviceChanged(const FPlatformUserId UserId, const FInputDeviceId DeviceId)
{
	const ULocalPlayer* const LocalPlayer = GetLocalPlayer();
	if (LocalPlayer != nullptr && LocalPlayer->GetPlatformUserId() == UserId)
	{
		UpdateInputDevice();
	}
}
