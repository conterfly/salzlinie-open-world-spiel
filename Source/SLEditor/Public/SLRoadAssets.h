// Legt die Inhalte von Modul 011 an: DA_RoadSettings, Ampel mit Materialien und die Blueprints für Straße, Kreuzung und Ampel.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class USLRoadType;

struct SLEDITOR_API FSLRoadAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	/** Liefert den Blueprint mit diesem Asset-Namen, abgeleitet von ParentClass. */
	using FBlueprintSource = TFunctionRef<UObject*(UClass* ParentClass, const FString& Name)>;

	static FString GetFolder() { return TEXT("/Game/SL/World/011_Strassennetz"); }

	/** Braucht DA_RoadType_* aus SLRoadType.csv sowie die Assets von 009, 013 und 025. false mit Log-Fehler, wenn etwas nicht anlegbar ist. */
	static bool Build(FObjectSource Source, FBlueprintSource BlueprintSource);

	/** Klasse eines Blueprints, z. B. „BP_RoadSpline“. nullptr mit Log-Fehler, wenn er fehlt. */
	static UClass* LoadClass(const TCHAR* Name);

	/** Straßentyp zu seinem Namen, z. B. „Main“. nullptr mit Log-Fehler, wenn er fehlt. */
	static USLRoadType* LoadType(const FString& Name);
};
