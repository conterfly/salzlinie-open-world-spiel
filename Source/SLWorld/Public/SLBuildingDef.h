// Ein Gebäude, z. B. DA_Building_PH_01

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "SLBuildingTypes.h"

#include "SLBuildingDef.generated.h"

/** Bauplan eines Gebäudes. USLFacadeBuilder macht daraus eine Liste von Bauteilen. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Building"))
class SLWORLD_API USLBuildingDef : public USLDefinition
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	double GetWidthCm() const { return BayCount * FSLBuildingDims::BayWidthCm; }
	double GetDepthCm() const { return DepthBayCount * FSLBuildingDims::BayWidthCm; }

	/** Höhe der Wände ohne Dach und Attika. */
	double GetWallHeightCm() const { return FloorCount * FSLBuildingDims::FloorHeightCm; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building")
	ESLBuildingStyle Style = ESLBuildingStyle::Brick;

	/** Ein Satteldach braucht eine gerade Zahl von Achsen in der Tiefe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building")
	ESLRoofType RoofType = ESLRoofType::Flat;

	/**
	 * Geschosse einschließlich Erdgeschoss, je 3,2 m. Mindestens 2, weil Geschoss- und Dachgesims sonst ineinander liegen.
	 * Zwei Nachbarn mit Flachdach brauchen verschiedene Zahlen, sonst überlappen ihre Attiken.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building", meta = (ClampMin = "2", ClampMax = "30"))
	int32 FloorCount = 3;

	/** Achsen zur Straße, je 3 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building", meta = (ClampMin = "2", ClampMax = "30"))
	int32 BayCount = 6;

	/** Achsen in der Tiefe, je 3 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building", meta = (ClampMin = "2", ClampMax = "30"))
	int32 DepthBayCount = 4;

	/** Seitenwände, von der Straße aus gesehen. Eckhäuser haben auf einer Seite Street. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building")
	ESLFacadeSide LeftSide = ESLFacadeSide::Party;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building")
	ESLFacadeSide RightSide = ESLFacadeSide::Party;

	/** Text über der Ladentür, höchstens etwa 19 Zeichen breit. Leer heißt: Wohnhaus ohne Laden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building")
	FText SignText;

	/** Mischung zwischen den beiden Wandfarben des Stils. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "1"))
	float ColorMix01 = 0.0f;

	/** Startwert für Fensterformen, Türen und Dachaufbauten. Gleicher Wert = gleiches Gebäude. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Building", meta = (ClampMin = "0", ClampMax = "1000000"))
	int32 SeedNumber = 1;
};
