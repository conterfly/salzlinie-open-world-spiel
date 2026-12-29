// Lichtlogik eines Autos: Abblendlicht von selbst, Bremslicht, Blinker und Rückfahrlicht.
// Die Lampen gehören zum Automodell und leuchten über ihre Material-Parameter. Den Lichtkegel nach vorn liefert ISLNightLights.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Interfaces/SLNightLights.h"
#include "SLCarNames.h"
#include "SLCarLightsComponent.generated.h"

class UMeshComponent;
class USLVehicleMovement;

UENUM(BlueprintType)
enum class ESLIndicator : uint8
{
	Off,
	Left,
	Right,
	/** Warnblinker */
	Hazard
};

/** Was gerade leuchtet, je 0 bis 1. */
struct FSLCarLamps
{
	bool operator==(const FSLCarLamps& Other) const = default;

	float Head01 = 0.0f;
	float Tail01 = 0.0f;
	float Brake01 = 0.0f;
	float Left01 = 0.0f;
	float Right01 = 0.0f;
	float Reverse01 = 0.0f;
};

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLCarLightsComponent final : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Unter dieser Helligkeit geht das Abblendlicht an. */
	static constexpr double DarkLx = 200.0;

	/** Blinkt so oft je Sekunde. */
	static constexpr double BlinkHz = 1.5;

	/** Ab diesem Pedalweg leuchtet das Bremslicht. */
	static constexpr double BrakePedal01 = 0.05;

	USLCarLightsComponent();

	void Setup(const FSLCarParams& NewParams, float NewLampOn, const USLVehicleMovement& NewMovement, UMeshComponent& NewMesh);

	/** Ein Schritt mit laufendem oder stehendem Motor. */
	void Step(double DeltaSec);

	void SetIndicator(ESLIndicator NewIndicator);
	ESLIndicator GetIndicator() const { return Indicator; }

	const FSLCarLamps& GetLamps() const { return Lamps; }

private:
	/** Schaltet das Abblendlicht nach der Helligkeit, bis der Fahrer selbst am Schalter war. */
	void UpdateHeadlights(double DeltaSec);
	void UpdateIndicator(double DeltaSec);

	/** Schreibt die Lampen in die Materialien des Modells. */
	void ShowLamps(const FSLCarLamps& NewLamps);

	UPROPERTY(Transient)
	TObjectPtr<const USLVehicleMovement> Movement;

	UPROPERTY(Transient)
	TObjectPtr<UMeshComponent> Mesh;

	FSLCarParams Params;
	FSLCarLamps Lamps;
	/** false, bis die Lampen das erste Mal geschrieben sind. Im Paket können sie anders eingestellt sein. */
	bool bShown = false;
	float LampOn = 1.0f;

	/** Stand des Schalters, den die Automatik zuletzt gesetzt hat. Steht er anders, war es der Fahrer. */
	ESLHeadlights AutoMode = ESLHeadlights::Off;
	bool bAuto = true;
	bool bWasRunning = false;
	double CheckInSec = 0.0;
	double BrightSec = 0.0;

	ESLIndicator Indicator = ESLIndicator::Off;
	double BlinkSec = 0.0;
	/** Das Lenkrad war schon weit in die Richtung des Blinkers gedreht. */
	bool bTurned = false;
};
