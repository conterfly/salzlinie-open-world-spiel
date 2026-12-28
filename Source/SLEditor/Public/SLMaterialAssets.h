// Legt die Inhalte von Modul 025 an: MPC_World, Texturen, Material Functions, 12 Mastermaterialien und erste Instanzen.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class UMaterialInstanceConstant;
class UMaterialInterface;

struct SLEDITOR_API FSLMaterialAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/Render/025_Materialien"); }

	/** Render Target mit den Spuren im Gras, gefüllt von USLFoliageInteractionSubsystem. */
	static constexpr const TCHAR* TrackTextureName = TEXT("RT_GrassTracks");

	/** Braucht DA_SurfaceTable aus FSLTerrainAssets::Build. false mit Log-Fehler, wenn etwas nicht anlegbar ist. */
	static bool Build(FObjectSource Source);

	/** Name wie „M_Opaque“. nullptr mit Log-Fehler, wenn es fehlt. */
	static UMaterialInterface* LoadMaterial(const TCHAR* Name);

	/** MI_Landscape für das Gelände. nullptr mit Log-Fehler, wenn es fehlt. */
	static UMaterialInterface* LoadLandscapeMaterial() { return LoadMaterial(TEXT("MI_Landscape")); }

	/**
	 * Setzt BaseColor, Normal und ORM. Set ist ein Name aus SLTextureSets.csv, Prefix der Name einer Bodenebene samt Unterstrich oder leer.
	 * false mit Log-Fehler, wenn eine Textur fehlt.
	 */
	static bool SetTextures(UMaterialInstanceConstant& Instance, const FString& Set, const FString& Prefix = FString());
};
