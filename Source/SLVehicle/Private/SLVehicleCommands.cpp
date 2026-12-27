// Konsolenbefehle zum Prüfen von Fahrphysik (041) sowie Ein- und Aussteigen (050).
//
//   sl.Vehicle.Track         Prüfstrecke vor dem Spieler bauen und ein Auto an den Start stellen
//   sl.Vehicle.Spawn 1       Autos vor den Spieler stellen, Zahl von 1 bis 80
//   sl.Vehicle.Drive         sofort ins nächste Auto setzen, ohne Ablauf
//   sl.Vehicle.Exit          aussteigen, wie mit der Taste Interagieren
//   sl.Vehicle.Foreign 1     das nächste Auto gehört jemand anderem, 0 dem Spieler
//   sl.Vehicle.Flip          Auto an Ort und Stelle auf die Räder stellen
//   sl.Vehicle.Circle        Auto auf den Kreis der Prüfstrecke stellen
//   sl.Vehicle.Abs 0         ABS aus, 1 wieder an
//   sl.Vehicle.Tc 0          Traktionshilfe aus, 1 wieder an
//   sl.Vehicle.Status        Tempo, Motor und Räder ins Log
//   sl.Vehicle.Debug 1       Kräfte je Rad zeichnen, siehe SLVehicleMovement.cpp
//   sl.Vehicle.EntryDebug 1  Weg zur Tür und Türgriff zeichnen, siehe SLVehicleEntryComponent.cpp

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/SLVehicleSim.h"
#include "Misc/PackageName.h"
#include "SLLog.h"
#include "SLTestTrack.h"
#include "SLSeatLayout.h"
#include "SLVehicle.h"
#include "SLVehicleEntryComponent.h"
#include "SLVehicleMovement.h"
#include "SLVehicleSeatComponent.h"
#include "UObject/SoftObjectPath.h"

namespace
{
	/** Fertiges Auto mit Aussehen. Fehlt es, fährt ASLVehicle mit dem Platzhalter. */
	const TCHAR* const CarClassPath = TEXT("/Game/SL/Vehicle/041_Fahrphysik/BP_Vehicle_Limousine.BP_Vehicle_Limousine_C");

	constexpr int32 MaxSpawnCount = 80;
	constexpr int32 CarsPerRow = 8;
	constexpr double SpawnDistanceCm = 800.0;
	constexpr double RowStepCm = 700.0;
	constexpr double ColumnStepCm = 350.0;

	APlayerController* FindPlayer(UWorld* World)
	{
		APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		if (Player == nullptr || Player->GetPawn() == nullptr)
		{
			UE_LOG(LogSLVehicle, Error, TEXT("Kein Spieler. Erst Play druecken"));
			return nullptr;
		}
		return Player;
	}

	ASLVehicle* FindDrivenCar(UWorld* World)
	{
		const APlayerController* const Player = FindPlayer(World);
		ASLVehicle* const Car = Player != nullptr ? Cast<ASLVehicle>(Player->GetPawn()) : nullptr;
		if (Player != nullptr && Car == nullptr)
		{
			UE_LOG(LogSLVehicle, Error, TEXT("Du sitzt in keinem Auto. Erst sl.Vehicle.Drive"));
		}
		return Car;
	}

