// Baut die Materialien der Partikel: M_FxSmoke, M_FxFire, M_FxSpark, M_FxDrop, M_FxBit und M_RainSplash.

#pragma once

#include "CoreMinimal.h"
#include "SLFxPart.h"

class UMaterial;
class UMaterialParameterCollection;
class UTexture;

struct FSLFxMaterials
{
	/** Name des Materials zu einem Eintrag von ESLFxLook. */
	static const TCHAR* GetName(ESLFxLook Look);

	static constexpr const TCHAR* SplashName = TEXT("M_RainSplash");

	/** true für alle Materialien aus dieser Datei. Es sind keine Mastermaterialien, jedes gehört zu genau einem Zweck. */
	static bool IsFxMaterial(FName Name);

	/** Book ist die Bildfolge aus FSLSmokeBook, nur für Rauch und Feuer nötig. false mit Log-Fehler, wenn ein Knoten fehlt. */
	static bool Build(UMaterial& Material, ESLFxLook Look, UMaterialParameterCollection& World, UTexture* Book);

	static bool BuildSplash(UMaterial& Material, UMaterialParameterCollection& World, UTexture& RoofMap);
};
