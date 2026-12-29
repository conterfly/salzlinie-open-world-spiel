// Eine Pflanzenart, z. B. DA_Veg_CoastPine. Zahlen aus SourceData/015_Vegetation/SLVegetationDef.csv

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "SLPlantSap.h"
#include "SLPlantTypes.h"

#include "SLVegetationDef.generated.h"

class UStaticMesh;

/** Wo und wie dicht eine Art wächst. Eine Art steht nur dort, wo Klima, Hang, Höhe und Feuchte zugleich passen. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Veg"))
class SLWORLD_API USLVegetationDef : public USLDefinition
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** StopTrunkCm: ab diesem Stamm hält ein Baum Autos auf. */
	FSLPlantSpecies MakeSpecies(double StopTrunkCm) const;

	bool StopsVehicles(double StopTrunkCm) const { return Layer == ESLPlantLayer::Tree && TrunkCm >= StopTrunkCm; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation")
	ESLPlantLayer Layer = ESLPlantLayer::Tree;

	/** Exemplare für diesen Standort. Ohne eigene sind es die frei gewachsenen. */
	const TArray<TSoftObjectPtr<UStaticMesh>>& GetMeshes(ESLPlantHabit Habit) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation", meta = (SLRequired))
	TArray<ESLPlantClimate> Climates;

	/** Frei gewachsene Exemplare mit breiter Krone. Hier lassen sich auch fertige Meshes anderer Quellen eintragen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation", meta = (SLRequired))
	TArray<TSoftObjectPtr<UStaticMesh>> OpenMeshes;

	/** Schlanke Exemplare aus dem Wald. Leer: Dort stehen die frei gewachsenen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation")
	TArray<TSoftObjectPtr<UStaticMesh>> ForestMeshes;

	/** Unten aufgeastete Exemplare für die Straße. Leer: Dort stehen die frei gewachsenen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation")
	TArray<TSoftObjectPtr<UStaticMesh>> StreetMeshes;

	/** Stück je Hektar Wald. Wollen alle Bäume eines Klimas zusammen mehr als MaxTreesPerHaCount, zählt nur das Verhältnis. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "200000"))
	float ForestPerHaCount = 0.0f;

	/** Stück je Hektar Wiese. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "200000"))
	float MeadowPerHaCount = 0.0f;

	/** Anteil an den Straßenbäumen im Vergleich zu den anderen Arten. 0 = nie an der Straße. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "10"))
	float StreetShareFactor = 0.0f;

	/** Steiler wächst die Art nicht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float MaxSlopeDeg = 35.0f;

	/** Über dem Meeresspiegel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "-200", ClampMax = "4000", Units = "m"))
	float MinHeightM = -50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "-200", ClampMax = "4000", Units = "m"))
	float MaxHeightM = 2000.0f;

	/** 0 = trocken, 1 = nass. Sand ist immer trocken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "0", ClampMax = "1"))
	float MinMoisture01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Place", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxMoisture01 = 1.0f;

	/** Größe der kleinsten Pflanze im Vergleich zum Mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Look", meta = (ClampMin = "0.2", ClampMax = "3"))
	float MinScaleFactor = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Look", meta = (ClampMin = "0.2", ClampMax = "3"))
	float MaxScaleFactor = 1.2f;

	/** Dicke des Stamms in Brusthöhe, 0 bei allem außer Bäumen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "0", ClampMax = "300", Units = "cm"))
	float TrunkCm = 0.0f;

	/** Was beim Schneiden herausläuft. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap")
	FSLPlantSap Sap;
};
