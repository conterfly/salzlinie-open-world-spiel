// Lacke für alle Autos. Asset: /Game/SL/Vehicle/042_Autos/DA_CarPaints, Zeilen aus SourceData/042_Autos/SLCarPaintSet.csv

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SLCarModel.h"
#include "SLCarPaintSet.generated.h"

USTRUCT(BlueprintType)
struct SLVEHICLE_API FSLCarPaint
{
	GENERATED_BODY()

	/** Häufigkeit bei dieser Fahrzeugklasse. 0 = gibt es dort nicht. */
	float GetWeight(ESLCarClass CarClass) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Paint")
	FName Name;

	/** Farbe des Lacks, kommt in den Parameter Paint des Modells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Paint")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Paint", meta = (ClampMin = "0", ClampMax = "100"))
	float CompactFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Paint", meta = (ClampMin = "0", ClampMax = "100"))
	float SedanFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Paint", meta = (ClampMin = "0", ClampMax = "100"))
	float OffRoadFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Paint", meta = (ClampMin = "0", ClampMax = "100"))
	float VanFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Paint", meta = (ClampMin = "0", ClampMax = "100"))
	float SportsFactor = 1.0f;
};

UCLASS(BlueprintType)
class SLVEHICLE_API USLCarPaintSet : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Stellen in Paints, die es für diese Klasse gibt. */
	TArray<int32> GetPaintsFor(ESLCarClass CarClass) const;

	/** Lack zu einer Zufallszahl von 0 bis 1, häufige öfter. INDEX_NONE, wenn es keinen gibt. */
	int32 Choose(ESLCarClass CarClass, double Roll01) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Paint", meta = (SLRequired, TitleProperty = "Name"))
	TArray<FSLCarPaint> Paints;
};
