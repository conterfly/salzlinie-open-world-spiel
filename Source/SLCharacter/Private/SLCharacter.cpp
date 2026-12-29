#include "SLCharacter.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Input/SLInputComponent.h"
#include "Input/SLInputTags.h"
#include "InputActionValue.h"
#include "Interfaces/SLCameraDirector.h"
#include "Misc/PackageName.h"
#include "SLCharacterMovement.h"
#include "SLFootIKComponent.h"
#include "SLGameplayTags.h"
#include "SLInteractionComponent.h"
#include "SLLocomotionAnimInstance.h"
#include "SLLocomotionStyleDef.h"
#include "SLLog.h"
#include "SLMotionChooser.h"
#include "SLMotionClips.h"
#include "SLMotionComponent.h"
#include "SLMotionPlayer.h"
#include "SLMovementSettings.h"
#include "SLPlaceholderBody.h"
#include "SLPlayerController.h"
#include "SLServices.h"
#include "SLTrajectoryComponent.h"

namespace
{
	/** Breiter bleibt die Figur in Türrahmen hängen (Modul 031, Sonderfälle). */
	constexpr float CapsuleRadiusCm = 34.0f;
	constexpr float CapsuleHalfHeightCm = 90.0f;

	/** Dauer, mit der die Kamera zur Figur übergeht. */
	constexpr float CameraBlendSec = 0.3f;

	/** So viel weiter muss der Stick zurück, bevor aus Joggen wieder Gehen wird. Ohne das flackert die Gangart an der Grenze. */
	constexpr double StickSlack01 = 0.05;
}

ASLCharacter::ASLCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<USLCharacterMovement>(ACharacter::CharacterMovementComponentName))
{
	// Tick nur für das Ausblenden vor der Kamera, deren Abstand sich in jedem Bild ändert.
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(CapsuleRadiusCm, CapsuleHalfHeightCm);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -CapsuleHalfHeightCm), FRotator(0.0, -90.0, 0.0));

	// Die Figur dreht sich in Laufrichtung, die Kamera bleibt frei.
	bUseControllerRotationYaw = false;

	Settings = GetDefault<USLMovementSettings>();
	FootIK = CreateDefaultSubobject<USLFootIKComponent>(TEXT("FootIK"));
	Trajectory = CreateDefaultSubobject<USLTrajectoryComponent>(TEXT("Trajectory"));
	Motion = CreateDefaultSubobject<USLMotionComponent>(TEXT("Motion"));
	Interaction = CreateDefaultSubobject<USLInteractionComponent>(TEXT("Interaction"));
	PlaceholderBody = CreateDefaultSubobject<USLPlaceholderBody>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(GetCapsuleComponent());
}

USLCharacterMovement* ASLCharacter::GetSLMovement() const
{
	return CastChecked<USLCharacterMovement>(GetCharacterMovement());
}

void ASLCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	LoadSettings();
	GetSLMovement()->ApplySettings(*Settings);
	FootIK->ApplySettings(*Settings);
	Interaction->ApplySettings(*Settings);
	Motion->Setup(*Trajectory, { GetMesh(), FootIK, PlaceholderBody });
	GetSLMovement()->SetMotion(Motion);

	// Reihenfolge in jedem Bild: Kapsel, Boden unter den Füßen, Körper
	FootIK->AddTickPrerequisiteComponent(GetCharacterMovement());
	GetMesh()->AddTickPrerequisiteComponent(FootIK);
	PlaceholderBody->AddTickPrerequisiteComponent(GetCharacterMovement());
}

void ASLCharacter::LoadSettings()
{
	const USLMovementSettings* Loaded = nullptr;
	if (!SettingsAsset.IsNull() && FPackageName::DoesPackageExist(SettingsAsset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: winziges Asset, wird vor dem ersten Schritt gebraucht.
		Loaded = SettingsAsset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLCharacter, Warning, TEXT("DA_Movement_Default fehlt (%s), Sand und Schlamm bremsen nicht. Tools/CreateAssets.ps1 legt es an"), *SettingsAsset.ToString());
		Loaded = GetDefault<USLMovementSettings>();
	}
	Settings = Loaded;
}

void ASLCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (GetMesh()->GetSkeletalMeshAsset() != nullptr)
	{
		FootIK->SetComponentTickEnabled(true);
		return;
	}
	UE_LOG(LogSLCharacter, Warning, TEXT("%s hat noch kein Skeletal Mesh, bis dahin laeuft eine Gliederpuppe"), *GetClass()->GetName());
	PlaceholderBody->Show(*FootIK, *Motion);
}

void ASLCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const ASLPlayerController* const Player = GetLocalPlayer();
	const APlayerCameraManager* const Camera = Player != nullptr ? Player->PlayerCameraManager : nullptr;
	const FVector HalfBody(0.0, 0.0, CapsuleHalfHeightCm);
	SetBodyHidden(Camera != nullptr
		&& FMath::PointDistToSegment(Camera->GetCameraLocation(), GetActorLocation() - HalfBody, GetActorLocation() + HalfBody) < Settings->HideBodyCm);
}

ASLPlayerController* ASLCharacter::GetLocalPlayer() const
{
	ASLPlayerController* const Player = Cast<ASLPlayerController>(GetController());
	return Player != nullptr && Player->IsLocalController() ? Player : nullptr;
}

void ASLCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	ASLPlayerController* const Player = GetLocalPlayer();
	if (Player == nullptr)
	{
		return;
	}
	Player->OnInputInterrupted.RemoveAll(this);
	Player->OnInputInterrupted.AddUObject(this, &ASLCharacter::HandleInputInterrupted);
	Interaction->SetSearching(true);
	USLServices::Find<ISLCameraDirector>(this)->PushMode(SLTags::Camera_OnFoot, CameraBlendSec);
	bCameraPushed = true;
}

void ASLCharacter::UnPossessed()
{
	if (ASLPlayerController* const Player = GetLocalPlayer())
	{
		Player->OnInputInterrupted.RemoveAll(this);
	}
	if (bCameraPushed)
	{
		USLServices::Find<ISLCameraDirector>(this)->PopMode(SLTags::Camera_OnFoot);
		bCameraPushed = false;
	}
	HandleInputInterrupted();
	Interaction->SetSearching(false);
	SetBodyHidden(false);
	Super::UnPossessed();
}

void ASLCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	USLInputComponent* const Input = Cast<USLInputComponent>(PlayerInputComponent);
	if (!ensureMsgf(Input != nullptr, TEXT("USLInputComponent ist nicht aktiv, siehe Config/DefaultInput.ini")))
	{
		return;
	}
	Input->BindByTag(SLInputTags::Move, ETriggerEvent::Triggered, this, &ASLCharacter::HandleMove);
	Input->BindByTag(SLInputTags::Move, ETriggerEvent::Completed, this, &ASLCharacter::HandleMoveEnd);
	Input->BindByTag(SLInputTags::Sprint, ETriggerEvent::Started, this, &ASLCharacter::HandleSprintStart);
	Input->BindByTag(SLInputTags::Sprint, ETriggerEvent::Completed, this, &ASLCharacter::HandleSprintEnd);
	Input->BindByTag(SLInputTags::Jump, ETriggerEvent::Started, this, &ASLCharacter::HandleJump);
	Input->BindByTag(SLInputTags::Interact, ETriggerEvent::Started, this, &ASLCharacter::HandleInteract);
}

void ASLCharacter::HandleMove(const FInputActionValue& Value)
{
	// X nach rechts, Y nach vorn
	const FVector2D Axis = Value.Get<FVector2D>();
	Stick01 = FMath::Min(Axis.Size(), 1.0);
	UpdateGait();

	// Der Ausschlag wählt nur die Gangart, das Tempo je Gangart ist fest.
	const FRotator Look(0.0, GetControlRotation().Yaw, 0.0);
	AddMovementInput(Look.RotateVector(FVector(Axis.Y, Axis.X, 0.0)).GetSafeNormal());
}

void ASLCharacter::HandleMoveEnd()
{
	Stick01 = 0.0;
	const ASLPlayerController* const Player = GetLocalPlayer();
	if (Player != nullptr && Player->GetInputDevice() == ESLInputDevice::Gamepad)
	{
		// Den Stick drückt man nur an. Der Sprint endet, sobald er losgelassen wird.
		bWantsSprint = false;
	}
	UpdateGait();
}

void ASLCharacter::HandleSprintStart()
{
	bWantsSprint = true;
	UpdateGait();
}

void ASLCharacter::HandleSprintEnd()
{
	const ASLPlayerController* const Player = GetLocalPlayer();
	if (Player != nullptr && Player->GetInputDevice() == ESLInputDevice::Gamepad && Stick01 > 0.0)
	{
		return;
	}
	bWantsSprint = false;
	UpdateGait();
}

void ASLCharacter::UpdateGait()
{
	USLCharacterMovement& Movement = *GetSLMovement();
	if (bWantsSprint)
	{
		Movement.SetGait(ESLGait::Sprint);
		return;
	}
	if (Stick01 <= 0.0)
	{
		// Beim Anhalten bleibt die Gangart, sonst wechselte das Tempo mitten im Bremsen.
		return;
	}
	const double JogFrom01 = Settings->JogStick01 - (Movement.GetGait() == ESLGait::Walk ? 0.0 : StickSlack01);
	Movement.SetGait(Stick01 >= JogFrom01 ? ESLGait::Jog : ESLGait::Walk);
}

