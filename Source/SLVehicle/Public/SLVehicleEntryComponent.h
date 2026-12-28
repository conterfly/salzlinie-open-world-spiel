// Ablauf beim Ein- und Aussteigen. Hängt an der Figur und entsteht, wenn sie das erste Mal ein Fahrzeug benutzt.
// Kennt die Klasse der Figur nicht, nur ACharacter und ISLPosable.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SLEntryTypes.h"
#include "SLEventHandle.h"
#include "Templates/SharedPointer.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "SLVehicleEntryComponent.generated.h"

class ACharacter;
class AController;
class ASLVehicle;
class USLSeatLayout;
class USLVehicleSeatComponent;
struct FGameplayTag;
struct FInstancedStruct;
struct FSLEntryMotion;
struct FSLEntryStep;

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLVehicleEntryComponent final : public UActorComponent
{
	GENERATED_BODY()

public:
	USLVehicleEntryComponent();

	static USLVehicleEntryComponent& FindOrAdd(ACharacter& Character);

	/** true, wenn diese Figur jetzt einsteigen dürfte: Auto steht, Fahrersitz frei, nah genug. Ob neben den Türen Platz ist, zeigt erst Enter. */
	static bool CanEnter(const ASLVehicle& Vehicle, const ACharacter& Character);

	/** Läuft zur Tür und steigt ein. false, wenn das nicht geht. Ohne Platz bekommt der Spieler eine Meldung. */
	bool Enter(ASLVehicle& NewVehicle);

	/** Sitzt sofort am Steuer, ohne Ablauf. Für Konsole, Tests und Spielstände. */
	bool EnterNow(ASLVehicle& NewVehicle);

	/** Steigt aus. Weg und Tempo entscheiden, ob durch die Tür, durchs Fenster oder mit einem Sprung. */
	bool Exit();

	/** Bricht das Einsteigen ab. Wer schon halb im Auto ist, steigt wieder aus. Am Steuer und beim Aussteigen ohne Wirkung. */
	void Abort();

	/** Beendet jeden Ablauf sofort, auch am Steuer. Die Figur steht frei, wo sie gerade ist, und der Spieler steuert sie. Für das Laden. */
	void LeaveNow();

	UFUNCTION(BlueprintPure, Category = "SL|Entry")
	ESLEntryPhase GetPhase() const { return Phase; }

	/** Gilt nur in der Phase Exit. */
	ESLExitKind GetExitKind() const { return ExitKind; }

	/** nullptr zu Fuß. */
	ASLVehicle* GetVehicle() const { return Vehicle.Get(); }

	/** Tür, durch die es gerade geht, Stelle in USLSeatLayout::Doors. */
	int32 GetDoor() const { return Door; }

	/** Hand am Griff, 0 ist links. */
	int32 GetDoorHand() const;

	/** true, solange die Hand den Türgriff festhält. */
	bool IsHandOnDoor() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Abschnitte beim Aussteigen. */
	enum class EExitStage : uint8
	{
		/** Der Ablauf folgt einer festen Bewegung. */
		Move,

		/** Gestürzt, rollt aus. */
		Tumble,

		GetUp
	};

	ACharacter& GetCharacter() const;
	USLVehicleSeatComponent& GetSeats() const;
	const USLSeatLayout& GetLayout() const;

	// ---- Beginn und Ende ----

	/** Belegt die Sitze und merkt sich das Auto. */
	void Claim(ASLVehicle& NewVehicle, int32 NewDoor);

	/** Ab hier bewegt diese Komponente die Figur statt ihrer eigenen Bewegung. */
	void TakeOver(double DoorLimitDeg, const FVector& StandFeet);

	/** Gibt Figur, Sitz und Tür frei. Danach läuft die Figur wieder normal. */
	void Release();

	/** Figur neben oder auf dem Auto, Spieler steuert sie wieder. */
	void FinishExit();

	void BeginPhase(ESLEntryPhase NewPhase);

	/** Ab hier fährt die Figur mit dem Auto mit. */
	void Board();
	void Unboard();

	// ---- Phasen ----

	void TickApproach();
	void BeginOpen();
	void TickOpen(double DeltaTime);
	void BeginSeated();
	void TickMove(double DeltaTime);
	void TickExit(double DeltaTime);
	void BeginTumble();
	void TickTumble(double DeltaTime);

	/** Wählt den Weg nach draußen. false, wenn es gerade keinen gibt. */
	bool ChooseExit();
	bool ChooseDoor(bool bNeedsGround);
	bool ChooseClimb();

	/** Haltung beim Aussteigen durch die Tür, das Einsteigen rückwärts. */
	FSLEntryStep MakeDoorExit(double Time01) const;

	/** Bewegt Figur, Tür und Haltung an diese Stelle. */
	void Apply(const FSLEntryStep& Step, double DeltaTime);

	/** Rollt das Auto weiter als erlaubt oder zu schnell? */
	bool HasMoved() const;

	/** Auto weg oder Zeit abgelaufen. true, wenn der Ablauf damit zu Ende ist. */
	bool CheckEnd();

	void HandleDamage(FGameplayTag Tag, const FInstancedStruct& Payload);
	void SendVehicleEvent(const FGameplayTag& Tag, ASLVehicle& Car) const;
	void SendTheft() const;
	void ShowNoRoom() const;

	/** Beim Ein- und Aussteigen ist die Figur weder draußen noch am Steuer. So ein Stand wäre nicht ladbar. */
	void UpdateSaveLock() const;

	/** Übergibt die Steuerung und lässt den Blick, wo er war. */
	static void Possess(AController& Controller, APawn& Pawn);

	TWeakObjectPtr<ASLVehicle> Vehicle;

	/** Spieler oder KI. Merkt sich, wer nach einem zerstörten Auto die Figur zurückbekommt. */
	TWeakObjectPtr<AController> Driver;

	ESLEntryPhase Phase = ESLEntryPhase::None;
	ESLExitKind ExitKind = ESLExitKind::Door;
	EExitStage ExitStage = EExitStage::Move;

	int32 Door = 0;
	double PhaseSec = 0.0;

	/** Dauer von OpenDoor, bei einem fremden Auto länger. */
	double OpenSec = 0.0;

	/** Fußweg zur Tür, letzter Punkt ist der Platz vor dem Griff. */
	TArray<FVector> Route;

	/** Lage des Autos beim Start, um ein Wegrollen zu merken. */
	FVector StartLocation = FVector::ZeroVector;

	/** Der Spieler hat die Richtungstaste seit dem Einsteigen einmal losgelassen. Ab dann bricht sie ab. */
	bool bStickReleased = false;

	/** Es geht hinaus. Slide läuft dann rückwärts. */
	bool bLeaving = false;

	/** Die Figur saß am Steuer. Bei einem abgebrochenen Einstieg nicht. */
	bool bDrove = false;

	bool bBoarded = false;

	/** Zustand der laufenden Bewegung, nur im Modul bekannt. */
	TSharedPtr<FSLEntryMotion> Motion;

	FSLEventHandle DamageHandle;
};
