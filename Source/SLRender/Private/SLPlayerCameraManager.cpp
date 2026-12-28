#include "SLPlayerCameraManager.h"

#include "Camera/CameraActor.h"
#include "Components/PrimitiveComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Input/SLInputComponent.h"
#include "Input/SLInputTags.h"
#include "InputActionValue.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLCameraEffects.h"
#include "SLCameraMath.h"
#include "SLCameraOptions.h"
#include "SLCameraSettings.h"
#include "SLCameraShake.h"
#include "SLEventBus.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLPlayerController.h"
#include "SLRenderCsv.h"
#include "SLServices.h"
#include "StructUtils/InstancedStruct.h"

ASLPlayerCameraManager::ASLPlayerCameraManager()
{
	// Tick, weil die Kamera nach allen Bewegungen rechnen muss, sonst zittert die Figur um ein Bild.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	// Vor allem anderen in dieser Gruppe, damit dort jeder schon die neue Lage sieht.
	PrimaryActorTick.bHighPriority = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;

	// Alle Sichtfelder gelten waagerecht bei 16:9. Ohne das rechnet die Engine mit 4:3 und zeigt deutlich mehr.
	DefaultAspectRatio = 16.0f / 9.0f;
}

const USLCameraSettings& ASLPlayerCameraManager::LoadSettings()
{
	const TSoftObjectPtr<USLCameraSettings>& Asset = GetDefault<ASLPlayerCameraManager>()->SettingsAsset;
	const USLCameraSettings* Loaded = nullptr;
	if (!Asset.IsNull() && FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: winzige Assets, werden vor dem ersten Bild gebraucht.
		Loaded = Asset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("DA_CameraSettings fehlt (%s), alle Modi zeigen die Ansicht zu Fuss. Tools/CreateAssets.ps1 legt es an"), *Asset.ToString());
		Loaded = GetDefault<USLCameraSettings>();
	}
	return *Loaded;
}

void ASLPlayerCameraManager::InitializeFor(APlayerController* PC)
{
	// Vor Super, denn das rechnet schon ein erstes Bild.
	Settings = &LoadSettings();
	NightCurve = FSLCameraEffects::CreateNightCurve(*this, *Settings);
	ActivateMode(SLTags::Camera_OnFoot);

	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Register<ISLCameraDirector>(this);
	}
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		Bus->Unsubscribe(CharacterSwitchedHandle);
		Bus->Unsubscribe(VehicleEnteredHandle);
		Bus->Unsubscribe(VehicleExitedHandle);
		CharacterSwitchedHandle = Bus->Subscribe(SLTags::Event_Character_Switched, FSLEventDelegate::CreateUObject(this, &ASLPlayerCameraManager::HandleCharacterSwitched));
		VehicleEnteredHandle = Bus->Subscribe(SLTags::Event_Vehicle_Entered, FSLEventDelegate::CreateUObject(this, &ASLPlayerCameraManager::HandleVehicleEntered));
		VehicleExitedHandle = Bus->Subscribe(SLTags::Event_Vehicle_Exited, FSLEventDelegate::CreateUObject(this, &ASLPlayerCameraManager::HandleVehicleExited));
	}
	Super::InitializeFor(PC);
}

void ASLPlayerCameraManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Unregister<ISLCameraDirector>(this);
	}
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		Bus->Unsubscribe(CharacterSwitchedHandle);
		Bus->Unsubscribe(VehicleEnteredHandle);
		Bus->Unsubscribe(VehicleExitedHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ASLPlayerCameraManager::UpdateCamera(float DeltaTime)
{
	// Die Engine ruft das kurz vor TG_PostUpdateWork auf. Gerechnet wird erst im eigenen Tick, also ganz sicher
	// nach allen Bewegungen. Ohne laufendes Spiel oder ohne Zeitschritt gibt es keinen Tick, dann sofort.
	if (DeltaTime > 0.0f && HasActorBegunPlay() && IsActorTickEnabled())
	{
		PendingDeltaTime = DeltaTime;
		return;
	}
	Super::UpdateCamera(DeltaTime);
}

void ASLPlayerCameraManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (PendingDeltaTime.IsSet())
	{
		const float CameraDeltaTime = PendingDeltaTime.GetValue();
		PendingDeltaTime.Reset();
		Super::UpdateCamera(CameraDeltaTime);
	}
}

