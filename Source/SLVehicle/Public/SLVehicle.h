// Basis aller Fahrzeuge: Körper, Sitze, Aussehen, Eingaben, Kamera und Meldung von Aufprällen.
// Autos, LKW und Motorräder fahren mit USLVehicleMovement. Boote und Flugzeuge ersetzen es durch eine eigene Fahrsimulation.

#pragma once

#include "CoreMinimal.h"
#include "Debug/SLDebugInfo.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/SLInteractable.h"
#include "SLImpactFilter.h"
#include "UObject/SoftObjectPtr.h"

#include "SLVehicle.generated.h"

class ASLPlayerController;
class ISLVehicleSim;
class USkeletalMeshComponent;
class USLSeatLayout;
class USLVehicleHull;
class USLVehicleMovement;
class USLVehiclePhys;
class USLVehiclePlaceholder;
class USLVehicleSeatComponent;
struct FInputActionValue;

UCLASS(Config = Game)
class SLVEHICLE_API ASLVehicle : public APawn, public ISLInteractable, public ISLDebugInfo
{
	GENERATED_BODY()

public:
	/** Name der Fahrphysik. Fahrzeuge ohne Räder lassen sie mit DoNotCreateDefaultSubobject weg. */
	static const FName MovementName;

	explicit ASLVehicle(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void PostActorCreated() override;
	virtual void PreRegisterAllComponents() override;
	virtual void BeginPlay() override;
#if WITH_EDITOR
	virtual void PostEditImport() override;
#endif
	virtual void PawnClientRestart() override;
	virtual void UnPossessed() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved,
		FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit) override;

	/** Eine Figur steht nah genug und darf einsteigen. */
	virtual bool CanInteract(AActor* Actor) const override;
	virtual void BeginInteract(AActor* Actor) override;
	virtual FText GetPrompt() const override;

	/** Tempo, Motor und eine Zeile je Rad. */
	virtual void AddDebugLines(TArray<FString>& OutLines) const override;

	/** Tauscht die Kennwerte, z. B. nach einem Umbau. Das Auto steht danach. */
	void ApplyPhys(const USLVehiclePhys& NewPhys);

	/** Aus PhysAsset. Fehlt das Asset, gelten die Standardwerte aus dem Code. nullptr ohne Räder. */
	const USLVehiclePhys* GetPhys() const { return Phys; }

	/** Fahrsimulation, gleich welcher Art. nullptr, wenn das Fahrzeug keine hat. */
	ISLVehicleSim* GetSim() const;

	/** nullptr bei Fahrzeugen ohne Räder. */
	USLVehicleMovement* GetWheeledMovement() const { return Movement; }

	USLVehicleHull* GetHull() const { return Hull; }

	/** Immer vorhanden, auch ohne Asset. */
	USLVehicleSeatComponent* GetSeats() const { return Seats; }
	USkeletalMeshComponent* GetMesh() const { return Mesh; }
	USLVehiclePlaceholder* GetPlaceholder() const { return Placeholder; }

	/** Stellt das Fahrzeug hier auf die Räder. Der Ort liegt auf der Straße unter der Mitte des Radstands. */
	void PlaceAt(const FVector& RoadLocation, const FRotator& Rotation);

	/** Setzt Lage und Tempo aus einem Spielstand. Das Auto fährt ohne Ruck weiter. */
	void Restore(const FTransform& Transform, const FVector& Velocity, const FVector& AngularVelocity);

	/** Unterscheidet Fahrzeuge im Spielstand (Modul 004). Immer gültig, sobald das Spiel läuft. */
	const FGuid& GetSaveGuid() const { return SaveGuid; }

	/** Nur für Autos, die ein Spielstand neu aufstellt. */
	void SetSaveGuid(const FGuid& NewGuid) { SaveGuid = NewGuid; }

