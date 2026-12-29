// Regen und Sand rund um die Kamera: 12.000 echte Striche in der Welt, die mit Wind und Tempo schräg stehen.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"

#include "SLFallComponent.generated.h"

class UMaterialInstanceDynamic;
class USLWeatherSettings;
struct FSLWeatherValues;

/**
 * Das Volumen wandert mit der Kamera. Ein Tropfen, der auf einer Seite hinausfällt, kommt gegenüber wieder herein.
 * Alle Bewegung rechnet die Grafikkarte, die CPU schreibt nur sieben Werte je Bild. Tickt nicht selbst, ASLSkyRig ruft Advance auf.
 */
UCLASS()
class SLRENDER_API USLFallComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	/** Größe des Volumens. SM_Precipitation wird mit diesen Zahlen gebaut. */
	static constexpr double BoxSizeCm = 4000.0;
	static constexpr double BoxHeightCm = 2000.0;
	static constexpr int32 DropCount = 12000;

	/** Jeder zweite Tropfen bleibt in einem halb so großen Volumen. Nah an der Kamera regnet es dadurch achtmal so dicht wie am Rand. */
	static constexpr double NearShare = 0.5;

	/** Die Tropfen fallen in fünf Stufen mit 80, 90, 100, 110 und 120 % des mittleren Tempos. */
	static constexpr int32 SpeedStepCount = 5;
	static constexpr double MinSpeedShare = 0.8;
	static constexpr double SpeedShareStep = 0.1;

	/** Nach so vielen Höhen des Volumens sind alle fünf Stufen wieder an derselben Stelle. Dann beginnt die Strecke ohne Sprung bei 0. */
	static constexpr double TravelWrap = 10.0;

	USLFallComponent();

	void SetUp(const USLWeatherSettings& Settings);

	/** FlashCdPerM2: Licht eines Blitzes. Ort der Kamera in cm. */
	void Advance(const FSLWeatherValues& Weather, const FVector& WindMs, double FlashCdPerM2, double Seconds, const FVector& Camera);

	/** Anteil der Tropfen, die gerade zu sehen sind. */
	double GetVisible01() const { return Visible01; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Look;

	UPROPERTY(Transient)
	TObjectPtr<const USLWeatherSettings> Settings;

	/** In Vielfachen des Volumens, je 0 bis 1. */
	FVector WindTravel = FVector::ZeroVector;

	/** 0 bis TravelWrap. */
	double FallTravel = 0.0;

	double Visible01 = 0.0;
	FVector LastCamera = FVector::ZeroVector;
	bool bHasCamera = false;
};
