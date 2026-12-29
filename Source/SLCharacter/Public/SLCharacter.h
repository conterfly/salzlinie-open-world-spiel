// Spielfigur zu Fuß. Bindet die Eingaben aus Modul 003 und die Kamera aus Modul 029.
// Ohne Skelett läuft eine Gliederpuppe, damit die Bewegung schon vor dem ersten MetaHuman prüfbar ist.

#pragma once

#include "CoreMinimal.h"
#include "Debug/SLDebugInfo.h"
#include "GameFramework/Character.h"
#include "Interfaces/SLPosable.h"
#include "SLBodyPose.h"
#include "SLMovementTypes.h"
#include "UObject/SoftObjectPtr.h"

#include "SLCharacter.generated.h"

class ASLPlayerController;
class USLCharacterMovement;
class USLFootIKComponent;
class USLInteractionComponent;
class USLMotionComponent;
class USLMovementSettings;
class USLPlaceholderBody;
class USLTrajectoryComponent;
struct FInputActionValue;

UCLASS(Config = Game)
class SLCHARACTER_API ASLCharacter : public ACharacter, public ISLPosable, public ISLDebugInfo
{
	GENERATED_BODY()

public:
	explicit ASLCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void PawnClientRestart() override;
	virtual void UnPossessed() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Landed(const FHitResult& Hit) override;

	virtual void SetBodyPose(const FSLBodyPose& Pose) override;
	virtual void ClearBodyPose() override;
	virtual FVector GetHandLocation(int32 Side) const override;
	virtual FVector GetHipsLocation() const override;

	/** Gangart, Tempo, Untergrund, Füße und Ziel der Interaktion. */
	virtual void AddDebugLines(TArray<FString>& OutLines) const override;

	/** Vorgegebene Haltung, vom Ort der Figur aus gerechnet. nullptr, solange sie sich normal bewegt. Für das Skelett. */
	const FSLBodyPose* GetLocalPose() const { return bPosed ? &LocalPose : nullptr; }

	/** Aus SettingsAsset. Fehlt das Asset, gelten die Standardwerte aus dem Code. */
	const USLMovementSettings& GetSettings() const { return *Settings; }

	USLCharacterMovement* GetSLMovement() const;
	USLFootIKComponent* GetFootIK() const { return FootIK; }

	/** Gangart und Aufnahmen, z. B. SetStyle(TEXT("Injured")). */
	USLMotionComponent* GetMotion() const { return Motion; }
	USLInteractionComponent* GetInteraction() const { return Interaction; }
	USLPlaceholderBody* GetPlaceholderBody() const { return PlaceholderBody; }

private:
	void LoadSettings();

	void HandleMove(const FInputActionValue& Value);
	void HandleMoveEnd();
	void HandleSprintStart();
	void HandleSprintEnd();
	void HandleJump();
	void HandleInteract();

	/** Fokus verloren oder Grundkontext gewechselt */
	void HandleInputInterrupted();

	void UpdateGait();

	/** Blendet den Körper für den eigenen Spieler aus, wenn die Kamera in ihm steckt. */
	void SetBodyHidden(bool bHide);

	/** Spieler am eigenen Rechner, sonst nullptr. */
	ASLPlayerController* GetLocalPlayer() const;

	/** Aus DefaultGame.ini. Ein Blueprint darf eigene Werte eintragen, z. B. für eine schnellere Figur. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "SL|Movement")
	TSoftObjectPtr<USLMovementSettings> SettingsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLMovementSettings> Settings;

	UPROPERTY(VisibleAnywhere, Category = "SL|Feet")
	TObjectPtr<USLFootIKComponent> FootIK;

	UPROPERTY(VisibleAnywhere, Category = "SL|Motion")
	TObjectPtr<USLTrajectoryComponent> Trajectory;

	UPROPERTY(VisibleAnywhere, Category = "SL|Motion")
	TObjectPtr<USLMotionComponent> Motion;

	UPROPERTY(VisibleAnywhere, Category = "SL|Interaction")
	TObjectPtr<USLInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, Category = "SL|Body")
	TObjectPtr<USLPlaceholderBody> PlaceholderBody;

	/** Vom Ort der Figur aus, damit sie auch in einem schnellen Auto stimmt, wenn das Skelett erst im nächsten Bild rechnet. */
	FSLBodyPose LocalPose;
	bool bPosed = false;

	/** Ausschlag des Sticks, 0 bis 1. Tasten geben immer 1. */
	double Stick01 = 0.0;

	bool bWantsSprint = false;
	bool bBodyHidden = false;

	/** Damit beim Verlassen der Figur nur weggenommen wird, was sie selbst aufgelegt hat. */
	bool bCameraPushed = false;
};