	/** Fahrzeugmodell aus Modul 006, z. B. Vehicle.Limousine. */
	virtual FName GetDefinitionId() const { return DefinitionId; }

	/** So weit ist das Lenkrad nach rechts gedreht. 0 bei Fahrzeugen ohne Räder. */
	double GetSteeringWheelDeg() const;

	/** Beim Aussteigen gilt keine Eingabe des Spielers mehr, das Auto rollt aus. */
	void SetControlsLocked(bool bLocked);

	/** Zieht die Handbremse, bis wieder jemand fährt. */
	void Park();

	/** Tempo eines Punktes unmittelbar vor dem Aufprall in cm/s. */
	virtual FVector GetVelocityBeforeImpact(const FVector& WorldPoint) const;

protected:
	/** Kennwerte, nach denen dieses Fahrzeug fährt. nullptr, wenn sie fehlen. */
	virtual const USLVehiclePhys* FindPhys();

	/** Sitze und Türen. nullptr, wenn sie fehlen. */
	virtual const USLSeatLayout* FindSeatLayout();

private:
	void LoadPhys();
	void LoadSeats();
	void CheckMesh() const;

	void HandleThrottle(const FInputActionValue& Value);
	void HandleBrake(const FInputActionValue& Value);
	void HandleSteer(const FInputActionValue& Value);
	void HandleHandbrake(const FInputActionValue& Value);
	void HandleInteract();

	/** Aus, Abblendlicht, Fernlicht und wieder von vorn. */
	void HandleHeadlights();

	/** Fokus verloren oder ausgestiegen: Alle Pedale loslassen. */
	void ReleaseControls();
	void SendInput();

	/** Spieler am eigenen Rechner, sonst nullptr. */
	ASLPlayerController* GetLocalPlayer() const;

	/** Aus DefaultGame.ini. Jedes Fahrzeug-Blueprint trägt hier die ID seiner USLVehicleDef ein, damit ein Spielstand es wiederfindet. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "SL|Vehicle")
	FName DefinitionId;

	/** Kopien im Editor bekommen eine eigene Kennung, Play in Editor behält sie. */
	UPROPERTY(VisibleAnywhere, NonPIEDuplicateTransient, TextExportTransient, Category = "SL|Vehicle")
	FGuid SaveGuid;

	/** Aus DefaultGame.ini. Jedes Fahrzeug-Blueprint trägt hier seine eigenen Kennwerte ein. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "SL|Vehicle")
	TSoftObjectPtr<USLVehiclePhys> PhysAsset;

	/** Aus DefaultGame.ini. Sitze, Türen und Zeiten beim Ein- und Aussteigen. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "SL|Vehicle")
	TSoftObjectPtr<USLSeatLayout> SeatLayoutAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLVehiclePhys> Phys;

	UPROPERTY(Transient)
	TObjectPtr<const USLSeatLayout> SeatLayout;

	UPROPERTY(VisibleAnywhere, Category = "SL|Vehicle")
	TObjectPtr<USLVehicleHull> Hull;

	/** Nur Aussehen. Anstoßen tut der Körper aus Hull. */
	UPROPERTY(VisibleAnywhere, Category = "SL|Vehicle")
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "SL|Vehicle")
	TObjectPtr<USLVehiclePlaceholder> Placeholder;

	UPROPERTY(VisibleAnywhere, Category = "SL|Vehicle")
	TObjectPtr<USLVehicleSeatComponent> Seats;

	UPROPERTY(VisibleAnywhere, Category = "SL|Vehicle")
	TObjectPtr<USLVehicleMovement> Movement;

	FSLImpactFilter Impacts;

	float Gas01 = 0.0f;
	float Brake01 = 0.0f;
	float Steer = 0.0f;
	float Handbrake01 = 0.0f;

	bool bControlsLocked = false;

	/** Damit beim Aussteigen nur weggenommen wird, was das Fahrzeug selbst aufgelegt hat. */
	bool bPlayerSettled = false;
};
