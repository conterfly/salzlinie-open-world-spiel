// Native Gameplay Tags. Spätere Module ergänzen hier nur Tags, die mehrere Module kennen müssen.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace SLTags
{
	// Ereignisse aus Master 4.3

	/** Volle Spielstunde. Payload: FSLHourPayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Time_HourChanged);

	/** Neues Wetter. Payload: FSLWeatherState */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weather_Changed);
	/** Der Schall eines Blitzes ist angekommen. Payload: FSLThunderPayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Weather_Thunder);

	/** Figurenwechsel. Payload: FSLCharacterPayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Character_Switched);

	/** Spieler ist eingestiegen. Payload: FSLVehiclePayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Vehicle_Entered);

	/** Spieler ist ausgestiegen. Payload: FSLVehiclePayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Vehicle_Exited);

	/** Aufprall eines Fahrzeugs. Payload: FSLHitInfo */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Vehicle_Impact);

	/** Schaden angewendet. Payload: FSLHitInfo */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Damage_Applied);

	/** Oberbegriff für alle Ereignisse zu Taten. Wird selbst nie gesendet. */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crime);

	/** Tat begangen. Payload: FSLCrimeEvent */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crime_Committed);

	/** Tat beobachtet. Payload: FSLCrimeEvent */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Crime_Witnessed);

	/** Neue Fahndungsstufe. Payload: FSLWantedPayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Wanted_LevelChanged);

	/** Spieler festgenommen. Payload: FSLCrimeEvent */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Law_Arrested);

	/** Kontobewegung. Payload: FSLMoneyPayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Money_Changed);

	/** Mission hat einen neuen Zustand. Payload: FSLMissionPayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Mission_StateChanged);

	/** Speichern beendet. Payload: FSLSavePayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Save_Completed);

	// Weitere Ereignisse

	/** Kurze Meldung an den Spieler, z. B. „Kein Platz“ (Modul 050). Anzeigen soll sie Modul 097. Payload: FSLMessagePayload */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_UI_Message);

	// Taten, Wert von FSLCrimeEvent::Type. Modul 061 ergänzt die übrigen

	/** Fremdes Fahrzeug genommen (Modul 050). */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Crime_VehicleTheft);

	// Untergrund (Modul 009), Wert von FSLSurfaceState::Type

	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Surface_Asphalt);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Surface_Concrete);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Surface_Cobble);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Surface_Gravel);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Surface_Grass);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Surface_Dirt);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Surface_Sand);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Surface_Mud);

	// Kameramodi (Modul 029) für ISLCameraDirector

	/** Zu Fuß. Gilt immer, wenn kein anderer Modus auf dem Stapel liegt. */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_OnFoot);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_Vehicle);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_Aim);
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_Interior);

	/** Kamera steht still, bis der Modus endet oder eine Filmkamera übernimmt. */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Camera_Cinematic);

	/** Grund für Geld und Fahndung aus dem Debug-Menü (Modul 007). */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Debug);
}
