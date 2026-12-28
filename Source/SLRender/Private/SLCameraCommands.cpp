// Konsolenbefehle zum Ausprobieren der Kamera, solange Figur und Auto fehlen.
//
//   sl.Camera.Push SL.Camera.Aim 0.4   Modus auf den Stapel legen
//   sl.Camera.Pop SL.Camera.Aim        Modus wieder wegnehmen
//   sl.Camera.TestShake 0.5            Erschütterung
//   sl.Camera.Status                   Modus, Abstand und Sichtfeld ins Log
//   sl.Camera.Debug 1                  Kollisionskugel und Strahlen zeichnen, siehe SLCameraCollision.cpp

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CString.h"
#include "SLLog.h"
#include "SLPlayerCameraManager.h"

namespace
{
	/** nullptr mit Log-Fehler, wenn kein Spiel läuft. */
	ASLPlayerCameraManager* FindCamera(const UWorld* World)
	{
		const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		ASLPlayerCameraManager* const Camera = Player != nullptr ? Cast<ASLPlayerCameraManager>(Player->PlayerCameraManager) : nullptr;
		UE_CLOG(Camera == nullptr, LogSLRender, Error, TEXT("Kein laufendes Spiel mit ASLPlayerCameraManager. Erst Play druecken"));
		return Camera;
	}

	/** Ungültiger Tag mit Log-Warnung bei falscher Schreibweise. */
	FGameplayTag ReadMode(const TArray<FString>& Args)
	{
		const FGameplayTag Mode = Args.IsEmpty() ? FGameplayTag() : FGameplayTag::RequestGameplayTag(FName(*Args[0].Left(NAME_SIZE - 1)), /*ErrorIfNotFound*/ false);
		UE_CLOG(!Mode.IsValid(), LogSLRender, Warning, TEXT("Moeglich sind SL.Camera.OnFoot, .Vehicle, .Aim, .Interior und .Cinematic"));
		return Mode;
	}

	void RunPush(const TArray<FString>& Args, UWorld* World)
	{
		constexpr float DefaultBlendSec = 0.4f;
		ASLPlayerCameraManager* const Camera = FindCamera(World);
		const FGameplayTag Mode = ReadMode(Args);
		if (Camera != nullptr && Mode.IsValid())
		{
			Camera->PushMode(Mode, Args.Num() > 1 ? FCString::Atof(*Args[1]) : DefaultBlendSec);
		}
	}

	void RunPop(const TArray<FString>& Args, UWorld* World)
	{
		ASLPlayerCameraManager* const Camera = FindCamera(World);
		const FGameplayTag Mode = ReadMode(Args);
		if (Camera != nullptr && Mode.IsValid())
		{
			Camera->PopMode(Mode);
		}
	}

	void RunTestShake(const TArray<FString>& Args, UWorld* World)
	{
		if (ASLPlayerCameraManager* const Camera = FindCamera(World))
		{
			Camera->PlayShake(Args.IsEmpty() ? 1.0f : FCString::Atof(*Args[0]));
		}
	}

	void RunStatus(UWorld* World)
	{
		if (const ASLPlayerCameraManager* const Camera = FindCamera(World))
		{
			const FSLCameraView& View = Camera->GetView();
			UE_LOG(LogSLRender, Display, TEXT("%s | Uebergang %.0f %% | %.0f cm zur Figur, Waende lassen %.0f %% des Abstands | Sichtfeld %.1f Grad | %s"),
				*Camera->GetMode().ToString(), Camera->GetBlendWeight01() * 100.0, View.FocusDistanceCm, Camera->GetDistanceShare01() * 100.0, View.FovDeg, *View.Rotation.ToCompactString());
		}
	}

	const FSLDebugPresets PushPresets(TEXT("sl.Camera.Push"), { TEXT("SL.Camera.Aim"), TEXT("SL.Camera.Interior"), TEXT("SL.Camera.Cinematic") });
	const FSLDebugPresets PopPresets(TEXT("sl.Camera.Pop"), { TEXT("SL.Camera.Aim"), TEXT("SL.Camera.Interior"), TEXT("SL.Camera.Cinematic") });
	const FSLDebugPresets TestShakePresets(TEXT("sl.Camera.TestShake"), { TEXT("0.5"), TEXT("1") });

	const FAutoConsoleCommandWithWorldAndArgs PushCommand(
		TEXT("sl.Camera.Push"),
		TEXT("Legt einen Kameramodus auf den Stapel, z. B. sl.Camera.Push SL.Camera.Aim 0.4"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPush));

	const FAutoConsoleCommandWithWorldAndArgs PopCommand(
		TEXT("sl.Camera.Pop"),
		TEXT("Nimmt einen Kameramodus vom Stapel, z. B. sl.Camera.Pop SL.Camera.Aim"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPop));

	const FAutoConsoleCommandWithWorldAndArgs TestShakeCommand(
		TEXT("sl.Camera.TestShake"),
		TEXT("Erschuettert die Kamera mit Staerke 0 bis 1, z. B. sl.Camera.TestShake 0.5"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunTestShake));

	const FAutoConsoleCommandWithWorld CameraStatusCommand(
		TEXT("sl.Camera.Status"),
		TEXT("Schreibt Modus, Abstand und Sichtfeld der Kamera ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunStatus));
}

#endif
