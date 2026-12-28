// Ein Fahrzeugmodell, z. B. DA_Vehicle_Limousine

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "UObject/SoftObjectPtr.h"

#include "SLVehicleDef.generated.h"

class APawn;

/** Sollwerte eines Fahrzeugs. Die Fahrphysik (Modul 041) wird gegen sie geprüft. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Vehicle"))
class SLCORE_API USLVehicleDef : public USLDefinition
{
	GENERATED_BODY()

public:
	/** Leergewicht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vehicle", meta = (ClampMin = "5", ClampMax = "100000"))
	float MassKg = 0.0f;

	/** Sollzeit von 0 auf 100 km/h. 0 heißt: erreicht keine 100 km/h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vehicle", meta = (ClampMin = "0", ClampMax = "120"))
	float ZeroTo100Sec = 0.0f;

	/** Bremsweg aus 100 km/h auf trockener Straße. 0 heißt: erreicht keine 100 km/h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vehicle", meta = (ClampMin = "0", ClampMax = "500"))
	float BrakingDryM = 0.0f;

	/** Bremsweg aus 100 km/h auf nasser Straße. 0 heißt: erreicht keine 100 km/h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vehicle", meta = (ClampMin = "0", ClampMax = "500"))
	float BrakingWetM = 0.0f;

	/** Blueprint, das dieses Modell im Spiel verkörpert. Damit stellt ein Spielstand das Fahrzeug wieder auf. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Vehicle")
	TSoftClassPtr<APawn> ActorClass;
};
