#include "SLMotionComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#include "SLCharacterMovement.h"
#include "SLLocomotionStyleDef.h"
#include "SLLog.h"
#include "SLMotionChooser.h"
#include "SLMotionPlayer.h"
#include "SLMotionSchema.h"
#include "SLTrajectoryComponent.h"

namespace
{
#if WITH_SL_DEBUG
	TAutoConsoleVariable<bool> CVarMotion(TEXT("sl.Character.Motion"), true, TEXT("0 = alle Figuren laufen zum Vergleich wieder ohne Aufnahmen"));
#endif

	/** Abstand, in dem eine Figur prüft, wie weit die Kamera weg ist. */
	constexpr float RateCheckSec = 0.25f;

	/** So viel weiter muss die Kamera weg sein, bevor die Figur seltener rechnet. Sonst wechselt sie an der Grenze ständig. */
	constexpr double RangeSlackFactor = 1.1;
}

USLMotionComponent::USLMotionComponent()
{
	// Tick, weil sich Figuren und Kamera ständig bewegen. Viermal je Sekunde genügt.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = RateCheckSec;
}

void USLMotionComponent::Setup(USLTrajectoryComponent& NewTrajectory, const TArray<UActorComponent*>& NewParts)
{
	Trajectory = &NewTrajectory;
	Parts.Reset();
	for (UActorComponent* const Part : NewParts)
	{
		Parts.Add(Part);
	}
}

void USLMotionComponent::BeginPlay()
{
	Super::BeginPlay();
	if (MotionAsset.IsNull() || !FPackageName::DoesPackageExist(MotionAsset.GetLongPackageName()))
	{
		UE_LOG(LogSLCharacter, Warning, TEXT("CHT_Locomotion fehlt (%s), die Figur laeuft ohne Aufnahmen. Tools/CreateAssets.ps1 legt es an"), *MotionAsset.ToString());
		return;
	}
	if (const USLMotionChooser* const Loaded = MotionAsset.Get())
	{
		SetMotion(Loaded);
		return;
	}
	LoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		TArray<FSoftObjectPath>{ MotionAsset.ToSoftObjectPath() }, FStreamableDelegate::CreateUObject(this, &USLMotionComponent::HandleLoaded));
}

void USLMotionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (LoadHandle.IsValid())
	{
		LoadHandle->CancelHandle();
		LoadHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void USLMotionComponent::FinishLoading()
{
	// Kopie, weil HandleLoaded den Griff löscht und schon aus WaitUntilComplete kommen kann.
	const TSharedPtr<FStreamableHandle> Handle = LoadHandle;
	if (Handle.IsValid())
	{
		Handle->WaitUntilComplete();
		HandleLoaded();
	}
}

void USLMotionComponent::HandleLoaded()
{
	LoadHandle.Reset();
	SetMotion(MotionAsset.Get());
}

void USLMotionComponent::SetMotion(const USLMotionChooser* NewMotion)
{
	if (NewMotion == nullptr || !NewMotion->IsReady())
	{
		UE_LOG(LogSLCharacter, Error, TEXT("CHT_Locomotion ist unvollstaendig (%s). Asset loeschen und Tools/CreateAssets.ps1 ausfuehren"), *MotionAsset.ToString());
		return;
	}
	Motion = NewMotion;
	Style = Motion->Styles[0];
	if (!StyleId.IsNone())
	{
		SetStyle(StyleId);
	}
}

bool USLMotionComponent::IsReady() const
{
#if WITH_SL_DEBUG
	return Motion != nullptr && CVarMotion.GetValueOnGameThread();
#else
	return Motion != nullptr;
#endif
}

bool USLMotionComponent::SetStyle(FName Id)
{
	StyleId = Id;
	if (Motion == nullptr)
	{
		return true;
	}
	const USLLocomotionStyleDef* const Found = Motion->FindStyle(Id);
	if (Found == nullptr)
	{
		UE_LOG(LogSLCharacter, Warning, TEXT("Gangart %s gibt es nicht, siehe SourceData/034_Motion-Matching/SLLocomotionStyleDef.csv"), *Id.ToString());
		return false;
	}
	Style = Found;
	return true;
}

float USLMotionComponent::GetSpeedFactor(ESLGait Gait) const
{
	return Style != nullptr ? Style->GetSpeedFactor(Gait) : 1.0f;
}

void USLMotionComponent::MakeInput(double DeltaTime, double LegFactor, FSLMotionInput& OutInput)
{
	const ACharacter* const Character = Cast<ACharacter>(GetOwner());
	if (!ensureMsgf(Character != nullptr && Trajectory != nullptr, TEXT("USLMotionComponent braucht eine Figur und Setup")))
	{
		return;
	}
	Trajectory->Advance(DeltaTime);
	const UCharacterMovementComponent& Movement = *Character->GetCharacterMovement();
	const USLCharacterMovement* const SLMovement = Cast<USLCharacterMovement>(&Movement);
	OutInput.DeltaTime = DeltaTime;
	OutInput.LocationCm = Movement.GetActorFeetLocation();
	OutInput.YawDeg = Character->GetActorRotation().Yaw;
	OutInput.VelocityCmPerSec = Movement.Velocity;
	OutInput.BaseStepCm = Movement.GetImpartedMovementBaseVelocity() * DeltaTime;
	OutInput.Trajectory = Trajectory->GetTrajectory();
	OutInput.Motion = Motion;
	OutInput.Style = Style;
	OutInput.Surface = SLMovement != nullptr ? SLMovement->GetSurface().Type : FGameplayTag();
	OutInput.bInAir = !Movement.IsMovingOnGround();
	OutInput.LegFactor = LegFactor;
}

double USLMotionComponent::GetCameraDistanceCm(const ACharacter& Character) const
{
	double DistanceCm = UE_BIG_NUMBER;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* const Player = It->Get();
		if (Player != nullptr && Player->PlayerCameraManager != nullptr)
		{
			DistanceCm = FMath::Min(DistanceCm, FVector::Dist(Player->PlayerCameraManager->GetCameraLocation(), Character.GetActorLocation()));
		}
	}
	return DistanceCm;
}

void USLMotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* const Character = Cast<ACharacter>(GetOwner());
	if (Character == nullptr || Motion == nullptr)
	{
		return;
	}
	const USLMotionSchema& Schema = *Motion->Schema;
	const double DistanceM = Character->IsPlayerControlled() ? 0.0 : GetCameraDistanceCm(*Character) / 100.0;
	const auto GetRange = [this](float RangeM, float SlowerHz)
	{
		const bool bIsSlower = RateHz > 0.0f && RateHz <= SlowerHz;
		return bIsSlower ? RangeM : RangeM * RangeSlackFactor;
	};
	const bool bIsNear = DistanceM < GetRange(Schema.NearRangeM, Schema.MiddleRateHz);
	const bool bIsMiddle = DistanceM < GetRange(Schema.MiddleRangeM, Schema.FarRateHz);
	SetRate(bIsNear ? 0.0f : bIsMiddle ? Schema.MiddleRateHz : Schema.FarRateHz);
}

void USLMotionComponent::SetRate(float NewRateHz)
{
	if (RateHz == NewRateHz)
	{
		return;
	}
	RateHz = NewRateHz;
	const float IntervalSec = RateHz > 0.0f ? 1.0f / RateHz : 0.0f;
	// Kapsel und Laufweg bleiben in jedem Bild genau, nur Haltung und Füße kommen seltener.
	for (UActorComponent* const Part : Parts)
	{
		Part->SetComponentTickInterval(IntervalSec);
	}
}
