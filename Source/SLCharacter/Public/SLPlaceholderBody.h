// Gliederpuppe aus einfachen Formen, solange die Figur kein Skelett hat. Sie läuft und sitzt ohne Animationsdaten.

#pragma once

#include "Components/SceneComponent.h"
#include "CoreMinimal.h"
#include "SLBodyPose.h"
#include "SLStepCycle.h"

#include "SLPlaceholderBody.generated.h"

class ACharacter;
class USLFootIKComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(ClassGroup = "SL")
class SLCHARACTER_API USLPlaceholderBody : public USceneComponent
{
	GENERATED_BODY()

public:
	USLPlaceholderBody();

	/** Legt die Körperteile an und beginnt zu laufen. */
	void Show(USLFootIKComponent& InFootIK);

	bool IsShown() const { return FootIK != nullptr; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Mitte der Sohle in der Welt, so wie sie gerade gezeichnet wird. Fuß 0 ist links. */
	const FVector& GetSoleLocation(int32 Foot) const { return Soles[Foot]; }

	/** true, solange der Fuß Gewicht trägt. */
	bool IsPlanted(int32 Foot) const { return Steps.GetFoot(Foot).bPlanted; }

	const FSLStepCycle& GetSteps() const { return Steps; }

	/** Zeichnet die Puppe sofort in dieser Haltung, siehe ISLPosable. */
	void SetPose(const FSLBodyPose& NewPose);
	void ClearPose();

	/** Mitte der Handfläche in der Welt, so wie sie gerade gezeichnet wird. Hand 0 ist links. */
	const FVector& GetHandLocation(int32 Hand) const { return Hands[Hand]; }

	/** Mitte zwischen den Hüftgelenken in der Welt. */
	const FVector& GetHipsLocation() const { return HipsLocation; }

private:
	enum EPart : int32
	{
		Head,
		Torso,
		Pelvis,

		/** Ab hier je zwei Teile, erst links, dann rechts */
		Thigh,
		Shin = Thigh + 2,
		Shoe = Shin + 2,
		UpperArm = Shoe + 2,
		LowerArm = UpperArm + 2,

		PartCount = LowerArm + 2
	};

	/** Körper in diesem Bild. */
	struct FBody
	{
		FVector Hips = FVector::ZeroVector;

		/** Hüfte und Kopf. Beim Gehen die Blickrichtung ohne Neigung */
		FQuat Pelvis = FQuat::Identity;

		/** Nach vorn geneigter Oberkörper */
		FQuat Chest = FQuat::Identity;

		FVector Soles[FSLStepCycle::FootCount] = { FVector::ZeroVector, FVector::ZeroVector };
		FVector SoleNormals[FSLStepCycle::FootCount] = { FVector::UpVector, FVector::UpVector };
		FVector Toes[FSLStepCycle::FootCount] = { FVector::ForwardVector, FVector::ForwardVector };

		/** 0 im Stand, 1 im Sprint */
		double Pace01 = 0.0;
	};

	UStaticMeshComponent* AddPart(UStaticMesh* Mesh);

	void UpdateSteps(const ACharacter& Character, double DeltaTime);

	/** Meldet jeden Fuß, der gerade aufgesetzt hat. */
	void LeavePrints(const ACharacter& Character);

	/** Setzt alle Teile, im Gehen oder nach Pose. */
	void Draw();

	/** Hüfte, Sohlen und Oberkörper im Gehen. */
	FBody GetWalkingBody(const ACharacter& Character) const;

	/** Mischt die vorgegebene Haltung dazu. */
	void ApplyPose(FBody& Body) const;

	/** Beugt den Oberkörper so weit vor, dass die Hände ihr Ziel erreichen. */
	void LeanToHands(FBody& Body) const;

	void DrawLegs(const FBody& Body);
	void DrawUpperBody(const FBody& Body);

	/** Quader oder Kugel mit dieser Größe. */
	void SetBlock(int32 Part, const FVector& Center, const FQuat& Rotation, const FVector& SizeCm);

	/** Zylinder zwischen zwei Gelenken. */
	void SetLimb(int32 Part, const FVector& From, const FVector& To, double ThicknessCm);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY(Transient)
	TObjectPtr<USLFootIKComponent> FootIK;

	/** Grundformen der Engine */
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	FSLStepCycle Steps;

	/** Nur gültig, solange bPosed gilt. */
	FSLBodyPose Pose;
	bool bPosed = false;

	FVector Soles[FSLStepCycle::FootCount] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector Hands[FSLBodyPose::SideCount] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector HipsLocation = FVector::ZeroVector;
	FVector LastLocation = FVector::ZeroVector;
	bool bStarted = false;

	/** Im letzten Bild. Wer schon steht, hinterlässt keinen neuen Abdruck. */
	bool bWasPlanted[FSLStepCycle::FootCount] = { true, true };
};
