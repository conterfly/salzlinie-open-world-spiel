// Setzt den Spieler an einen Ort: erst laden lassen, dann den Boden suchen, dann umsetzen.

#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class AActor;
class APlayerController;
class UWorld;

/** Sitzt die Figur im Auto, springt das Auto mit. */
class SLCORE_API FSLDebugTeleporter
{
public:
	/** So lange wartet der Sprung auf Weltzellen, die noch laden. */
	static constexpr double MaxWaitSec = 8.0;

	/** So viel Umgebung lädt vor dem Sprung. */
	static constexpr float PreloadRadiusCm = 30000.0f;

	/** Ein neuer Sprung ersetzt einen wartenden. */
	void Start(UWorld& World, const FVector& Location, const FRotator& View);

	/** Einmal je Bild, solange IsWaiting gilt. */
	void Update(double NowSec);

	bool IsWaiting() const { return bWaiting; }

	/** Ergebnis des letzten Sprungs. */
	bool WasSuccessful() const { return bSuccessful; }

	/** Wen ein Sprung bewegt: das Auto, in dem die Figur sitzt, sonst die Figur. nullptr ohne Figur. */
	static AActor* FindMover(const APlayerController& Player);

private:
	void Finish(APlayerController& Player);

	TWeakObjectPtr<UWorld> TargetWorld;
	FVector TargetLocation = FVector::ZeroVector;
	FRotator TargetView = FRotator::ZeroRotator;
	double StartSec = 0.0;
	bool bWaiting = false;
	bool bSuccessful = false;
};
