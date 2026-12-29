// Eine Lampe mit echten Messwerten: übernimmt alles aus einer USLLightDef und hängt am Stromnetz ihres Viertels.

#pragma once

#include "CoreMinimal.h"
#include "Components/SpotLightComponent.h"
#include "SLNightLight.h"

#include "SLLampComponent.generated.h"

class UPrimitiveComponent;
class USLLightDef;

/** Laterne, Ladenstrahler, Schild oder Scheinwerfer. X zeigt in Lichtrichtung. */
UCLASS(ClassGroup = "SL", meta = (BlueprintSpawnableComponent))
class SLRENDER_API USLLampComponent : public USpotLightComponent, public ISLNightLight
{
	GENERATED_BODY()

public:
	USLLampComponent();

	virtual void OnRegister() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual FVector GetLightPlace() const override { return GetComponentLocation(); }
	virtual double ShowWorld(const FSLLightWorld& World) override;
	virtual const USLLampComponent* AsLamp() const override { return this; }

	/** Übernimmt Farbe, Helligkeit, Reichweite und Profil. */
	void SetLightDef(const USLLightDef* InDef);

	const USLLightDef* GetLightDef() const { return LightDef; }

	/** Bauteile, die mit der Lampe hell und dunkel werden. Ihr Material ist eine Instanz von M_Emissive. */
	void AddGlow(UPrimitiveComponent& Component);

	/** 0 = aus, 1 = volle Helligkeit. */
	void SetLevel(double InLevel01);

	double GetLevel01() const { return Level01; }

	/** Licht dieser Lampe an einer Stelle in Lux, so wie sie gerade brennt. Schatten zählen nicht. */
	double GetLx(const FVector& Place, const FVector& Normal) const;

private:
	void ApplyDef();
	void ApplyLevel();

	UPROPERTY(EditAnywhere, Category = "SL|Light")
	TObjectPtr<const USLLightDef> LightDef;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPrimitiveComponent>> Glows;

	/** Im Editor brennt jede Lampe, damit man sie beurteilen kann. */
	double Level01 = 1.0;

	uint32 Seed = 0;
};
