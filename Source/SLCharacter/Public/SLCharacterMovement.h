// Bewegung zu Fuß: Tempo je Gangart, Bremsweg, Sprung und Wirkung des Untergrunds.

#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "SLMovementTypes.h"
#include "SLTypes.h"

#include "SLCharacterMovement.generated.h"

class USLMotionComponent;
class USLMovementSettings;

/** Die Figur steht auf etwas, das zu schnell fährt. Modul 038 macht daraus einen Sturz. */
DECLARE_MULTICAST_DELEGATE_OneParam(FSLFastBase, const FVector& /*BaseVelocityCmPerSec*/);

UCLASS()
class SLCHARACTER_API USLCharacterMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	USLCharacterMovement();

	/** Übernimmt alle Zahlen. Vorher gelten die Standardwerte der Klasse. */
	void ApplySettings(const USLMovementSettings& NewSettings);

	/** Ihre Gangart bestimmt mit, wie schnell die Figur ist, z. B. langsamer mit verletztem Bein. */
	void SetMotion(const USLMotionComponent* NewMotion) { Motion = NewMotion; }

	void SetGait(ESLGait NewGait) { Gait = NewGait; }
	ESLGait GetGait() const { return Gait; }

	/** Boden unter der Figur, höchstens SurfaceCheckSec alt. In der Luft der letzte Boden. */
	const FSLSurfaceState& GetSurface() const { return Surface; }

	/** So tief stehen die Füße gerade im weichen Boden. */
	float GetSinkCm() const { return SinkCm; }

	bool IsInMode(ESLMovementMode Mode) const { return MovementMode == MOVE_Custom && CustomMovementMode == static_cast<uint8>(Mode); }

	FSLFastBase OnFastBase;

	virtual float GetMaxSpeed() const override;
	virtual float GetMaxBrakingDeceleration() const override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;

protected:
	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;
	virtual void HandleImpact(const FHitResult& Impact, float TimeSlice, const FVector& MoveDelta) override;
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;

private:
	void CheckGround();

	/** Sucht Büsche, in denen die Figur gerade steckt. */
	void CheckThicket();

	/** Tempo und Einsinken nach dem Boden, auf dem die Figur steht. */
	void ApplySurface();

	void CheckBase();

	UPROPERTY(Transient)
	TObjectPtr<const USLMovementSettings> Settings;

	UPROPERTY(Transient)
	TObjectPtr<const USLMotionComponent> Motion;

	ESLGait Gait = ESLGait::Jog;
	FSLSurfaceState Surface;

	/** Wirkung von Surface auf das Tempo. */
	float SurfaceFactor = 1.0f;
	float SinkCm = 0.0f;

	/** 1 = frei, weniger = Zweige halten die Figur fest. */
	float ThicketFactor = 1.0f;

	/** Zeit bis zur nächsten Abfrage des Bodens. */
	float CheckDelaySec = 0.0f;

	/** Damit OnFastBase je Fahrt nur einmal kommt. */
	bool bOnFastBase = false;
};
