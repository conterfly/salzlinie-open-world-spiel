// Füllt MPC_Sky und baut M_VolumetricCloud und M_NightSky. Beide sind keine Oberflächen und zählen nicht zu den 12 Mastermaterialien.

#pragma once

#include "CoreMinimal.h"

class UMaterial;
class UMaterialParameterCollection;
class UTexture;

struct FSLSkyMaterials
{
	/** Alle Parameter aus SLSkyParams mit Werten für einen wolkenlosen Himmel. */
	static void FillParams(UMaterialParameterCollection& Collection);

	/** Wolken in drei Schichten. false mit Log-Fehler, wenn ein Knoten fehlt. */
	static bool BuildClouds(UMaterial& Material, UMaterialParameterCollection& Sky, UTexture& Weather, UTexture& ShapeNoise, UTexture& DetailNoise);

	/** Himmel hinter den Wolken: Atmosphäre, Sonnenscheibe, Mond und Sterne. */
	static bool BuildNightSky(UMaterial& Material, UMaterialParameterCollection& Sky, UTexture& MilkyWay, UTexture& Moon);
};
