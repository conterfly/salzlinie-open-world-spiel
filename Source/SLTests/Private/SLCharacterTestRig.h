// Messstand für die laufende Figur (Module 031 und 034): kleine Welt mit Boden und einem Spieler mit echten Tasten.

#pragma once

#include "CoreMinimal.h"
#include "SLTestPlayer.h"

class ASLCharacter;
class FAutomationTestBase;
class UPhysicalMaterial;
class USLCharacterMovement;
class USLPlaceholderBody;

/** Erst Boden anlegen, dann Spawn. Die Figur schaut nach +X, das ist auch vorn für den Stick. */
class FSLCharacterTestRig
{
public:
	static constexpr double FrameSec = 0.01;

	/** Ausschlag des Sticks je Gangart */
	static constexpr double WalkStick01 = 0.4;
	static constexpr double JogStick01 = 1.0;

	FSLCharacterTestRig();

	/** Physical Material aus Modul 009, z. B. für Sand. nullptr, wenn es fehlt. */
	static UPhysicalMaterial* LoadSurface(const TCHAR* Name);

	/** Quader mit der Oberkante von FromX bis ToX. Verschiedene Höhen ergeben eine Rampe. */
	void AddGround(double FromX, double FromZ, double ToX, double ToZ, const TCHAR* Surface = TEXT("Asphalt"), double HalfWidthCm = 500.0) const;

	/** Stellt die Figur auf den Boden. false mit Testfehler, wenn etwas fehlt. */
	bool Spawn(FAutomationTestBase& Test, const FVector& Ground);

	/** Wie Spawn, aber nur mit den Aufnahmen aus Modul 034. false mit Testfehler, wenn sie fehlen. */
	bool SpawnWithMotion(FAutomationTestBase& Test, const FVector& Ground);

	/** Ein Frame. Der Stick zeigt nach vorn, negativ nach hinten. */
	void MoveFrame(double Stick01) { MoveFrame(FVector2D(0.0, Stick01)); }

	/** Y ist vorn, X rechts. Die Welt tickt nicht von selbst. */
	void MoveFrame(const FVector2D& Stick);

	void Move(double Stick01, double Seconds);

	void SetSprint(bool bOn);
	void PressJump();
	void ReleaseJump();

	/** Mittleres Tempo auf der nächsten Strecke in cm/s. */
	double MeasureSpeed(double Stick01, double DistanceCm);

	UWorld& GetWorld() const;
	ASLCharacter& GetCharacter() const { return *Character; }
	USLCharacterMovement& GetMovement() const;
	const USLPlaceholderBody& GetBody() const;

	FVector GetFeet() const;
	double GetSpeed() const;

private:
	FSLTestPlayer Player;

	/** Gehört der Testwelt. */
	ASLCharacter* Character = nullptr;
};
