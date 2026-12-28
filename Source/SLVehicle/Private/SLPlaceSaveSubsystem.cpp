#include "SLPlaceSaveSubsystem.h"

#include "Data/SLDataRegistry.h"
#include "Data/SLVehicleDef.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Save/SLSaveSubsystem.h"
#include "SLLog.h"
#include "SLSeatLayout.h"
#include "SLVehicle.h"
#include "SLVehicleEntryComponent.h"
#include "SLVehicleHull.h"
#include "SLVehicleSeatComponent.h"

bool USLPlaceSaveSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USLPlaceSaveSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->RegisterSaveable(*this);
	}
}

void USLPlaceSaveSubsystem::Deinitialize()
{
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->UnregisterSaveable(*this);
	}
	Super::Deinitialize();
}

APlayerController* USLPlaceSaveSubsystem::GetPlayer() const
{
	return GetWorld()->GetFirstPlayerController();
}

ACharacter* USLPlaceSaveSubsystem::GetCharacter(const APlayerController& Player)
{
	APawn* const Pawn = Player.GetPawn();
	const ASLVehicle* const Car = Cast<ASLVehicle>(Pawn);
	return Cast<ACharacter>(Car != nullptr ? Car->GetSeats()->GetOccupant(USLSeatLayout::DriverSeat) : Pawn);
}

void USLPlaceSaveSubsystem::Serialize(FArchive& Ar, FCarState& Car)
{
	Ar << Car.Guid << Car.DefinitionId << Car.Location << Car.Rotation << Car.Velocity << Car.AngularVelocity << Car.bForeign << Car.bForced;
}

void USLPlaceSaveSubsystem::Serialize(FArchive& Ar, FPlayerState& Player)
{
	Ar << Player.bValid << Player.Location << Player.YawDeg << Player.View << Player.Car << Player.Seat;
}

USLPlaceSaveSubsystem::FCarState USLPlaceSaveSubsystem::Capture(const ASLVehicle& Car) const
{
	FCarState State;
	State.Guid = Car.GetSaveGuid();
	State.DefinitionId = Car.GetDefinitionId();
	State.Location = Car.GetActorLocation();
	State.Rotation = Car.GetActorQuat();
	State.Velocity = Car.GetHull()->GetPhysicsLinearVelocity();
	State.AngularVelocity = Car.GetHull()->GetPhysicsAngularVelocityInRadians();
	State.bForeign = Car.GetSeats()->IsForeign();
	State.bForced = State.bForeign && !Car.GetSeats()->IsLocked();
	return State;
}

USLPlaceSaveSubsystem::FPlayerState USLPlaceSaveSubsystem::Capture(const APlayerController& Player) const
{
	FPlayerState State;
	const ACharacter* const Character = GetCharacter(Player);
	if (Character == nullptr)
	{
		return State;
	}
	State.bValid = true;
	State.Location = Character->GetActorLocation();
	State.YawDeg = Character->GetActorRotation().Yaw;
	State.View = Player.GetControlRotation();
	if (const ASLVehicle* const Car = Cast<ASLVehicle>(Player.GetPawn()))
	{
		State.Car = Car->GetSaveGuid();
		State.Seat = USLSeatLayout::DriverSeat;
	}
	return State;
}

void USLPlaceSaveSubsystem::WriteSave(FArchive& Ar)
{
	const APlayerController* const Player = GetPlayer();
	FPlayerState PlayerState = Player != nullptr ? Capture(*Player) : FPlayerState();
	Serialize(Ar, PlayerState);

	TArray<FCarState> Cars;
	for (TActorIterator<ASLVehicle> It(GetWorld()); It; ++It)
	{
		Cars.Add(Capture(**It));
	}
	int32 Count = Cars.Num();
	Ar << Count;
	for (FCarState& Car : Cars)
	{
		Serialize(Ar, Car);
	}
}

