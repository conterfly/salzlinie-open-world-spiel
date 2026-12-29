// Sucht unter jedem Fuß den Boden und sagt, wie weit Füße und Becken dafür rücken müssen.
// Den Körper bewegen USLPlaceholderBody oder USLLocomotionAnimInstance, je nachdem, wer sichtbar ist.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SLHeightBlend.h"

#include "SLFootIKComponent.generated.h"

class ACharacter;
class USLMovementSettings;

/** Alle Höhen gelten ab der Unterkante der Kapsel, nach oben positiv. Fuß 0 ist links, Fuß 1 rechts. */
struct FSLFootPlacement
{
	static constexpr int32 FootCount = 2;

	/** Springt die Figur in einem Bild weiter, z. B. bei der Schnellreise, stehen die Füße sofort wieder unter ihr. */
	static constexpr double TeleportCm = 200.0;

	/** So weit rückt das Becken nach oben oder unten. */
	double PelvisCm = 0.0;

	/** Boden unter jedem Fuß. */
	double GroundCm[FootCount] = { 0.0, 0.0 };

	/** Neigung des Bodens unter jedem Fuß. */
	FVector Normal[FootCount] = { FVector::UpVector, FVector::UpVector };
};

/** Fuß in diesem Bild, für Abdrücke im Boden. */
struct FSLFootContact
{
	/** Mitte der Sohle in der Welt */
	FVector Location = FVector::ZeroVector;
	double YawDeg = 0.0;

	/** Trägt Gewicht */
	bool bPlanted = false;
};

/** Knochen eines Beins. */
USTRUCT()
struct FSLLegBones
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FName Thigh;

	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FName Calf;

	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FName Foot;
};

UCLASS(ClassGroup = "SL")
class SLCHARACTER_API USLFootIKComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USLFootIKComponent();

	void ApplySettings(const USLMovementSettings& NewSettings) { Settings = &NewSettings; }

	/** Rechnet ein Bild weiter. Left und Right sind Orte der Sohlen in der Welt, ihre Höhe ist gleichgültig. */
	const FSLFootPlacement& UpdateFeet(double DeltaTime, const FVector& Left, const FVector& Right);

	const FSLFootPlacement& GetPlacement() const { return Placement; }

	/** Meldet jeden Fuß, der seit dem letzten Aufruf aufgesetzt hat, an ISLGroundTracks. */
	void LeavePrints(const FSLFootContact (&Contacts)[FSLFootPlacement::FootCount]);

	/** Läuft nur mit Skelett und nimmt dann die Füße aus dem letzten Bild. Der Platzhalter ruft UpdateFeet selbst auf. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Standard sind die Namen von MetaHuman und den Mannequins der Engine. */
	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FName PelvisBone = TEXT("pelvis");

	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FSLLegBones LeftLeg;

	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FSLLegBones RightLeg;

private:
	/** Ebene des Bodens an einer Stelle. */
	struct FGround
	{
		FVector Point = FVector::ZeroVector;
		FVector Normal = FVector::UpVector;

		/** Höhe der Ebene genau über oder unter Location. */
		double GetHeightCm(const FVector& Location) const;
	};

	struct FFoot
	{
		FVector Location = FVector::ZeroVector;
		FGround Ground;
		FSLHeightBlend Blend;
		FVector Normal = FVector::UpVector;
	};

	/** Boden unter Location. Ohne Boden in Reichweite steht der Fuß auf Höhe der Kapsel. */
	FGround FindGround(const ACharacter& Character, const FVector& Location) const;

	/** Welthöhe, auf der die Sohle steht, mit ausgeglichenen Stufen. BodyStep ist der Weg, der nicht vom Gehen kommt, z. B. ein Fall. */
	double UpdateFoot(const ACharacter& Character, FFoot& Foot, const FVector& Location, const FVector& BodyStep, double DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<const USLMovementSettings> Settings;

	FSLFootPlacement Placement;
	FFoot Feet[FSLFootPlacement::FootCount];

	/** Boden unter der Kapsel im letzten Bild. Point ist die Unterkante der Kapsel. */
	FGround BaseGround;

	/** Höhe des Beckens im letzten Bild, bevor BodyBlend sie ausgleicht. Im Stand gleich dem Boden unter dem tieferen Fuß. */
	double BodyCm = 0.0;
	FSLHeightBlend BodyBlend;

	bool bStarted = false;
	bool bWasOnGround = false;

	/** Beim letzten LeavePrints. Wer schon steht, hinterlässt keinen neuen Abdruck. */
	bool bWasPlanted[FSLFootPlacement::FootCount] = { true, true };
};
