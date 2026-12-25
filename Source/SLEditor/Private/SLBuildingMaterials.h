// Baut M_Facade und M_WindowInterior und füllt ihre Instanzen.

#pragma once

#include "CoreMinimal.h"

class UMaterial;
class UMaterialInstanceConstant;
struct FSLFacadeMaterialRow;

struct FSLBuildingMaterials
{
	/**
	 * Für alles außer Glas. Parameter: BaseColor, Normal, ORM, Color, SecondColor, RoughnessFactor, MetallicFactor, TextureSizeM.
	 * Texturen laufen über Teilegrenzen hinweg, weil jede Instanz ihre Verschiebung mitbringt.
	 */
	static bool BuildFacade(UMaterial& Material);

	/**
	 * Fensterglas mit gerechnetem Zimmer dahinter, 8 Varianten, ohne zusätzliche Geometrie.
	 * LitShare01 = Anteil heller Fenster, LitBrightness = ihre Leuchtstärke. 0 heißt Tag, Modul 021 und 023 stellen beides ein.
	 */
	static bool BuildWindow(UMaterial& Material);

	static void FillInstance(UMaterialInstanceConstant& Instance, UMaterial& Parent, const FSLFacadeMaterialRow& Row);
};
