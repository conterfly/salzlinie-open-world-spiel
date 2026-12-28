// Kopf eines Spielstands. Er liegt unkomprimiert am Dateianfang, damit eine Liste aller Plätze schnell gelesen ist.

#pragma once

#include "CoreMinimal.h"
#include "Misc/DateTime.h"

struct SLCORE_API FSLSaveHeader
{
	/** „SLSV“ am Anfang jeder Datei. */
	static constexpr uint32 Magic = 0x56534C53;

	static constexpr int32 PreviewWidth = 512;
	static constexpr int32 PreviewHeight = 288;

	/** Fassung des Dateiformats. */
	int32 Version = 0;

	/** Zeitpunkt des Speicherns, UTC. */
	FDateTime Time;

	/** Über alles, was in der Datei hinter diesem Wert steht. Schreibt und prüft nur FSLSaveFile. */
	uint32 Crc32 = 0;

	/** Karte, z. B. /Game/SL/World/L_M1. Leer in Tests. */
	FString Map;

	int32 GameDay = 0;
	float GameHour = 0.0f;

	/** 512 x 288 Bildpunkte zeilenweise von oben, oder leer, wenn es kein Bild gab. */
	TArray<FColor> Preview;
};
