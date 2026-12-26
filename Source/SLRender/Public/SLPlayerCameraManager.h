// Kamera des Spielers: Modus-Stapel, Übergänge, Kollision, Blickeingabe und Bildeffekte.
// Eingetragen in DefaultGame.ini unter CameraManagerClass von ASLPlayerController.

#pragma once

#include "Camera/PlayerCameraManager.h"
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Interfaces/SLCameraDirector.h"
#include "SLCameraBlend.h"
#include "SLCameraCollision.h"
#include "SLCameraMode.h"
#include "SLCameraStack.h"
#include "SLCameraView.h"
#include "SLEventHandle.h"
#include "UObject/SoftObjectPtr.h"

#include "SLPlayerCameraManager.generated.h"

class UCurveFloat;
class USLCameraSettings;
class USLCameraShake;
class USLInputComponent;
struct FInputActionValue;
struct FInstancedStruct;

/**
 * Folgt jeder Figur, die View Target ist. Filmkameras (ACameraActor) steuern sich selbst, der Wechsel zu ihnen
 * läuft über SetViewTargetWithBlend der Engine, die Bildeffekte gelten auch dort.
 *
 * Reihenfolge im Bild: Eingabe dreht die Blickrichtung (ProcessViewRotation), dann bewegen sich alle Figuren und
 * Fahrzeuge, danach rechnet die Kamera in TG_PostUpdateWork.
 */
UCLASS(Config = Game)
class SLRENDER_API ASLPlayerCameraManager : public APlayerCameraManager, public ISLCameraDirector
{
	GENERATED_BODY()

public:
	ASLPlayerCameraManager();

	virtual void InitializeFor(APlayerController* PC) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void UpdateCamera(float DeltaTime) override;
	virtual void DoUpdateCamera(float DeltaTime) override;
	virtual void ProcessViewRotation(float DeltaTime, FRotator& OutViewRotation, FRotator& OutDeltaRot) override;
	virtual void ApplyCameraModifiers(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	/** BlendSec wird auf 0,25 bis 0,60 s begrenzt. 0 ist ein harter Schnitt. */
	virtual void PushMode(FGameplayTag Mode, float BlendSec) override;
	virtual void PopMode(FGameplayTag Mode) override;

	/** Strength01 von 0 bis 1. Läuft schon ein stärkerer Stoß, bleibt er. */
	void PlayShake(float Strength01);

	/** Das nächste Bild beginnt ohne Übergang und ohne Nachlauf. Sprünge über 20 m erkennt die Kamera selbst. */
	void CutNextFrame() { bCutNextFrame = true; }

	/** Bild ohne Erschütterung. Gilt nur, solange die Kamera einer Figur folgt. */
	const FSLCameraView& GetView() const { return View; }

	FGameplayTag GetMode() const { return ActiveTag; }

	/** 0 direkt nach einem Moduswechsel, 1 am Ziel. */
	double GetBlendWeight01() const { return Blend.GetWeight01(); }

	/** Anteil des gewünschten Abstands, den die Wände gerade erlauben. */
	double GetDistanceShare01() const { return Collision.GetDistanceShare01(); }

	/** Asset aus DefaultGame.ini oder die Standardwerte der Klasse mit einer Warnung im Log. */
	static const USLCameraSettings& LoadSettings();

protected:
	virtual void UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime) override;

private:
	/** true für Figuren und Fahrzeuge, false für Filmkameras und den Controller selbst. */
	bool IsFollowable(const AActor* Actor) const;

	/** Rechnet View für dieses Bild. */
	void UpdateView(const AActor& Actor, double DeltaTime);

	/** Wechselt den Modus, wenn der Stapel es verlangt, und liefert seine Lage. bOutCut: harter Schnitt in diesem Bild. */
	FSLCameraPose UpdateMode(double DeltaTime, const FSLCameraTarget& Target, bool bNewActor, bool& bOutCut);

	FSLCameraTarget ReadTarget(const AActor& Actor) const;
	FSLCameraPose ComputePose(double DeltaTime, const FSLCameraTarget& Target);

	/** Macht den Modus mit diesem Tag zum aktiven. */
	void ActivateMode(const FGameplayTag& Tag);

	bool IsFree() const { return ActiveMode->Values.Motion == ESLCameraMotion::Free; }

	/** Der Controller legt seine Eingabekomponente erst nach der Kamera an, deshalb wird vor jedem Bild nachgesehen. */
	void BindLook();
	void HandleLook(const FInputActionValue& Value);

	void HandleCharacterSwitched(FGameplayTag Tag, const FInstancedStruct& Payload);
	void HandleVehicleEntered(FGameplayTag Tag, const FInstancedStruct& Payload);
	void HandleVehicleExited(FGameplayTag Tag, const FInstancedStruct& Payload);

	UPROPERTY(Config)
	TSoftObjectPtr<USLCameraSettings> SettingsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLCameraSettings> Settings = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<const USLCameraMode> ActiveMode = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> NightCurve = nullptr;

	FGameplayTag ActiveTag;
	FSLCameraStack Stack;
	FSLCameraModeState ModeState;
	FSLCameraBlend Blend;
	FSLCameraCollision Collision;

	/** Lage mit Übergang, noch ohne Kollision. */
	FSLCameraPose ShownPose;

	FSLCameraView View;

	TWeakObjectPtr<const AActor> FollowedActor;

	/** Mitte der verfolgten Figur in ihren eigenen Koordinaten. */
	FVector LocalCenter = FVector::ZeroVector;

	/** Figur im letzten Bild. */
	FSLCameraTarget LastTarget;

	TWeakObjectPtr<USLInputComponent> LookInput;

	/** Zähler der Maus seit dem letzten Bild. */
	FVector2D MouseLook = FVector2D::ZeroVector;

	/** Ausschlag des Sticks, -1 bis 1. */
	FVector2D StickLook = FVector2D::ZeroVector;

	double LookIdleSec = 0.0;

	TWeakObjectPtr<USLCameraShake> Shake;

	FSLEventHandle CharacterSwitchedHandle;
	FSLEventHandle VehicleEnteredHandle;
	FSLEventHandle VehicleExitedHandle;

	/** Von der Engine verlangt, wird im Tick erledigt. */
	TOptional<float> PendingDeltaTime;

	bool bCutNextFrame = true;

	/** View ist für dieses Bild schon gerechnet. */
	bool bViewReady = false;
};
