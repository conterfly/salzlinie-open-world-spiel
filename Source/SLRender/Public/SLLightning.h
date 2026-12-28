// Ein Blitz: Kanal, Lichtimpulse, Glühen in der Wolke und danach der Donner. Entsteht über USLWeatherSubsystem::StrikeLightning.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "SLLightning.generated.h"

class UMaterialInstanceDynamic;
class UPointLightComponent;
class USLWeatherSettings;
class UStaticMeshComponent;

/**
 * Lebt vom Einschlag bis zum Donner und zerstört sich dann selbst.
 * Tick ist nötig, weil die Helligkeit in jedem Bild der 0,4 s eine andere ist.
 */
UCLASS(NotBlueprintable)
class SLRENDER_API ASLLightning final : public AActor
{
	GENERATED_BODY()

public:
	/** Höhe des Kanals. Sein oberes Ende steckt 100 m tief in der unteren Wolkenschicht. */
	static constexpr double HeightCm = 160000.0;

	static constexpr int32 MinPulseCount = 3;
	static constexpr int32 MaxPulseCount = 5;

	ASLLightning();

	virtual void Tick(float DeltaTime) override;

	/** Sucht einen Einschlag in dieser Entfernung zur Kamera und beginnt sofort. bReduceFlashes: nur sanftes Glühen, ohne Kanal und ohne Impulse. */
	void Strike(const USLWeatherSettings& Settings, double DistanceKm, bool bReduceFlashes);

	/** Helligkeit von 0 bis 1, so viele Sekunden nach dem Einschlag. */
	double GetBrightness01(double Seconds) const;

	/** Nach so vielen Sekunden ist das Licht aus. */
	double GetFlashSec() const { return FlashSec; }

	/** So lange braucht der Schall bis zur Kamera. */
	double GetThunderSec() const { return ThunderSec; }

	int32 GetPulseCount() const { return Pulses.Num(); }

private:
	struct FPulse
	{
		double StartSec = 0.0;
		double Peak01 = 1.0;
	};

	/** Boden, Dach oder Meer unter dieser Stelle. */
	FVector FindGround(const FVector& Place) const;

	void Show(double Brightness01);
	void SendThunder() const;

	UPROPERTY(VisibleAnywhere, Category = "SL|Lightning")
	TObjectPtr<UPointLightComponent> FlashLight;

	UPROPERTY(VisibleAnywhere, Category = "SL|Lightning")
	TObjectPtr<UStaticMeshComponent> Bolt;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BoltLook;

	TArray<FPulse> Pulses;
	double AgeSec = 0.0;
	double FlashSec = 0.0;
	double PulseSec = 0.0;
	double ThunderSec = 0.0;
	double DistanceToCameraKm = 0.0;
	double FlashCd = 0.0;
	double CloudGlowCdPerM2 = 0.0;
	double BoltCdPerM2 = 0.0;
	bool bSoft = false;
	bool bFlashDone = false;
};
