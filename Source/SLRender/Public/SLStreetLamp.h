// Straßenlaterne. Als BP_StreetLamp (LED) und BP_StreetLamp_Sodium, aufgestellt von sl.Light.Build.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "SLStreetLamp.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class USLLampComponent;
class USLLightDef;

/** Pivot ist der Fuß des Masts, +X zeigt zur Fahrbahn. */
UCLASS()
class SLRENDER_API ASLStreetLamp : public AActor
{
	GENERATED_BODY()

public:
	/** Höhe der Lampe und Länge des Auslegers. SM_StreetLamp ist danach gebaut, das Lichtprofil danach gerechnet. */
	static constexpr double LampHeightCm = 800.0;
	static constexpr double ArmCm = 180.0;

	ASLStreetLamp();

	virtual void PostInitializeComponents() override;

	/** Aussehen und Licht, für die Blueprints. */
	void SetUp(UStaticMesh* PoleMesh, UStaticMesh* GlassMesh, const USLLightDef* Light);

	USLLampComponent& GetLamp() const { return *Lamp; }

	/** Lage der Lampe zum Fuß des Masts. */
	static FTransform GetLampPlace();

private:
	UPROPERTY(VisibleAnywhere, Category = "SL|Light")
	TObjectPtr<UStaticMeshComponent> Pole;

	/** Leuchtende Fläche unter dem Kopf. */
	UPROPERTY(VisibleAnywhere, Category = "SL|Light")
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere, Category = "SL|Light")
	TObjectPtr<USLLampComponent> Lamp;
};
