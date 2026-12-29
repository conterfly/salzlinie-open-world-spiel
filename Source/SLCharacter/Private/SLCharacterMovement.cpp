#include "SLCharacterMovement.h"

#include "Components/PrimitiveComponent.h"
#include "Interfaces/SLPlantTouch.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "Perf/SLTimingScope.h"
#include "Save/SLSaveSubsystem.h"
#include "SLCharacterCsv.h"
#include "SLLog.h"
#include "SLMotionComponent.h"
#include "SLMovementSettings.h"
#include "SLServices.h"

namespace
{
	/** Zugabe für Rundungsfehler, damit ein Hang mit genau dem erlaubten Winkel begehbar ist. */
	constexpr float SlopeToleranceDeg = 0.1f;

	/** Größter Zeitschritt. Bei wenigen Bildern je Sekunde rechnet die Engine mehrere, sonst wird der Bremsweg zu kurz. */
	constexpr float MaxStepSec = 0.02f;
}

USLCharacterMovement::USLCharacterMovement()
{
	Settings = GetDefault<USLMovementSettings>();

	// Gleichmäßiges Bremsen ohne Reibung: Nur so ergibt sich genau der Anhalteweg aus den Einstellungen.
	bUseSeparateBrakingFriction = true;
	BrakingFriction = 0.0f;

	bOrientRotationToMovement = true;
	MaxSimulationTimeStep = MaxStepSec;
}

void USLCharacterMovement::ApplySettings(const USLMovementSettings& NewSettings)
{
	Settings = &NewSettings;

	const double SprintSpeed = NewSettings.GetSpeedCmPerSec(ESLGait::Sprint);
	MaxWalkSpeed = static_cast<float>(NewSettings.GetSpeedCmPerSec(ESLGait::Jog));
	MaxAcceleration = MaxWalkSpeed / NewSettings.AccelerateSec;
	BrakingDecelerationWalking = static_cast<float>(FMath::Square(SprintSpeed) / (2.0 * NewSettings.StopDistanceM * 100.0));
	RotationRate = FRotator(0.0, NewSettings.TurnDeg, 0.0);
	AirControl = NewSettings.AirControl01;

	MaxStepHeight = NewSettings.StepHeightCm;
	PerchRadiusThreshold = NewSettings.PerchRadiusCm;
	SetWalkableFloorAngle(NewSettings.MaxSlopeDeg + SlopeToleranceDeg);

	// Aus dem Data Asset steht nur die Höhe fest, das Tempo beim Absprung folgt aus der Schwerkraft.
	JumpZVelocity = FMath::Sqrt(2.0f * FMath::Abs(GetGravityZ()) * NewSettings.JumpHeightM * 100.0f);

	ApplySurface();
}

float USLCharacterMovement::GetMaxSpeed() const
{
	if (IsMovingOnGround() || IsFalling())
	{
		const float StyleFactor = Motion != nullptr ? Motion->GetSpeedFactor(Gait) : 1.0f;
		return static_cast<float>(Settings->GetSpeedCmPerSec(Gait)) * StyleFactor * SurfaceFactor * ThicketFactor;
	}
	return Super::GetMaxSpeed();
}

float USLCharacterMovement::GetMaxBrakingDeceleration() const
{
	const float Deceleration = Super::GetMaxBrakingDeceleration();
	if (!IsMovingOnGround())
	{
		return Deceleration;
	}
	// Der Anhalteweg wächst im selben Verhältnis, wie die Bremskraft sinkt.
	return Deceleration / FMath::Lerp(1.0f, Settings->WetStopFactor, FMath::Clamp(Surface.WetnessPct / 100.0f, 0.0f, 1.0f));
}

void USLCharacterMovement::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);

	CheckDelaySec -= DeltaSeconds;
	if (CheckDelaySec <= 0.0f && IsMovingOnGround())
	{
		SL_TIMING_SCOPE(SLCharacter, GroundCheck, Gameplay);
		CheckDelaySec = Settings->SurfaceCheckSec;
		CheckGround();
		CheckThicket();
		CheckBase();
	}
}

