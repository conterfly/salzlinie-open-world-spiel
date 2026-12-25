// Native Gameplay Tags der Eingabe: 42 Aktionen und die Ablehnungsgründe beim Umbelegen.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace SLInputTags
{
	/** Bewegen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Move);

	/** Umsehen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Look);

	/** Springen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Jump);

	/** Sprinten */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sprint);

	/** Ducken */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Crouch);

	/** Interagieren */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interact);

	/** Deckung */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cover);

	/** Angreifen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Attack);

	/** Zielen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Aim);

	/** Nachladen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Reload);

	/** Ausweichen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dodge);

	/** Waffenrad */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(WeaponWheel);

	/** Nächste Waffe */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(NextWeapon);

	/** Vorherige Waffe */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(PrevWeapon);

	/** Spezialfähigkeit */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Special);

	/** Handy */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Phone);

	/** Figur wechseln */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(CharacterWheel);

	/** Kamera wechseln */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(CameraMode);

	/** Nach hinten sehen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(LookBehind);

	/** Karte */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Map);

	/** Pause */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pause);

	/** Taschenlampe */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Flashlight);

	/** Waffe wegstecken */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Holster);

	/** Schulter wechseln */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SwapShoulder);

	/** Gas geben */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Throttle);

	/** Bremsen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Brake);

	/** Lenken */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Steer);

	/** Handbremse */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Handbrake);

	/** Hupen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Horn);

	/** Scheinwerfer */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Headlights);

	/** Nächster Sender */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(RadioNext);

	/** Gewicht verlagern */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Lean);

	/** Nase heben und senken */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pitch);

	/** Rollen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Roll);

	/** Gieren */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Yaw);

	/** Fahrwerk */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(LandingGear);

	/** Auf- und abtauchen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SwimVertical);

	/** Auswahl bewegen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Navigate);

	/** Bestätigen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Confirm);

	/** Zurück */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Back);

	/** Vorheriger Reiter */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TabPrev);

	/** Nächster Reiter */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TabNext);

	/** Taste ist schon belegt. */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_Conflict);

	/** Taste passt nicht zum Gerät oder zur Art der Aktion. */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_WrongKey);
}
