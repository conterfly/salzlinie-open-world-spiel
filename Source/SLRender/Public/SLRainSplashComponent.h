// Spritzer, wo der Regen auftrifft: auf Straßen, Dächern und Autos rund um die Kamera, nie unter einem Dach.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"

#include "SLRainSplashComponent.generated.h"

class UMaterialInstanceDynamic;

/** Die Grafikkarte setzt jeden Spritzer mit der Dachkarte auf den höchsten festen Punkt. Tickt nicht selbst, USLFxSubsystem ruft Show auf. */
UCLASS()
class SLRENDER_API USLRainSplashComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	/** Kantenlänge des Felds um die Kamera. SM_RainSplash und M_RainSplash werden mit diesen Zahlen gebaut. */
	static constexpr double FieldSizeCm = 2400.0;
	static constexpr int32 SplashCount = 4096;

	/** So lange dauert ein Spritzer. Danach entsteht er an einer anderen Stelle neu, das sind 32 je Quadratmeter und Sekunde. */
	static constexpr double PeriodSec = 0.22;

	USLRainSplashComponent();

	void SetUp(UStaticMesh& Mesh, UMaterialInterface& Material);

	/** Ort der Kamera in cm und Anteil der Spritzer, 0 = trocken. */
	void Show(const FVector& Camera, double Share01);

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Look;
};
