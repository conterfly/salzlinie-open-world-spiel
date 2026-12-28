#include "Debug/SLDebugTeleporter.h"

#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/SLStreaming.h"
#include "SLLog.h"
#include "SLServices.h"

namespace
{
	/** Erst dicht am Ziel suchen, damit eine Brücke oder ein Balkon darüber nicht stört. */
	constexpr double NearUpCm = 200.0;
	constexpr double NearDownCm = 1000.0;

	/** Dann im ganzen Höhenbereich der Welt. */
	constexpr double FarCm = 200000.0;

	/** Luft unter den Füßen, damit nichts im Boden steckt. */
	constexpr double GapCm = 2.0;

	bool FindGround(const UWorld& World, const AActor& Mover, const APawn* Pawn, const FVector& Location, double UpCm, double DownCm, FVector& OutGround)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SLDebugTeleport), /*bTraceComplex*/ false, &Mover);
		Params.AddIgnoredActor(Pawn);
		FHitResult Hit;
		const FVector Up = FVector::UpVector;
		if (!World.LineTraceSingleByChannel(Hit, Location + Up * UpCm, Location - Up * DownCm, ECC_Pawn, Params))
		{
			return false;
		}
		OutGround = Hit.ImpactPoint;
		return true;
	}
}

AActor* FSLDebugTeleporter::FindMover(const APlayerController& Player)
{
	APawn* const Pawn = Player.GetPawn();
	AActor* const Vehicle = Pawn != nullptr ? Pawn->GetAttachParentActor() : nullptr;
	return Vehicle != nullptr ? Vehicle : Pawn;
}

void FSLDebugTeleporter::Start(UWorld& World, const FVector& Location, const FRotator& View)
{
	TargetWorld = &World;
	TargetLocation = Location;
	TargetView = View;
	StartSec = FPlatformTime::Seconds();
	bWaiting = true;
	bSuccessful = false;
	USLServices::Find<ISLStreaming>(&World)->RequestPreload(Location, PreloadRadiusCm);
	Update(StartSec);
}

void FSLDebugTeleporter::Update(double NowSec)
{
	UWorld* const World = TargetWorld.Get();
	APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	if (!bWaiting || Player == nullptr)
	{
		bWaiting = false;
		return;
	}
	const bool bReady = USLServices::Find<ISLStreaming>(World)->IsReady(TargetLocation);
	const bool bTooLate = NowSec - StartSec >= MaxWaitSec;
	if (bReady || bTooLate)
	{
		UE_CLOG(!bReady, LogSLCore, Warning, TEXT("Das Ziel ist nach %.0f s noch nicht ganz geladen"), MaxWaitSec);
		bWaiting = false;
		Finish(*Player);
	}
}

void FSLDebugTeleporter::Finish(APlayerController& Player)
{
	AActor* const Mover = FindMover(Player);
	if (Mover == nullptr)
	{
		UE_LOG(LogSLCore, Error, TEXT("Keine Figur zum Umsetzen"));
		return;
	}
	const UWorld& World = *TargetWorld;
	FVector Ground;
	if (!FindGround(World, *Mover, Player.GetPawn(), TargetLocation, NearUpCm, NearDownCm, Ground)
		&& !FindGround(World, *Mover, Player.GetPawn(), FVector(TargetLocation.X, TargetLocation.Y, 0.0), FarCm, FarCm, Ground))
	{
		// Ohne Boden fiele die Figur aus der Welt.
		UE_LOG(LogSLCore, Error, TEXT("Kein Boden bei %s. Die Figur bleibt, wo sie ist"), *TargetLocation.ToCompactString());
		return;
	}

	// Abstand der Mitte vom tiefsten Punkt, gemessen am stehenden Actor.
	FVector BoundsCenter;
	FVector BoundsExtent;
	Mover->GetActorBounds(/*bOnlyCollidingComponents*/ true, BoundsCenter, BoundsExtent);
	const double BottomCm = FMath::Max(0.0, Mover->GetActorLocation().Z - (BoundsCenter.Z - BoundsExtent.Z));
	const FRotator Facing(0.0, TargetView.Yaw, 0.0);
	Mover->SetActorLocationAndRotation(Ground + FVector(0.0, 0.0, BottomCm + GapCm), Facing, /*bSweep*/ false, nullptr, ETeleportType::ResetPhysics);

	if (UPrimitiveComponent* const Body = Cast<UPrimitiveComponent>(Mover->GetRootComponent()); Body != nullptr && Body->IsSimulatingPhysics())
	{
		Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}
	else if (UPawnMovementComponent* const Movement = Player.GetPawn()->GetMovementComponent())
	{
		Movement->StopMovementImmediately();
	}
	Player.SetControlRotation(TargetView);
	bSuccessful = true;
	UE_LOG(LogSLCore, Display, TEXT("%s steht bei %s"), *Mover->GetName(), *Mover->GetActorLocation().ToCompactString());
}
