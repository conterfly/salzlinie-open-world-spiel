// Baut MPC_World und die gemeinsamen Funktionen MF_Wetness, MF_Dirt und MF_Triplanar.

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
}

struct FSLMaterialFunctions
{
	static void FillWorldParams(UMaterialParameterCollection& Collection);

	/** Eingänge BaseColor, Roughness und Porosity01, Ausgänge BaseColor, Roughness und Wetness. */
	static bool BuildWetness(UMaterialFunction& Function, UMaterialParameterCollection& World);

	/** Alter und Schmutz. Eingänge BaseColor, Roughness und UvM, Ausgänge BaseColor, Roughness und Dirt. */
	static bool BuildDirt(UMaterialFunction& Function, UMaterialParameterCollection& World, UTexture& DirtMask);

	/** Eingänge BaseColor, Normal und ORM als Textur und TextureSizeM, Ausgänge BaseColor, Normal (Weltachsen) und ORM. */
	static bool BuildTriplanar(UMaterialFunction& Function);
};
