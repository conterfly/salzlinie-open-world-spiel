// Montagen beim Ein- und Aussteigen, samt Motion Warping auf Türgriff und Sitz.
// Ohne Skeletal Mesh oder ohne Montage tut diese Klasse nichts, dann bewegt allein FSLEntryPoses die Figur.

#pragma once

#include "CoreMinimal.h"

class ACharacter;
class UAnimMontage;

class FSLEntryAnimation
{
public:
	/** Spielt den Abschnitt der Montage genau so lange. Fehlt der Abschnitt, läuft die Montage im Ganzen. */
	void Play(ACharacter& Character, UAnimMontage* Montage, FName Section, double Sec);

	void Stop(ACharacter& Character);

	/** true, solange eine Montage den Körper bewegt. Hände und Hüfte rückt der Code dann nur noch zurecht. */
	bool IsActive() const { return bActive; }

	/** true, wenn die Montage Root Motion hat. Dann bewegt Motion Warping die Figur und nicht der Code. */
	bool MovesRoot() const { return bMovesRoot; }

	/** Ziele für den Notify State „Motion Warping“, in der Welt. */
	static void SetTargets(ACharacter& Character, const FTransform& DoorHandle, const FTransform& Seat);

private:
	bool bActive = false;
	bool bMovesRoot = false;
};
