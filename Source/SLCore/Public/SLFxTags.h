// Gameplay Tags der 60 Effekte aus Modul 028. Zu jedem gehört genau ein USLFxDef, z. B. DA_Fx_TireSmoke.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace SLFxTags
{
	/** Oberbegriff. Wird selbst nie gespielt. */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fx);

	// Reifen

	/** Gummi qualmt auf trockener Straße */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tire_Smoke);
	/** Staub von trockener Erde */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tire_Dust);
	/** Sandfahne */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tire_Sand);
	/** Kies und Staub */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tire_Gravel);
	/** Ausgerissene Halme und Erde */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tire_Grass);
	/** Matschklumpen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tire_Mud);
	/** Gischt von nasser Straße */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tire_Spray);
	/** Schneefahne */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tire_Snow);

	// Schritte

	/** Staubwölkchen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Step_Dust);
	/** Sand rieselt nach */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Step_Sand);
	/** Laub wirbelt auf */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Step_Leaves);
	/** Tritt in eine Pfütze */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Step_Splash);
	/** Matsch spritzt */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Step_Mud);

	// Einschläge, passend zum Untergrund

	/** Asphaltkrümel und Staub */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Asphalt);
	/** Betonsplitter und heller Staub */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Concrete);
	/** Steinsplitter und Funken */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Cobble);
	/** Kies spritzt */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Gravel);
	/** Erde und Halme */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Grass);
	/** Erdklumpen und Staub */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Dirt);
	/** Sandfontäne */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Sand);
	/** Matschspritzer */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Mud);

	// Einschläge in anderes

	/** Funken */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Metal);
	/** Holzsplitter */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Wood);
	/** Glassplitter */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Glass);
	/** Wassersäule */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Water);
	/** Putzstaub */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Plaster);
	/** Blätter fliegen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impact_Foliage);

	// Funken

	/** Metall schlägt auf Metall */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sparks_Metal);
	/** Karosserie schleift über die Straße */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sparks_Scrape);
	/** Kurzschluss */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sparks_Electric);
	/** Schweißgerät */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sparks_Weld);
	/** Glut steigt aus einem Feuer */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sparks_Fire);

	// Feuer und Explosionen

	/** Kleine Flamme */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fire_Small);
	/** Brennende Tonne */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fire_Barrel);
	/** Brennendes Auto */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fire_Car);
	/** Lagerfeuer */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fire_Camp);
	/** Fackel und Gasflamme */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fire_Torch);
	/** Kleine Explosion */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Explosion_Small);
	/** Ein Auto explodiert */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Explosion_Car);
	/** Einsturz, nur Staub */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Explosion_Dust);

	// Rauch

	/** Weißer Rauch */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Smoke_White);
	/** Schwarzer Qualm */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Smoke_Black);
	/** Schornstein */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Smoke_Chimney);
	/** Auspuff, warm kaum zu sehen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Smoke_Exhaust);
	/** Auspuff an kalten Tagen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Smoke_ExhaustCold);
	/** Motorschaden */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Smoke_Engine);
	/** Grill und Garküche */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Smoke_Grill);
	/** Zigarette */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Smoke_Cigarette);
	/** Mündungsfeuer und Pulverrauch */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Smoke_Muzzle);

	// Dampf

	/** Dampf aus dem Kanaldeckel */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Steam_Manhole);
	/** Heißes Getränk */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Steam_Cup);
	/** Atem an kalten Tagen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Steam_Breath);
	/** Kühler kocht */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Steam_Radiator);

	// Blätter

	/** Einzelne Blätter fallen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Leaves_Fall);
	/** Eine Böe treibt Laub */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Leaves_Gust);
	/** Jemand läuft durch einen Busch */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Leaves_Bush);

	// Wasser

	/** Etwas fällt ins Wasser */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Water_Splash);
	/** Springbrunnen */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Water_Fountain);
	/** Es tropft */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Water_Drip);
	/** Umgefahrener Hydrant */
	SLCORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Water_Hydrant);
}
