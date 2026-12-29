// Fahrphysik eines Fahrzeugs mit Rädern. Einzige Stelle, die das experimentelle Chaos-Plugin kennt (Modul 041, Sonderfälle).
// Chaos liefert Körper, Kollision und Takt. Räder, Antrieb und Lenkung rechnet FSLVehicleDynamics im Physik-Schritt.

#pragma once

#include "ChaosWheeledVehicleMovementComponent.h"
#include "CoreMinimal.h"
#include "Interfaces/SLVehicleSim.h"
#include "SLEventHandle.h"
#include "SLTypes.h"
#include "SLVehicleExchange.h"
#include "SLVehicleSpec.h"

#include "SLVehicleMovement.generated.h"

class USLVehiclePhys;
struct FGameplayTag;
struct FInstancedStruct;

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLVehicleMovement : public UChaosWheeledVehicleMovementComponent, public ISLVehicleSim
{
	GENERATED_BODY()

public:
	explicit USLVehicleMovement(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Übernimmt neue Kennwerte. Ein schon fahrendes Auto steht danach. */
	void ApplyPhys(const USLVehiclePhys& NewPhys);

	virtual void SetInput(FSLVehicleInput Input) override;
	virtual FSLVehicleState GetState() const override;

	/** Schaden (048) und Tuning. Gilt ab dem nächsten Bild. */
	void SetCondition(const FSLVehicleCondition& NewCondition) { Condition = NewCondition; }
	const FSLVehicleCondition& GetCondition() const { return Condition; }

	/** Eingaben, die gerade gelten. */
	const FSLVehicleInput& GetInput() const { return Wish; }

	/** Stellt den Motor ab oder an. Tank (042) und Schaden (048) benutzen das. */
	void SetEngineOn(bool bOn);
	bool IsEngineOn() const { return bEngineOn; }

	/** Füllstand für GetState. Ohne Tank bleibt er voll. */
	void SetFuel01(float NewFuel01) { Fuel01 = NewFuel01; }

	void SetAbs(bool bOn) { bAbs = bOn; }
	void SetTractionControl(bool bOn) { bTractionControl = bOn; }
	bool HasAbs() const { return bAbs; }
	bool HasTractionControl() const { return bTractionControl; }

	/** Räder, Motor und Lenkung nach dem letzten Physik-Schritt. */
	FSLVehicleReadout GetReadout() const { return Exchange->GetReadout(); }

	/** Untergrund unter einem Rad, für Ton und Spuren. */
	const FSLSurfaceState& GetSurface(int32 Wheel) const { return Surfaces[Wheel]; }

	const FSLVehicleSpec& GetSpec() const { return Spec; }

	/** Tempo eines Punktes vor dem laufenden Physik-Schritt in cm/s. Beim Aufprall ist es danach schon weg. */
	FVector GetVelocityBeforeStep(const FVector& WorldPoint) const;

	/** Hält das Auto an Ort und Stelle an, Räder und Motor eingeschlossen. Nach jedem Versetzen aufrufen. */
	void ResetMotion() { ResetMotion(FVector::ZeroVector, FVector::ZeroVector); }

	/** Lässt das Auto mit diesem Tempo weiterfahren, die Räder rollen schon mit. In cm/s und Radiant je Sekunde. */
	void ResetMotion(const FVector& Velocity, const FVector& AngularVelocity);

	/** false, solange das Auto steht und die Physik es nicht rechnet. */
	bool IsAwake() const;

	virtual float GetSuspensionOffset(int WheelIndex) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual TUniquePtr<Chaos::FSimpleWheeledVehicle> CreatePhysicsVehicle() override;
	virtual void SetupVehicleMass() override;
	virtual void FixupSkeletalMesh() override;
	virtual void UpdateState(float DeltaTime) override;
	virtual void ProcessSleeping(const FControlInputs& ControlInputs) override;

private:
	void AddWheel(const TSubclassOf<UChaosVehicleWheel>& Class, const FName& Bone);
	void SetMassProperties(FBodyInstance* Body);

	/** true, wenn die Kamera so weit weg ist, dass gröbere Schritte genügen. */
	bool IsFar() const;

	void UpdateSurfaces(const FSLVehicleReadout& Readout);

	/** Meldet die Spur der Räder an ISLGroundTracks. */
	void LeaveTracks(const FSLVehicleReadout& Readout);

	/** Meldet jedes Rad mit Bodenkontakt an ISLEffects: Rauch, Staub und Gischt. */
	void StirGround(const FSLVehicleReadout& Readout);
	void UpdateSleep(const FSLVehicleReadout& Readout, float DeltaTime);
	void SendOrders(const FSLVehicleReadout& Readout);

	/** Kräfte und Reibkreis je Rad, wenn sl.Vehicle.Debug an ist. */
	void DrawWheels(const FSLVehicleReadout& Readout) const;

	void HandleWeather(FGameplayTag Tag, const FInstancedStruct& Payload);

	UPROPERTY(Transient)
	TObjectPtr<const USLVehiclePhys> Phys;

	FSLVehicleSpec Spec;
	TSharedRef<FSLVehicleExchange> Exchange;

	FSLVehicleInput Wish;
	FSLVehicleCondition Condition;
	FVector WindMs = FVector::ZeroVector;
	FSLEventHandle WeatherHandle;

	UPROPERTY(Transient)
	TArray<FSLSurfaceState> Surfaces;

	/** Material unter jedem Rad bei der letzten Abfrage. Wechselt es, wird sofort neu gefragt. */
	TArray<TWeakObjectPtr<UPhysicalMaterial>, TInlineAllocator<4>> SurfaceMaterials;

	/** Bis hierhin ist die Spur jedes Rades schon gemeldet. Leer, solange es in der Luft ist. */
	TArray<TOptional<FVector>, TInlineAllocator<4>> TrackEnds;

	/** Weg jedes Rades bis dahin, für das Profil in der Spur. */
	TArray<double, TInlineAllocator<4>> RolledCm;

	/** Zählt durch, welches Rad als nächstes nach seinem Untergrund fragt. */
	int32 SurfaceTurn = 0;

	uint32 ResetCount = 0;
	double ResetForwardMs = 0.0;

	/** So lange steht das Auto schon still. */
	float StillSec = 0.0f;

	float Fuel01 = 1.0f;
	bool bEngineOn = true;
	bool bAbs = true;
	bool bTractionControl = true;
	bool bFar = false;
};
