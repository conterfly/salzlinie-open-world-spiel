// Baut MPC_World und die gemeinsamen Funktionen MF_Wetness, MF_Puddle, MF_Prints, MF_Dirt und MF_Triplanar.

#pragma once

#include "CoreMinimal.h"

class UMaterialFunction;
class UMaterialParameterCollection;
class UTexture;

/** Namen der Ein- und Ausgänge, zusätzlich zu denen in SLMaterialParams. */
namespace SLFunctionPins
{
	inline constexpr const TCHAR* Roughness = TEXT("Roughness");

	/** Texturkoordinate in Metern. */
	inline constexpr const TCHAR* UvM = TEXT("UvM");

	/** Ergebnis aus Welt, Instanz und Objekt, 0 bis 1. */
	inline constexpr const TCHAR* Wetness = TEXT("Wetness");
	inline constexpr const TCHAR* Dirt = TEXT("Dirt");

	/** Anteil unter freiem Himmel, 0 = ganz unter Dach. */
	inline constexpr const TCHAR* Open = TEXT("Open");

	/** Füllung der Pfützen an dieser Stelle, im Schatten länger voll. */
	inline constexpr const TCHAR* Fill = TEXT("Fill");
}

struct FSLMaterialFunctions
{
	static void FillWorldParams(UMaterialParameterCollection& Collection);

	/** Eingänge BaseColor, Roughness und Porosity01, Ausgänge BaseColor, Roughness, Wetness, Open und Fill. Unter Dächern bleibt es trocken, im Schatten länger nass. */
	static bool BuildWetness(UMaterialFunction& Function, UMaterialParameterCollection& World, UTexture& RoofMap, UTexture& TireMap);

	/** Pfützen in den Senken. Eingänge BaseColor, Normal, Roughness, Open und Fill, Ausgänge BaseColor, Normal und Roughness. */
	static bool BuildPuddle(UMaterialFunction& Function, UMaterialParameterCollection& World, UTexture& PuddleMap, UTexture& RainRipple);

	/** Spuren von Füßen und Reifen auf Böden. Ein- und Ausgänge BaseColor, Normal und Roughness. */
	static bool BuildPrints(UMaterialFunction& Function, UMaterialParameterCollection& World, UTexture& PrintMap);

	/** Alter und Schmutz. Eingänge BaseColor, Roughness und UvM, Ausgänge BaseColor, Roughness und Dirt. */
	static bool BuildDirt(UMaterialFunction& Function, UMaterialParameterCollection& World, UTexture& DirtMask);

	/** Eingänge BaseColor, Normal und ORM als Textur und TextureSizeM, Ausgänge BaseColor, Normal (Weltachsen) und ORM. */
	static bool BuildTriplanar(UMaterialFunction& Function);
};