void ASLPlayerCameraManager::DoUpdateCamera(float DeltaTime)
{
	SL_TIMING_SCOPE(SLRender, Camera, Gameplay);
	BindLook();
	bViewReady = false;
	Super::DoUpdateCamera(DeltaTime);
	// Hatte eine Filmkamera das Bild, ist die eigene Lage veraltet.
	bCutNextFrame |= !bViewReady;
	// Was ProcessViewRotation nicht abgeholt hat, z. B. ohne Figur, darf sich nicht aufstauen.
	MouseLook = FVector2D::ZeroVector;
	StickLook = FVector2D::ZeroVector;
}

bool ASLPlayerCameraManager::IsFollowable(const AActor* Actor) const
{
	return Actor != nullptr && Actor != PCOwner && !Actor->IsA<ACameraActor>();
}

void ASLPlayerCameraManager::UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime)
{
	if (!IsFollowable(OutVT.Target))
	{
		Super::UpdateViewTargetInternal(OutVT, DeltaTime);
		return;
	}
	if (!bViewReady)
	{
		// Blendet die Engine von Figur zu Figur, fragt sie beide ab. Es zählt nur die neue, den Übergang rechnet UpdateView.
		const AActor* const Pending = PendingViewTarget.Target;
		UpdateView(IsFollowable(Pending) ? *Pending : *OutVT.Target, DeltaTime);
		bViewReady = true;
	}
	OutVT.POV.Location = View.Location;
	OutVT.POV.Rotation = View.Rotation;
	OutVT.POV.FOV = View.FovDeg;
	OutVT.POV.PerspectiveNearClipPlane = Settings->NearClipCm;
}

void ASLPlayerCameraManager::UpdateView(const AActor& Actor, double DeltaTime)
{
	const bool bNewActor = FollowedActor.Get() != &Actor;
	if (bNewActor)
	{
		FollowedActor = &Actor;
		// Beim Auto liegt der Ursprung am Boden, die Mitte der Hülle ist sicher frei von Wänden.
		const UPrimitiveComponent* const Root = Cast<UPrimitiveComponent>(Actor.GetRootComponent());
		LocalCenter = Root != nullptr ? Root->CalcBounds(FTransform::Identity).Origin : FVector::ZeroVector;
	}
	LookIdleSec += DeltaTime;
	const FSLCameraTarget Target = ReadTarget(Actor);

	bool bCut = false;
	const FSLCameraPose Pose = UpdateMode(DeltaTime, Target, bNewActor, bCut);
	const FRotator Look(Pose.Rotation.Pitch, Pose.Rotation.Yaw, 0.0);
	if (!IsFree() && !Target.Look.Equals(Look, UE_KINDA_SMALL_NUMBER))
	{
		// Die Figur läuft dorthin, wohin die Kamera schaut.
		PCOwner->SetControlRotation(Look);
	}

	const FRotator LastRotation = ShownPose.Rotation;
	ShownPose = Blend.Apply(Pose);
	if (!bCut)
	{
		ShownPose.Rotation = FSLCameraMath::LimitTurn(LastRotation, ShownPose.Rotation, Settings->MaxTurnDeg * DeltaTime);
	}
	View.Location = IsFree() ? ShownPose.GetLocation() : Collision.Resolve(*GetWorld(), Actor, Target.Center, ShownPose, *Settings, DeltaTime);
	View.Rotation = ShownPose.Rotation;
	View.FovDeg = static_cast<float>(ShownPose.FovDeg);
	View.FocusDistanceCm = static_cast<float>(FVector::Dist(View.Location, Target.Center));
	LastTarget = Target;
}