void ASLCharacter::HandleJump()
{
	ASLPlayerController* const Player = GetLocalPlayer();
	if (Player != nullptr && CanJump() && Player->ConsumeBufferedInput(SLInputTags::Jump))
	{
		Jump();
	}
}

void ASLCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	ASLPlayerController* const Player = GetLocalPlayer();
	if (Player != nullptr && Player->ConsumeBufferedInput(SLInputTags::Jump))
	{
		// Kurz vor der Landung gedrückt. Der Sprung beginnt im nächsten Bild.
		Jump();
	}
}

void ASLCharacter::SetBodyPose(const FSLBodyPose& Pose)
{
	const FTransform& Actor = GetActorTransform();
	LocalPose = Pose;
	LocalPose.Hips = Actor.InverseTransformPosition(Pose.Hips);
	LocalPose.HipsRotation = Actor.InverseTransformRotation(Pose.HipsRotation);
	for (int32 Side = 0; Side < FSLBodyPose::SideCount; ++Side)
	{
		LocalPose.Hands[Side] = Actor.InverseTransformPosition(Pose.Hands[Side]);
		LocalPose.Feet[Side] = Actor.InverseTransformPosition(Pose.Feet[Side]);
	}
	bPosed = true;
	PlaceholderBody->SetPose(Pose);
}

void ASLCharacter::ClearBodyPose()
{
	bPosed = false;
	PlaceholderBody->ClearPose();
}

FVector ASLCharacter::GetHandLocation(int32 Side) const
{
	const USLLocomotionAnimInstance* const Anim = Cast<USLLocomotionAnimInstance>(GetMesh()->GetAnimInstance());
	return Anim != nullptr ? Anim->GetPalmLocation(Side) : PlaceholderBody->GetHandLocation(Side);
}

FVector ASLCharacter::GetHipsLocation() const
{
	const USLLocomotionAnimInstance* const Anim = Cast<USLLocomotionAnimInstance>(GetMesh()->GetAnimInstance());
	return Anim != nullptr ? (GetMesh()->GetSocketLocation(FootIK->LeftLeg.Thigh) + GetMesh()->GetSocketLocation(FootIK->RightLeg.Thigh)) / 2.0 : PlaceholderBody->GetHipsLocation();
}

void ASLCharacter::HandleInteract()
{
	if (Interaction->Interact())
	{
		if (ASLPlayerController* const Player = GetLocalPlayer())
		{
			Player->ConsumeBufferedInput(SLInputTags::Interact);
		}
	}
}

void ASLCharacter::HandleInputInterrupted()
{
	Stick01 = 0.0;
	bWantsSprint = false;
	StopJumping();
}

void ASLCharacter::AddDebugLines(TArray<FString>& OutLines) const
{
	const USLCharacterMovement& Movement = *GetSLMovement();
	const FSLFootPlacement& Feet = GetFootIK()->GetPlacement();
	OutLines.Add(FString::Printf(TEXT("%s, %s mit %.2f m/s"), *Movement.GetMovementName(), *UEnum::GetValueAsString(Movement.GetGait()), Movement.Velocity.Size2D() / 100.0));
	if (const FSLMotionPlayer* const Player = GetPlaceholderBody()->GetPlayer())
	{
		const FSLMotionPlace& Place = Player->GetPlace();
		OutLines.Add(FString::Printf(TEXT("%s, Aufnahme %s bei %.1f s%s, %s"), *GetMotion()->GetStyle()->Id.ToString(),
			*GetMotion()->GetMotion()->Clips->Clips[Place.Clip].Name.ToString(), Place.Frame / USLMotionClips::Fps,
			Place.bMirrored ? TEXT(" gespiegelt") : TEXT(""), *UEnum::GetValueAsString(Player->GetState())));
	}
	OutLines.Add(FString::Printf(TEXT("Untergrund %s, %.0f %% nass"), *Movement.GetSurface().Type.ToString(), Movement.GetSurface().WetnessPct));
	OutLines.Add(FString::Printf(TEXT("Becken %.1f cm, Boden links %.1f cm, rechts %.1f cm"), Feet.PelvisCm, Feet.GroundCm[0], Feet.GroundCm[1]));
	OutLines.Add(FString::Printf(TEXT("Ziel %s"), *GetNameSafe(GetInteraction()->GetTarget())));
}

void ASLCharacter::SetBodyHidden(bool bHide)
{
	if (bBodyHidden == bHide)
	{
		return;
	}
	bBodyHidden = bHide;
	ForEachComponent<UMeshComponent>(/*bIncludeFromChildActors*/ true, [bHide](UMeshComponent* Part)
	{
		Part->SetCastHiddenShadow(bHide);
		Part->SetOwnerNoSee(bHide);
	});
}
