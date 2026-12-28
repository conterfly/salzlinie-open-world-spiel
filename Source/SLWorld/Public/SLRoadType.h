// Ein Straßentyp, z. B. DA_RoadType_Highway. Zahlen aus SourceData/011_Strassennetz/SLRoadType.csv

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "SLRoadTypes.h"

#include "SLRoadType.generated.h"

/**
 * Querprofil und Regeln einer Straße. Von innen nach außen: Mittelstreifen, Fahrspuren, Parkstreifen, befestigter Rand.
 * Ein neuer Typ braucht auch ein Lane Profile in Config/DefaultPlugins.ini, der Test SL.World.011.LaneAccuracy vergleicht beide.
 */
UCLASS(BlueprintType, meta = (SLIdDomain = "RoadType"))
class SLWORLD_API USLRoadType : public USLDefinition
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	FSLRoadProfile MakeProfile() const;

	/** Bestimmt den Rang an Kreuzungen ohne Ampel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road")
	ESLRoadKind Kind = ESLRoadKind::Side;

	/** Fahrspuren je Richtung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "1", ClampMax = "4"))
	int32 LaneCount = 1;

	/** Einbahnstraße in Richtung des Splines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road")
	bool bOneWay = false;

	/** Rand- und Mittellinien. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road")
	bool bHasMarkings = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "250", ClampMax = "500", Units = "cm"))
	float LaneWidthCm = 325.0f;

	/** Zwischen den Fahrtrichtungen. Ab 1 m steht dort eine Leitplanke. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "0", ClampMax = "2000", Units = "cm"))
	float MedianWidthCm = 0.0f;

	/** Parkstreifen auf jeder Seite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "0", ClampMax = "300", Units = "cm"))
	float ParkingWidthCm = 0.0f;

	/** Befestigter Rand auf jeder Seite, bei der Autobahn der Standstreifen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "0", ClampMax = "400", Units = "cm"))
	float ShoulderWidthCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "5", ClampMax = "200", Units = "km/h"))
	float SpeedKmh = 50.0f;

	/** Engste erlaubte Kurve der Mittellinie. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "5", ClampMax = "2000", Units = "m"))
	float MinRadiusM = 20.0f;

	/** Steilste erlaubte Strecke. In der Stadt höchstens 8 %, im Gebirge 12 %. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "0", ClampMax = "12", Units = "%"))
	float MaxGradePct = 8.0f;

	/** Länge eines Strichs zwischen zwei Spuren. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "1", ClampMax = "24", Units = "m"))
	float DashLengthM = 3.0f;

	/** Abstand zwischen zwei Strichen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (ClampMin = "0", ClampMax = "24", Units = "m"))
	float DashGapM = 6.0f;

	/** Eintrag in USLRoadSettings::Materials und PhysicalMaterials. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (SLRequired))
	FName Surface = TEXT("Asphalt");

	/** Vorgabe für beide Ränder, jede Straße darf sie ändern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road")
	ESLRoadEdge DefaultEdge = ESLRoadEdge::Open;

	/** Wer hier fahren darf. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Road", meta = (SLRequired))
	TArray<ESLLaneUse> Uses;
};