void USLCharacterMovement::CheckGround()
{
	Surface = USLServices::Find<ISLSurfaceQuery>(this)->QuerySurface(GetActorFeetLocation());
	ApplySurface();
}

void USLCharacterMovement::CheckThicket()
{
	float Held01 = 0.0f;
	if (UpdatedPrimitive != nullptr)
	{
		const ISLPlantTouch* const Plants = USLServices::Find<ISLPlantTouch>(this);
		for (const FOverlapInfo& Touch : UpdatedPrimitive->GetOverlapInfos())
		{
			if (const UPrimitiveComponent* const Component = Touch.OverlapInfo.GetComponent())
			{
				Held01 = FMath::Max(Held01, Plants->GetThicket01(*Component, Touch.GetBodyIndex(), GetActorFeetLocation()));
			}
		}
	}
	ThicketFactor = 1.0f - Held01;
}

void USLCharacterMovement::HandleImpact(const FHitResult& Impact, float TimeSlice, const FVector& MoveDelta)
{
	// Wer nur an einem Stamm entlangstreift, bringt ihn nicht zum Wackeln.
	constexpr double MinBumpCmPerSec = 200.0;
	const UPrimitiveComponent* const Component = Impact.GetComponent();
	const double IntoCmPerSec = -FVector::DotProduct(Velocity, Impact.ImpactNormal);
	if (Component != nullptr && IntoCmPerSec > MinBumpCmPerSec)
	{
		USLServices::Find<ISLPlantTouch>(this)->Bump(*Component, Impact.Item, -Impact.ImpactNormal * IntoCmPerSec, Mass);
	}
	Super::HandleImpact(Impact, TimeSlice, MoveDelta);
}

void USLCharacterMovement::ApplySurface()
{
	SinkCm = Surface.GetSinkCm(Settings->FootPressureKpa);
	SurfaceFactor = Settings->GetSurfaceFactor(Surface.Type) * Settings->GetSinkFactor(SinkCm);
}

void USLCharacterMovement::CheckBase()
{
	const FVector BaseVelocity = GetImpartedMovementBaseVelocity();
	const bool bIsFast = BaseVelocity.Size() * 0.036 > Settings->MaxBaseKmh;
	if (bIsFast && !bOnFastBase)
	{
		UE_LOG(LogSLCharacter, Verbose, TEXT("Untergrund faehrt mit %.0f km/h"), BaseVelocity.Size() * 0.036);
		OnFastBase.Broadcast(BaseVelocity);
	}
	bOnFastBase = bIsFast;
}

void USLCharacterMovement::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);
	// Nach der Landung sofort nachsehen, worauf die Figur steht.
	CheckDelaySec = 0.0f;

	// Mitten im Sturz gespeichert, stürzte die Figur nach jedem Laden erneut.
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		if (IsFalling() && CharacterOwner != nullptr && CharacterOwner->IsPlayerControlled())
		{
			Save->AddLock(ESLSaveLock::Fall, *this);
		}
		else
		{
			Save->RemoveLock(ESLSaveLock::Fall, *this);
		}
	}
}

void USLCharacterMovement::PhysCustom(float DeltaTime, int32 Iterations)
{
	Super::PhysCustom(DeltaTime, Iterations);
	if (MovementMode == MOVE_Custom && CustomMovementMode <= static_cast<uint8>(ESLMovementMode::Dive))
	{
		// Climb und Ladder rechnet Modul 032, SwimSurface und Dive Modul 033. Bis dahin fällt die Figur, statt in der Luft zu hängen.
		UE_LOG(LogSLCharacter, Warning, TEXT("Bewegungsmodus %d hat noch keine Bewegung, die Figur faellt"), static_cast<int32>(CustomMovementMode));
		SetMovementMode(MOVE_Falling);
	}
}