void USLPlaceSaveSubsystem::ReadSave(FArchive& Ar, int32 Version)
{
	// Erst alles lesen, dann die Welt ändern. Ein fehlerhafter Block lässt sie so, wie sie ist.
	FPlayerState PlayerState;
	Serialize(Ar, PlayerState);
	int32 Count = 0;
	Ar << Count;
	TArray<FCarState> Cars;
	for (int32 Index = 0; Index < Count && !Ar.IsError(); ++Index)
	{
		Serialize(Ar, Cars.AddDefaulted_GetRef());
	}
	if (Ar.IsError())
	{
		return;
	}

	// Wer gerade fährt oder einsteigt, muss heraus, bevor sein Auto verschwindet oder den Ort wechselt.
	APlayerController* const Player = GetPlayer();
	ACharacter* const Character = Player != nullptr ? GetCharacter(*Player) : nullptr;
	if (USLVehicleEntryComponent* const Entry = Character != nullptr ? Character->FindComponentByClass<USLVehicleEntryComponent>() : nullptr)
	{
		Entry->LeaveNow();
	}
	RestoreCars(Cars);
	if (Player != nullptr && PlayerState.bValid)
	{
		RestorePlayer(*Player, PlayerState);
	}
}

void USLPlaceSaveSubsystem::RestoreCars(const TArray<FCarState>& Cars) const
{
	TMap<FGuid, ASLVehicle*> Unused;
	for (TActorIterator<ASLVehicle> It(GetWorld()); It; ++It)
	{
		Unused.Add(It->GetSaveGuid(), *It);
	}
	for (const FCarState& State : Cars)
	{
		ASLVehicle* Car = nullptr;
		if (!Unused.RemoveAndCopyValue(State.Guid, Car))
		{
			Car = SpawnCar(State);
		}
		if (Car != nullptr)
		{
			Car->GetSeats()->RestoreOwnership(State.bForeign, State.bForced);
			Car->Restore(FTransform(State.Rotation, State.Location), State.Velocity, State.AngularVelocity);
		}
	}
	for (const TPair<FGuid, ASLVehicle*>& Pair : Unused)
	{
		Pair.Value->Destroy();
	}
}

ASLVehicle* USLPlaceSaveSubsystem::SpawnCar(const FCarState& State) const
{
	const USLDataRegistry* const Registry = USLDataRegistry::Get(this);
	const USLVehicleDef* const Definition = Registry != nullptr ? Cast<USLVehicleDef>(Registry->LoadNow(State.DefinitionId)) : nullptr;
	UClass* Class = Definition != nullptr && !Definition->ActorClass.IsNull() ? Definition->ActorClass.LoadSynchronous() : nullptr;
	if (Class == nullptr || !Class->IsChildOf<ASLVehicle>())
	{
		UE_LOG(LogSLVehicle, Warning, TEXT("Zu %s gibt es kein Blueprint, der Spielstand stellt ein Auto aus dem Code auf"), *State.DefinitionId.ToString());
		Class = ASLVehicle::StaticClass();
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASLVehicle* const Car = GetWorld()->SpawnActor<ASLVehicle>(Class, State.Location, State.Rotation.Rotator(), Params);
	if (Car == nullptr)
	{
		UE_LOG(LogSLVehicle, Error, TEXT("Das Auto %s aus dem Spielstand laesst sich nicht aufstellen"), *State.DefinitionId.ToString());
		return nullptr;
	}
	Car->SetSaveGuid(State.Guid);
	return Car;
}

void USLPlaceSaveSubsystem::RestorePlayer(APlayerController& Player, const FPlayerState& State) const
{
	ACharacter* const Character = GetCharacter(Player);
	if (Character == nullptr)
	{
		UE_LOG(LogSLVehicle, Error, TEXT("Keine Figur zum Laden, der Spieler steuert %s"), *GetNameSafe(Player.GetPawn()));
		return;
	}
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->SetActorLocationAndRotation(State.Location, FRotator(0.0, State.YawDeg, 0.0), /*bSweep*/ false, nullptr, ETeleportType::ResetPhysics);
	Player.SetControlRotation(State.View);

	if (State.Seat != USLSeatLayout::DriverSeat)
	{
		return;
	}
	for (TActorIterator<ASLVehicle> It(GetWorld()); It; ++It)
	{
		if (It->GetSaveGuid() == State.Car)
		{
			if (!USLVehicleEntryComponent::FindOrAdd(*Character).EnterNow(**It))
			{
				UE_LOG(LogSLVehicle, Error, TEXT("Die Figur kommt nicht zurueck ans Steuer von %s"), *It->GetName());
			}
			return;
		}
	}
	UE_LOG(LogSLVehicle, Error, TEXT("Das Auto des Spielers fehlt im Spielstand"));
}
