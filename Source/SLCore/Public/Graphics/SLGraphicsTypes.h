// Aufzählungen der Grafikeinstellungen (Modul 030).

#pragma once

#include "CoreMinimal.h"

#include "SLGraphicsTypes.generated.h"

/** Stufe für alle Bildoptionen zusammen. */
UENUM(BlueprintType)
enum class ESLGraphicsPreset : uint8
{
	Low,
	Medium,
	High,
	Ultra,
	/** Mindestens eine Option weicht von jeder Stufe ab. */
	Custom
};

/** Reiter im Menü. */
UENUM(BlueprintType)
enum class ESLGraphicsGroup : uint8
{
	Display,
	Quality
};

/** Wie eine Option wirkt. */
UENUM(BlueprintType)
enum class ESLGraphicsKind : uint8
{
	/** Setzt die Konsolenvariablen ihrer Stufe. */
	Variables,
	/** Vollbild, randlos, Fenster. SettingNumber = EWindowMode. */
	WindowMode,
	/** Bildschirmauflösung. Die Auswahl kommt vom Monitor, nicht aus der Tabelle. */
	Resolution,
	/** SettingNumber 0 oder 1. */
	VSync,
	/** SettingNumber = Bilder je Sekunde, 0 = ohne Grenze. */
	FrameLimit,
	/** SettingNumber = Prozent der Bildschirmauflösung, aus denen TSR das Bild hochrechnet. */
	RenderScale,
	/** SettingNumber 0 oder 1. */
	DynamicResolution,
	/** SettingNumber 0 oder 1. */
	Hdr
};
