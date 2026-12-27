#include "SLEntryAnimation.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "MotionWarpingComponent.h"

namespace
{
	/** Namen der Ziele in den Montagen, siehe Handarbeit in Modul 050. */
	const FName DoorHandleTarget(TEXT("DoorHandle"));
	const FName SeatTarget(TEXT("Seat"));
}

void FSLEntryAnimation::Play(ACharacter& Character, UAnimMontage* Montage, FName Section, double Sec)
{
	UAnimInstance* const Anim = Character.GetMesh()->GetAnimInstance();
	bActive = Anim != nullptr && Montage != nullptr;
	bMovesRoot = bActive && Montage->HasRootMotion();
	if (!bActive)
	{
		return;
	}
	const int32 Index = Montage->GetSectionIndex(Section);
	const float LengthSec = Index != INDEX_NONE ? Montage->GetSectionLength(Index) : Montage->GetPlayLength();
	const float Rate = LengthSec / static_cast<float>(FMath::Max(Sec, 0.01));
	if (Index != INDEX_NONE && Anim->Montage_IsPlaying(Montage))
	{
		Anim->Montage_JumpToSection(Section, Montage);
		Anim->Montage_SetPlayRate(Montage, Rate);
		return;
	}
	Character.PlayAnimMontage(Montage, Rate, Index != INDEX_NONE ? Section : NAME_None);
}

void FSLEntryAnimation::Stop(ACharacter& Character)
{
	if (bActive)
	{
		Character.StopAnimMontage();
	}
	bActive = false;
	bMovesRoot = false;
}

void FSLEntryAnimation::SetTargets(ACharacter& Character, const FTransform& DoorHandle, const FTransform& Seat)
{
	UMotionWarpingComponent* Warping = Character.FindComponentByClass<UMotionWarpingComponent>();
	if (Warping == nullptr)
	{
		Warping = NewObject<UMotionWarpingComponent>(&Character, NAME_None, RF_Transient);
		Warping->RegisterComponent();
	}
	Warping->AddOrUpdateWarpTargetFromLocationAndRotation(DoorHandleTarget, DoorHandle.GetLocation(), DoorHandle.Rotator());
	Warping->AddOrUpdateWarpTargetFromLocationAndRotation(SeatTarget, Seat.GetLocation(), Seat.Rotator());
}
