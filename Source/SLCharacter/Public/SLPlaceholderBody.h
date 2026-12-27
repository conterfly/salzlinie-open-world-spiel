// Gliederpuppe aus einfachen Formen, solange die Figur kein Skelett hat. Sie läuft ohne Animationsdaten.

#pragma once

#include "Components/SceneComponent.h"
#include "CoreMinimal.h"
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

		/** Blickrichtung ohne Neigung */
		FQuat Yaw = FQuat::Identity;

		/** Nach vorn geneigter Oberkörper */
		FQuat Chest = FQuat::Identity;

		/** 0 im Stand, 1 im Sprint */
		double Pace01 = 0.0;
	};

	UStaticMeshComponent* AddPart(UStaticMesh* Mesh);

	void UpdateSteps(const ACharacter& Character, double DeltaTime);
	void UpdateLegs(const ACharacter& Character, FBody& Body);
	void UpdateUpperBody(const FBody& Body);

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
	FVector Soles[FSLStepCycle::FootCount] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector LastLocation = FVector::ZeroVector;
	bool bStarted = false;
};