	ASLVehicle* SpawnCar(UWorld& World, const FVector& RoadLocation, const FRotator& Rotation)
	{
		UClass* Class = nullptr;
		if (FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(CarClassPath))))
		{
			Class = FSoftClassPath(CarClassPath).TryLoadClass<ASLVehicle>();
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ASLVehicle* const Car = World.SpawnActor<ASLVehicle>(Class != nullptr ? Class : ASLVehicle::StaticClass(), RoadLocation, Rotation, Params);
		if (Car != nullptr)
		{
			Car->PlaceAt(RoadLocation, Rotation);
		}
		return Car;
	}

	/** Boden vor dem Spieler, dazu seine Blickrichtung ohne Neigung. */
	FTransform GetSpotAhead(const APlayerController& Player)
	{
		const APawn& Pawn = *Player.GetPawn();
		const FRotator Yaw(0.0, Player.GetControlRotation().Yaw, 0.0);
		const FVector Ahead = Pawn.GetActorLocation() + Yaw.RotateVector(FVector(SpawnDistanceCm, 0.0, 0.0));
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SLVehicleSpawn), false, &Pawn);
		const bool bFound = Pawn.GetWorld()->LineTraceSingleByChannel(Hit, Ahead + FVector(0.0, 0.0, 500.0), Ahead - FVector(0.0, 0.0, 2000.0), ECC_Visibility, Params);
		return FTransform(Yaw, bFound ? Hit.ImpactPoint : Ahead - FVector(0.0, 0.0, Pawn.GetDefaultHalfHeight()));
	}

	void RunSpawn(const TArray<FString>& Args, UWorld* World)
	{
		const APlayerController* const Player = FindPlayer(World);
		if (Player == nullptr)
		{
			return;
		}
		const int32 Count = FMath::Clamp(Args.IsEmpty() ? 1 : FCString::Atoi(*Args[0]), 1, MaxSpawnCount);
		const FTransform Spot = GetSpotAhead(*Player);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FVector Offset(Index / CarsPerRow * RowStepCm, (Index % CarsPerRow) * ColumnStepCm, 0.0);
			SpawnCar(*World, Spot.TransformPosition(Offset), Spot.Rotator());
		}
		UE_LOG(LogSLVehicle, Display, TEXT("%d Autos aufgestellt"), Count);
	}

	/** nullptr, wenn kein Auto ohne Fahrer da ist. */
	ASLVehicle* FindFreeCar(UWorld& World, const FVector& Location)
	{
		ASLVehicle* Nearest = nullptr;
		for (TActorIterator<ASLVehicle> It(&World); It; ++It)
		{
			const bool bCloser = Nearest == nullptr || FVector::DistSquared(It->GetActorLocation(), Location) < FVector::DistSquared(Nearest->GetActorLocation(), Location);
			if (It->GetController() == nullptr && It->GetSeats()->GetOccupant(USLSeatLayout::DriverSeat) == nullptr && bCloser)
			{
				Nearest = *It;
			}
		}
		if (Nearest == nullptr)
		{
			UE_LOG(LogSLVehicle, Error, TEXT("Kein freies Auto. Erst sl.Vehicle.Spawn"));
		}
		return Nearest;
	}

	void RunDrive(UWorld* World)
	{
		const APlayerController* const Player = FindPlayer(World);
		ACharacter* const Character = Player != nullptr ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
		ASLVehicle* const Car = Character != nullptr ? FindFreeCar(*World, Character->GetActorLocation()) : nullptr;
		if (Car != nullptr)
		{
			USLVehicleEntryComponent::FindOrAdd(*Character).EnterNow(*Car);
		}
	}

	void RunExit(UWorld* World)
	{
		const ASLVehicle* const Car = FindDrivenCar(World);
		const AActor* const Driver = Car != nullptr ? Car->GetSeats()->GetOccupant(USLSeatLayout::DriverSeat) : nullptr;
		if (USLVehicleEntryComponent* const Entry = Driver != nullptr ? Driver->FindComponentByClass<USLVehicleEntryComponent>() : nullptr)
		{
			Entry->Exit();
		}
	}

	void RunForeign(const TArray<FString>& Args, UWorld* World)
	{
		const APlayerController* const Player = FindPlayer(World);
		if (ASLVehicle* const Car = Player != nullptr ? FindFreeCar(*World, Player->GetPawn()->GetActorLocation()) : nullptr)
		{
			const bool bForeign = Args.IsEmpty() || FCString::Atoi(*Args[0]) != 0;
			Car->GetSeats()->SetForeign(bForeign);
			UE_LOG(LogSLVehicle, Display, TEXT("%s gehoert %s"), *Car->GetName(), bForeign ? TEXT("jemand anderem und ist verschlossen") : TEXT("dir"));
		}
	}

	void RunFlip(UWorld* World)
	{
		if (ASLVehicle* const Car = FindDrivenCar(World))
		{
			Car->PlaceAt(Car->GetActorLocation() + FVector(0.0, 0.0, 50.0), FRotator(0.0, Car->GetActorRotation().Yaw, 0.0));
		}
	}

	void RunTrack(UWorld* World)
	{
		const APlayerController* const Player = FindPlayer(World);
		if (Player == nullptr)
		{
			return;
		}
		// Etwas über dem vorhandenen Boden, damit beide Flächen nicht ineinander flimmern.
		const FTransform Spot = GetSpotAhead(*Player);
		const ASLTestTrack* const Track = World->SpawnActor<ASLTestTrack>(Spot.GetLocation() + FVector(0.0, 0.0, 5.0), Spot.Rotator());
		if (Track != nullptr)
		{
			SpawnCar(*World, Track->GetStraightStart().GetLocation(), Track->GetStraightStart().Rotator());
			UE_LOG(LogSLVehicle, Display, TEXT("Pruefstrecke steht. Einsteigen mit sl.Vehicle.Drive"));
		}
	}

	void RunCircle(UWorld* World)
	{
		ASLVehicle* const Car = FindDrivenCar(World);
		if (Car == nullptr)
		{
			return;
		}
		const TActorIterator<ASLTestTrack> Track(World);
		if (!Track)
		{
			UE_LOG(LogSLVehicle, Error, TEXT("Keine Pruefstrecke. Erst sl.Vehicle.Track oder L_Test_041 oeffnen"));
			return;
		}
		const FTransform Start = Track->GetCircleStart();
		Car->PlaceAt(Start.GetLocation(), Start.Rotator());
	}

	/** Schalter für ABS und Traktionshilfe des eigenen Autos. */
	void SetAid(const TArray<FString>& Args, UWorld* World, const TCHAR* Name, void (USLVehicleMovement::*Set)(bool))
	{
		const ASLVehicle* const Car = FindDrivenCar(World);
		if (Car == nullptr || Car->GetWheeledMovement() == nullptr)
		{
			return;
		}
		const bool bOn = Args.IsEmpty() || FCString::Atoi(*Args[0]) != 0;
		(Car->GetWheeledMovement()->*Set)(bOn);
		UE_LOG(LogSLVehicle, Display, TEXT("%s ist %s"), Name, bOn ? TEXT("an") : TEXT("aus"));
	}

	void RunAbs(const TArray<FString>& Args, UWorld* World)
	{
		SetAid(Args, World, TEXT("ABS"), &USLVehicleMovement::SetAbs);
	}

	void RunTc(const TArray<FString>& Args, UWorld* World)
	{
		SetAid(Args, World, TEXT("Traktionshilfe"), &USLVehicleMovement::SetTractionControl);
	}

	void RunStatus(UWorld* World)
	{
		const ASLVehicle* const Car = FindDrivenCar(World);
		if (Car == nullptr || Car->GetSim() == nullptr)
		{
			return;
		}
		const FSLVehicleState State = Car->GetSim()->GetState();
		UE_LOG(LogSLVehicle, Display, TEXT("%.1f km/h | %.0f U/min | Gang %d"), State.SpeedKmh, State.EngineRpm, State.Gear);
		if (const USLVehicleMovement* const Movement = Car->GetWheeledMovement())
		{
			const FSLVehicleReadout Readout = Movement->GetReadout();
			for (int32 Index = 0; Index < Readout.Wheels.Num(); ++Index)
			{
				const FSLWheelMotion& Wheel = Readout.Wheels[Index].Motion;
				const FSLSurfaceState& Surface = Movement->GetSurface(Index);
				UE_LOG(LogSLVehicle, Display, TEXT("  Rad %d: %.0f N, %.1f cm eingefedert, Schlupf %.0f %% vom besten, %s mit Reibwert %.2f"),
					Index, Wheel.LoadN, Wheel.TravelM * 100.0, Wheel.SlipShare * 100.0, *Surface.Type.ToString(), Surface.Friction);
			}
		}
	}

	const FAutoConsoleCommandWithWorldAndArgs SpawnCommand(
		TEXT("sl.Vehicle.Spawn"),
		TEXT("Stellt Autos vor den Spieler, Zahl von 1 bis 80"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSpawn));

	const FAutoConsoleCommandWithWorld DriveCommand(
		TEXT("sl.Vehicle.Drive"),
		TEXT("Setzt den Spieler ins naechste freie Auto"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunDrive));

	const FAutoConsoleCommandWithWorld ExitCommand(
		TEXT("sl.Vehicle.Exit"),
		TEXT("Steigt aus"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunExit));

	const FAutoConsoleCommandWithWorldAndArgs ForeignCommand(
		TEXT("sl.Vehicle.Foreign"),
		TEXT("Das naechste freie Auto gehoert jemand anderem: 1 ja, 0 nein"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunForeign));

	const FAutoConsoleCommandWithWorld FlipCommand(
		TEXT("sl.Vehicle.Flip"),
		TEXT("Stellt das eigene Auto wieder auf die Raeder"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunFlip));

	const FAutoConsoleCommandWithWorld TrackCommand(
		TEXT("sl.Vehicle.Track"),
		TEXT("Baut die Pruefstrecke mit 1 km Gerade und Kreis samt Auto"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunTrack));

	const FAutoConsoleCommandWithWorld CircleCommand(
		TEXT("sl.Vehicle.Circle"),
		TEXT("Stellt das eigene Auto auf den Kreis der Pruefstrecke"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunCircle));

	const FAutoConsoleCommandWithWorldAndArgs AbsCommand(
		TEXT("sl.Vehicle.Abs"),
		TEXT("Schaltet das ABS des eigenen Autos: 0 aus, 1 an"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunAbs));

	const FAutoConsoleCommandWithWorldAndArgs TcCommand(
		TEXT("sl.Vehicle.Tc"),
		TEXT("Schaltet die Traktionshilfe des eigenen Autos: 0 aus, 1 an"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunTc));

	const FAutoConsoleCommandWithWorld VehicleStatusCommand(
		TEXT("sl.Vehicle.Status"),
		TEXT("Schreibt Tempo, Motor und Raeder des eigenen Autos ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunStatus));
}

#endif
