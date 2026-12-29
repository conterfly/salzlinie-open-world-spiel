// Bildfolgen von Rauch und Feuer für Modul 028. Jedes Bild ist ein Blick auf dieselbe gerechnete Wolke, einen Augenblick später.

#pragma once

#include "CoreMinimal.h"
#include "ImageCore.h"

struct FSLSmokeRecipe;

struct SLEDITOR_API FSLSmokeBook
{
	/** 8 x 8 Bilder in einer Textur, von links oben nach rechts unten. */
	static constexpr int32 RowCount = 8;
	static constexpr int32 FrameCount = RowCount * RowCount;

	/** Kantenlänge eines Bilds. */
	static constexpr int32 FramePixels = 256;

	/** Zellen je Kante des gerechneten Würfels. */
	static constexpr int32 CellCount = 128;

	/** Schritte der Strömung je Bild. */
	static constexpr int32 StepsPerFrame = 3;

	/**
	 * Rot und Grün: Seite, auf der das Licht ankommt (0,5 = keine), zum Bild rechts und oben. Blau: So viel Licht kommt von allen Seiten an.
	 * Alpha: Dichte. Daraus rechnet M_FxSmoke jede Lampe der Szene, nicht nur eine gemalte.
	 */
	static FImage MakeSmoke();

	/** Rot: Wärme. Grün: Dichte. Blau: Licht von allen Seiten für den Rauch der Flamme. */
	static FImage MakeFire();

	static FSLSmokeRecipe GetSmokeRecipe();
	static FSLSmokeRecipe GetFireRecipe();
};
