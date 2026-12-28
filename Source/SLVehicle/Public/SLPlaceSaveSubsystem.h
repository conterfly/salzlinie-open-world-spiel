// Spielstand von Spieler und Fahrzeugen: wer steht oder fährt wo, und wie schnell.
// Ein gemeinsamer Block, damit Fahrzeug, Sitz und Tempo immer aus demselben Bild stammen (Modul 004).

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSaveable.h"
#include "Subsystems/WorldSubsystem.h"

#include "SLPlaceSaveSubsystem.generated.h"

class ACharacter;
class APlayerController;
class ASLVehicle;

/** Meldet sich selbst beim Speichersystem an und braucht keinen Tick. */
UCLASS()
class SLVEHICLE_API USLPlaceSaveSubsystem final : public UWorldSubsystem, public ISLSaveable
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	virtual FName GetSaveId() const override { return TEXT("PlayerAndVehicles"); }
	virtual void WriteSave(FArchive& Ar) override;

	/** Fahrzeuge, die der Stand nicht kennt, verschwinden. Fehlende stellt er neu auf. */
	virtual void ReadSave(FArchive& Ar, int32 Version) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FCarState
	{
		FGuid Guid;
		FName DefinitionId;
		FVector Location = FVector::ZeroVector;
		FQuat Rotation = FQuat::Identity;
		FVector Velocity = FVector::ZeroVector;
		FVector AngularVelocity = FVector::ZeroVector;
		bool bForeign = false;
		bool bForced = false;
	};

	struct FPlayerState
	{
		bool bValid = false;

		/** Mitte der Figur, auch wenn sie im Auto sitzt. */
		FVector Location = FVector::ZeroVector;
		double YawDeg = 0.0;
		FRotator View = FRotator::ZeroRotator;

		/** Ungültig heißt: zu Fuß. */
		FGuid Car;
		int32 Seat = INDEX_NONE;
	};

	static void Serialize(FArchive& Ar, FCarState& Car);
	static void Serialize(FArchive& Ar, FPlayerState& Player);

	APlayerController* GetPlayer() const;

	/** Figur des Spielers, auch wenn er gerade fährt. */
	static ACharacter* GetCharacter(const APlayerController& Player);

	FCarState Capture(const ASLVehicle& Car) const;
	FPlayerState Capture(const APlayerController& Player) const;

	void RestoreCars(const TArray<FCarState>& Cars) const;
	void RestorePlayer(APlayerController& Player, const FPlayerState& State) const;

	/** nullptr mit Meldung, wenn das Modell unbekannt ist oder nicht mehr fährt. */
	ASLVehicle* SpawnCar(const FCarState& State) const;
};