FSLCameraPose ASLPlayerCameraManager::UpdateMode(double DeltaTime, const FSLCameraTarget& Target, bool bNewActor, bool& bOutCut)
{
	const FGameplayTag TopTag = Stack.GetTop();
	const FGameplayTag WantedTag = TopTag.IsValid() ? TopTag : SLTags::Camera_OnFoot.GetTag();
	const bool bNewMode = WantedTag != ActiveTag;
	const double CutDistanceCm = Settings->CutDistanceM * 100.0;
	bOutCut = bCutNextFrame;
	bCutNextFrame = false;

	Blend.Advance(DeltaTime);
	if (bNewMode || bNewActor)
	{
		// Den alten Modus ein letztes Mal rechnen, damit das Bild auch bei laufender Figur nicht stockt.
		FSLCameraTarget OldTarget = bNewActor ? LastTarget : Target;
		if (bNewActor)
		{
			OldTarget.Center += LastTarget.VelocityCmPerSec * DeltaTime;
			OldTarget.Look = Target.Look;
		}
		const FSLCameraPose OldPose = Blend.Apply(ComputePose(DeltaTime, OldTarget));

		ActivateMode(WantedTag);
		const FSLCameraPose NewPose = ComputePose(DeltaTime, Target);
		const double BlendSec = bNewMode ? Stack.GetBlendSec() : Settings->MaxBlendSec;
		if (IsFree())
		{
			// Bleibt genau stehen, wo sie ist. Von dort übernimmt meist eine Filmkamera.
			Blend.Stop();
			return NewPose;
		}
		bOutCut |= BlendSec <= 0.0 || FVector::Dist(OldPose.GetLocation(), NewPose.GetLocation()) > CutDistanceCm;
		if (!bOutCut)
		{
			Blend.Start(OldPose, NewPose, BlendSec);
			return NewPose;
		}
	}
	else if (!IsFree())
	{
		// Schnellreise, Neustart an einem anderen Ort
		bOutCut |= FVector::Dist(Target.Center, LastTarget.Center) > CutDistanceCm;
	}

	if (bOutCut)
	{
		Blend.Stop();
		Collision.Reset();
		ModeState = FSLCameraModeState();
		if (PendingViewTarget.Target == nullptr)
		{
			// Belichtung, TSR und Bewegungsunschärfe fangen neu an. Mitten in einem Übergang der Engine würde das blitzen.
			SetGameCameraCutThisFrame();
		}
	}
	return ComputePose(DeltaTime, Target);
}

FSLCameraTarget ASLPlayerCameraManager::ReadTarget(const AActor& Actor) const
{
	FSLCameraTarget Target;
	Target.Center = Actor.GetActorTransform().TransformPosition(LocalCenter);
	Target.Heading = Actor.GetActorRotation();
	Target.VelocityCmPerSec = Actor.GetVelocity();
	Target.Look = PCOwner->GetControlRotation().GetNormalized();
	Target.LookIdleSec = LookIdleSec;
	return Target;
}

FSLCameraPose ASLPlayerCameraManager::ComputePose(double DeltaTime, const FSLCameraTarget& Target)
{
	if (!IsFree())
	{
		return ActiveMode->Update(DeltaTime, Target, ModeState);
	}
	FSLCameraPose Pose;
	Pose.Pivot = View.Location;
	Pose.Rotation = View.Rotation;
	Pose.FovDeg = View.FovDeg;
	return Pose;
}

void ASLPlayerCameraManager::ActivateMode(const FGameplayTag& Tag)
{
	ActiveTag = Tag;
	ActiveMode = Settings->FindMode(Tag);
	if (ActiveMode == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("Kein Kameramodus mit dem Tag %s in DA_CameraSettings, es gelten die Standardwerte"), *Tag.ToString());
		ActiveMode = GetDefault<USLCameraMode>();
	}
	ModeState = FSLCameraModeState();
	if (!IsFree())
	{
		// Grenzen für ProcessViewRotation
		ViewPitchMin = ActiveMode->Values.MinPitchDeg;
		ViewPitchMax = ActiveMode->Values.MaxPitchDeg;
	}
}

