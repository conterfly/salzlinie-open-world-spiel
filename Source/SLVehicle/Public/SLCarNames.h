// Namen von Knochen und Material-Parametern in einem fertigen Automodell, dazu ihre automatische Erkennung.
// Jeder Hersteller benennt sie anders. Was hier leer bleibt, sucht FSLCarNames nach üblichen englischen und deutschen Wörtern.

#pragma once

#include "CoreMinimal.h"
#include "SLCarNames.generated.h"

struct FReferenceSkeleton;

USTRUCT(BlueprintType)
struct SLVEHICLE_API FSLCarBones
{
	GENERATED_BODY()

	/** Vorn links, vorn rechts, hinten links, hinten rechts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Bones")
	TArray<FName> Wheels;

	/** In der Reihenfolge der Türen im Sitzplan: vorn links, vorn rechts, hinten links, hinten rechts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Bones")
	TArray<FName> Doors;

	/** Scheibe in jeder Tür, gleiche Reihenfolge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Bones")
	TArray<FName> Windows;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Bones")
	FName Hood;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Bones")
	FName Trunk;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Bones")
	FName SteeringWheel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Bones")
	FName SpeedNeedle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Bones")
	FName RpmNeedle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Bones")
	FName FuelNeedle;
};

USTRUCT(BlueprintType)
struct SLVEHICLE_API FSLCarParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> HeadLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> TailLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> BrakeLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> LeftBlinker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> RightBlinker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> ReverseLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> Speed;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> Rpm;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> Fuel;

	/** Schmutz auf dem Lack, 0 bis 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> Dirt;

	/** Farbe des Lacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Params")
	TArray<FName> Paint;
};

/** Ein Knochen in Ruhelage. */
struct FSLCarBone
{
	FName Name;

	/** Vom Nullpunkt des Fahrzeugs aus, X nach vorn. */
	FVector PlaceCm = FVector::ZeroVector;
};

struct SLVEHICLE_API FSLCarNames
{
	/** Alle Knochen in der Reihenfolge des Skeletts, Eltern vor Kindern. */
	static TArray<FSLCarBone> ReadBones(const FReferenceSkeleton& Skeleton, double MeshTurnDeg);

	/**
	 * Ergänzt, was in Wanted leer ist. Räder und Türen ordnet die Lage im Auto zu, nicht der Name: links ist -Y.
	 * DoorPlaces sind die Scharniere aus dem Sitzplan. Nicht Gefundenes bleibt NAME_None.
	 */
	static FSLCarBones FindBones(TConstArrayView<FSLCarBone> Bones, const FSLCarBones& Wanted, TConstArrayView<FVector> DoorPlaces);

	/** Ebenso für Material-Parameter. */
	static FSLCarParams FindParams(TConstArrayView<FName> Scalars, TConstArrayView<FName> Colors, const FSLCarParams& Wanted);
};
