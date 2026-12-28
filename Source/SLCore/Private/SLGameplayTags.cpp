#include "SLGameplayTags.h"

namespace SLTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Time_HourChanged, "SL.Event.Time.HourChanged", "Volle Spielstunde. Payload: FSLHourPayload");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weather_Changed, "SL.Event.Weather.Changed", "Neues Wetter. Payload: FSLWeatherState");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Weather_Thunder, "SL.Event.Weather.Thunder", "Donner ist angekommen. Payload: FSLThunderPayload");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Character_Switched, "SL.Event.Character.Switched", "Figurenwechsel. Payload: FSLCharacterPayload");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Vehicle_Entered, "SL.Event.Vehicle.Entered", "Spieler ist eingestiegen. Payload: FSLVehiclePayload");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Vehicle_Exited, "SL.Event.Vehicle.Exited", "Spieler ist ausgestiegen. Payload: FSLVehiclePayload");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Vehicle_Impact, "SL.Event.Vehicle.Impact", "Aufprall eines Fahrzeugs. Payload: FSLHitInfo");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Damage_Applied, "SL.Event.Damage.Applied", "Schaden angewendet. Payload: FSLHitInfo");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crime, "SL.Event.Crime", "Oberbegriff, wird nie gesendet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crime_Committed, "SL.Event.Crime.Committed", "Tat begangen. Payload: FSLCrimeEvent");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Crime_Witnessed, "SL.Event.Crime.Witnessed", "Tat beobachtet. Payload: FSLCrimeEvent");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Wanted_LevelChanged, "SL.Event.Wanted.LevelChanged", "Neue Fahndungsstufe. Payload: FSLWantedPayload");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Law_Arrested, "SL.Event.Law.Arrested", "Spieler festgenommen. Payload: FSLCrimeEvent");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Money_Changed, "SL.Event.Money.Changed", "Kontobewegung. Payload: FSLMoneyPayload");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Mission_StateChanged, "SL.Event.Mission.StateChanged", "Mission hat einen neuen Zustand. Payload: FSLMissionPayload");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Save_Completed, "SL.Event.Save.Completed", "Speichern beendet. Payload: FSLSavePayload");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_UI_Message, "SL.Event.UI.Message", "Kurze Meldung an den Spieler. Payload: FSLMessagePayload");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Crime_VehicleTheft, "SL.Crime.VehicleTheft", "Fremdes Fahrzeug genommen");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Surface_Asphalt, "SL.Surface.Asphalt", "Asphalt");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Surface_Concrete, "SL.Surface.Concrete", "Beton");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Surface_Cobble, "SL.Surface.Cobble", "Pflaster");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Surface_Gravel, "SL.Surface.Gravel", "Kies");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Surface_Grass, "SL.Surface.Grass", "Gras");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Surface_Dirt, "SL.Surface.Dirt", "Erde");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Surface_Sand, "SL.Surface.Sand", "Sand");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Surface_Mud, "SL.Surface.Mud", "Schlamm");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_OnFoot, "SL.Camera.OnFoot", "Kamera zu Fuss");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Vehicle, "SL.Camera.Vehicle", "Kamera am Fahrzeug");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Aim, "SL.Camera.Aim", "Kamera beim Zielen");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Interior, "SL.Camera.Interior", "Kamera in Innenraeumen");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Camera_Cinematic, "SL.Camera.Cinematic", "Kamera steht still, fuer Filmszenen");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Debug, "SL.Debug", "Ausgeloest durch das Debug-Menue");
}
