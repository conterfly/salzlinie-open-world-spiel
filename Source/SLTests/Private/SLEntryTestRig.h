// Messstand fürs Ein- und Aussteigen (Modul 050): Straße, Auto, Figur und ein Spieler mit echten Tasten in einer Welt.

#pragma once

#include "CoreMinimal.h"
#include "SLEntryTypes.h"
#include "SLTestPlayer.h"
#include "SLVehicleTestRig.h"
#include "UObject/StrongObjectPtr.h"

class APawn;
class ASLCharacter;
class ASLVehicle;
class FAutomationTestBase;
class USLTestListener;
class USLVehicleEntryComponent;
struct FGameplayTag;

/** Das Auto steht am Nullpunkt und schaut nach +X, seine Fahrertür liegt bei -Y. */
class FSLEntryTestRig
{
public:
	/** Wird beim Ablauf in jedem Bild nachgemessen. */
	struct FReading
	{
		double Seconds = 0.0;

		/** Größter Weg der Figur in einem Bild, vom Auto aus gesehen. Ein Teleport wäre viel größer als jeder Schritt. */
		double MaxStepCm = 0.0;

		/** Bilder, in denen die Hand den Griff hält, und davon die mit höchstens 2 cm Abstand. */
		int32 GripCount = 0;
		int32 CloseGripCount = 0;
		double MaxGripCm = 0.0;

		/** Alle Phasen in ihrer Reihenfolge, jede einmal. */
		TArray<ESLEntryPhase> Phases;

		double GetCloseGripPct() const { return GripCount > 0 ? 100.0 * CloseGripCount / GripCount : 0.0; }
	};

	static constexpr double FrameSec = 0.01;

	/** Straße von LengthM. */
	explicit FSLEntryTestRig(double LengthM = 200.0);

	/** Stellt Auto und Figur auf. FeetCm ist der Platz der Figur auf der Straße, sie schaut zum Auto. false mit Testfehler, wenn etwas fehlt. */
	bool Spawn(FAutomationTestBase& Test, const FVector& FeetCm);

	/** Mauer entlang des ganzen Autos mit diesem Abstand zum Blech. Side -1 ist links. */
	AActor* AddSideWall(double Side, double GapCm);

	/** Platz vor dieser Tür, 0 ist die Fahrertür. */
	FVector GetStandCm(int32 Door = 0) const;

	/** Stellt die Figur um, sie schaut danach zum Auto. */
	void PlaceCharacter(const FVector& FeetCm);

	/** Drückt einmal die Taste zum Interagieren. */
	void PressInteract();

	/** Ein Bild. Forward01 drückt die Figur in Blickrichtung. */
	void Tick(double Forward01 = 0.0);
	void Run(double Seconds);

	/** Läuft bis zu dieser Phase oder MaxSec und misst dabei. */
	FReading RunUntil(ESLEntryPhase Phase, double MaxSec = 15.0);

	/** Einsteigen ab Tastendruck bis zur Kontrolle. */
	FReading Enter();

	/** Aussteigen ab Tastendruck, bis der Spieler die Figur wieder steuert. */
	FReading Exit();

	/** Setzt die Figur ohne Ablauf ans Steuer. */
	bool EnterNow();

	/** Gibt mit der Taste Gas, bis das Auto dieses Tempo hat. false, wenn es das nicht erreicht. */
	bool DriveTo(double Kmh);

	/** Zählt ab jetzt dieses Ereignis. */
	USLTestListener* Listen(const FGameplayTag& Tag);

	/** Abstand der gezeichneten Hüfte zum Fahrersitz. */
	double GetSeatGapCm() const;

	/** Steht die Figur auf eigenen Füßen neben dem Auto, gesteuert vom Spieler? Schreibt Testfehler. */
	bool TestOnFoot(FAutomationTestBase& Test, const TCHAR* What) const;

	/** true, wenn der Spieler das Auto steuert. */
	bool IsDriving() const;

	FSLVehicleTestRig& GetRoad() { return Road; }
	ASLVehicle& GetCar() const { return *Car; }
	ASLCharacter& GetCharacter() const { return *Character; }
	ESLEntryPhase GetPhase() const;

	/** nullptr, solange die Figur noch nie eingestiegen ist. */
	USLVehicleEntryComponent* GetEntry() const;

private:
	void Measure(FReading& Reading, FVector& LastCm) const;

	/** Zu Fuß und im Auto gelten andere Tasten. Übernimmt sie, sobald der Spieler gewechselt hat. */
	void ApplyChangedContexts();

	/** Steht vor dem Spieler, damit ihre Welt länger lebt. */
	FSLVehicleTestRig Road;
	FSLTestPlayer Player;
	TArray<TStrongObjectPtr<USLTestListener>> Listeners;

	/** Gehören der Testwelt. */
	ASLVehicle* Car = nullptr;
	ASLCharacter* Character = nullptr;
	const APawn* LastPawn = nullptr;
};