void ASLPlayerCameraManager::PushMode(FGameplayTag Mode, float BlendSec)
{
	if (!ensureMsgf(Mode.IsValid(), TEXT("PushMode ohne Tag")))
	{
		return;
	}
	Stack.Push(Mode, BlendSec > 0.0f ? FMath::Clamp(BlendSec, Settings->MinBlendSec, Settings->MaxBlendSec) : 0.0f);
}

void ASLPlayerCameraManager::PopMode(FGameplayTag Mode)
{
	Stack.Pop(Mode);
}

void ASLPlayerCameraManager::HandleCharacterSwitched(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	// Die neue Figur steht woanders und fängt ohne Modus der alten an.
	Stack.Reset();
	CutNextFrame();
}

void ASLPlayerCameraManager::HandleVehicleEntered(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	PushMode(SLTags::Camera_Vehicle, Settings->MaxBlendSec);
}

void ASLPlayerCameraManager::HandleVehicleExited(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	PopMode(SLTags::Camera_Vehicle);
}

void ASLPlayerCameraManager::BindLook()
{
	const ASLPlayerController* const Controller = Cast<ASLPlayerController>(PCOwner);
	USLInputComponent* const Input = Controller != nullptr ? Cast<USLInputComponent>(Controller->InputComponent) : nullptr;
	if (Input == nullptr || Input == LookInput.Get() || Controller->GetInputConfig() == nullptr)
	{
		return;
	}
	LookInput = Input;
	Input->BindByTag(SLInputTags::Look, ETriggerEvent::Triggered, this, &ASLPlayerCameraManager::HandleLook);
}

void ASLPlayerCameraManager::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Axis.IsNearlyZero() || IsFree() || PCOwner->IsLookInputIgnored())
	{
		return;
	}
	if (CastChecked<ASLPlayerController>(PCOwner)->GetInputDevice() == ESLInputDevice::Gamepad)
	{
		StickLook = Axis;
	}
	else
	{
		MouseLook += Axis;
	}
	LookIdleSec = 0.0;
}

void ASLPlayerCameraManager::ProcessViewRotation(float DeltaTime, FRotator& OutViewRotation, FRotator& OutDeltaRot)
{
	// Die Maus zählt Weg, der Stick gibt ein Tempo vor.
	const FVector2D Mouse = MouseLook * (Settings->MouseStepDeg * FSLCameraOptions::GetMouseFactor());
	const FVector2D Stick = StickLook * (Settings->StickTurnDeg * FSLCameraOptions::GetStickFactor() * DeltaTime);
	const FVector2D Turn = (Mouse + Stick) * ActiveMode->Values.LookFactor;
	MouseLook = FVector2D::ZeroVector;
	StickLook = FVector2D::ZeroVector;

	const double MaxTurnDeg = Settings->MaxTurnDeg * DeltaTime;
	OutDeltaRot.Yaw += FMath::Clamp(Turn.X, -MaxTurnDeg, MaxTurnDeg);
	OutDeltaRot.Pitch += FMath::Clamp(FSLCameraOptions::IsLookInverted() ? -Turn.Y : Turn.Y, -MaxTurnDeg, MaxTurnDeg);
	Super::ProcessViewRotation(DeltaTime, OutViewRotation, OutDeltaRot);
}

void ASLPlayerCameraManager::ApplyCameraModifiers(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	// Super leert zuerst die Liste der Bildeffekte und wendet dann die Erschütterung an.
	Super::ApplyCameraModifiers(DeltaTime, InOutPOV);
	FPostProcessSettings Post;
	FSLCameraEffects::Apply(*Settings, NightCurve, Post);
	// Über den Volumes der Karte, aber unter den eigenen Werten einer Filmkamera.
	AddCachedPPBlend(Post, 1.0f, VTBlendOrder_Base);
}

void ASLPlayerCameraManager::PlayShake(float Strength01)
{
	const float Strength = FMath::Clamp(Strength01, 0.0f, 1.0f);
	const USLCameraShake* const Running = Shake.Get();
	if (Strength <= 0.0f || (Running != nullptr && Running->GetRemainingStrength01() >= Strength))
	{
		return;
	}
	Shake = Cast<USLCameraShake>(StartCameraShake(USLCameraShake::StaticClass(), Strength));
}
