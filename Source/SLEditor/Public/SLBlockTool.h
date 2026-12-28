// Stellt den Straßenblock von Modul 013 in die geöffnete Karte.
//
// Konsolenbefehl im Editor: sl.Block.Build

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLBlockTool.generated.h"

class ASLStreetBlock;
class UWorld;
class USLBuildingDef;

UCLASS()
class SLEDITOR_API USLBlockTool : public UObject
{
	GENERATED_BODY()

public:
	/** Gebäude des Blocks (Modul 013). */
	static constexpr int32 BuildingCount = 12;

	/** So hoch liegt die Fahrbahn über dem Gelände, sonst flimmern beide Flächen. */
	static constexpr double RoadAboveGroundCm = 3.0;

	/** Mitte des Blocks in L_M1. */
	static FVector GetPrototypeCenter() { return FVector(0.0, 0.0, RoadAboveGroundCm); }

	/** Lädt DA_Building_PH_01 bis _12. Leer mit Log-Fehler, wenn eins fehlt. */
	static TArray<const USLBuildingDef*> LoadBuildings();

	/**
	 * Stellt Straße und Gebäude so auf, dass die Mitte des Blocks auf Center liegt.
	 * nullptr mit Grund, wenn die Karte schon einen Block hat: Handarbeit wird nie überschrieben.
	 */
	static ASLStreetBlock* Build(UWorld& World, const FVector& Center, TConstArrayView<const USLBuildingDef*> Buildings, FString& OutProblem);

	/** Stellt einen weiteren Block auf, seine Actors liegen im Outliner im Ordner Name. Für Karten mit vielen Blöcken, bWithRoad wie bei ASLStreetBlock. */
	static ASLStreetBlock* Place(UWorld& World, const FVector& Center, TConstArrayView<const USLBuildingDef*> Buildings, const FString& Name, FString& OutProblem,
		bool bWithRoad = true);
};
