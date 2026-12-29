#include "SLCarLightsComponent.h"
#include "Components/MeshComponent.h"
#include "GameFramework/Actor.h"
#include "SLServices.h"
#include "SLVehicleMovement.h"

namespace
{
	/** So oft schaut der Sensor nach der Helligkeit. */
	constexpr double SensorSec = 0.25;

	/** Erst deutlich heller und eine Weile lang geht das Licht wieder aus, sonst flackert es unter jeder Brücke. */
	constexpr double BrightLx = 400.0;
	constexpr double StayOnSec = 5.0;

	/** Der Sensor sitzt hinter der Windschutzscheibe. */
	constexpr double SensorHeightCm = 120.0;

	/** So weit eingelenkt gilt die Kurve als gefahren, darunter als beendet. Dann springt der Blinker zurück. */
	constexpr double TurnedSteer = 0.25;
	constexpr double StraightSteer = 0.06;
}

USLCarLightsComponent::USLCarLightsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USLCarLightsComponent::Setup(const FSLCarParams& NewParams, float NewLampOn, const USLVehicleMovement& NewMovement, UMeshComponent& NewMesh)
{
	Params = NewParams;
	LampOn = NewLampOn;
	Movement = &NewMovement;
	Mesh = &NewMesh;
}

void USLCarLightsComponent::SetIndicator(ESLIndicator NewIndicator)
{
	if (Indicator != NewIndicator)
	{
		Indicator = NewIndicator;
		// Der erste Takt beginnt hell.
		BlinkSec = 0.0;
		bTurned = false;
	}
}

void USLCarLightsComponent::UpdateHeadlights(double DeltaSec)
{
	AActor& Car = *GetOwner();
	ISLNightLights* const Lights = USLServices::Find<ISLNightLights>(this);
	const bool bRunning = Movement->IsEngineOn();
	if (bRunning != bWasRunning)
	{
		bWasRunning = bRunning;
		bAuto = true;
		CheckInSec = 0.0;
		BrightSec = 0.0;
		AutoMode = bRunning ? Lights->GetHeadlights(Car) : ESLHeadlights::Off;
		Lights->SetHeadlights(Car, AutoMode);
	}
	if (!bRunning)
	{
		return;
	}
	bAuto = bAuto && Lights->GetHeadlights(Car) == AutoMode;
	CheckInSec -= DeltaSec;
	if (!bAuto || CheckInSec > 0.0)
	{
		return;
	}
	CheckInSec = SensorSec;

	const double Lx = Lights->GetDaylightLx(Car.GetActorLocation() + FVector(0.0, 0.0, SensorHeightCm), &Car);
	BrightSec = Lx > BrightLx ? BrightSec + SensorSec : 0.0;
	if (Lx < DarkLx)
	{
		AutoMode = ESLHeadlights::Low;
	}
	else if (BrightSec >= StayOnSec)
	{
		AutoMode = ESLHeadlights::Off;
	}
	Lights->SetHeadlights(Car, AutoMode);
	// Ohne Beleuchtung in der Karte bleibt der Schalter aus. Das ist kein Eingriff des Fahrers.
	AutoMode = Lights->GetHeadlights(Car);
}

void USLCarLightsComponent::UpdateIndicator(double DeltaSec)
{
	BlinkSec += DeltaSec;
	if (Indicator == ESLIndicator::Left || Indicator == ESLIndicator::Right)
	{
		const double Steer = Movement->GetReadout().Steer * (Indicator == ESLIndicator::Left ? -1.0 : 1.0);
		bTurned |= Steer > TurnedSteer;
		if (bTurned && Steer < StraightSteer)
		{
			SetIndicator(ESLIndicator::Off);
		}
	}
}

void USLCarLightsComponent::Step(double DeltaSec)
{
	if (Movement == nullptr)
	{
		return;
	}
	UpdateHeadlights(DeltaSec);
	UpdateIndicator(DeltaSec);

	const bool bRunning = Movement->IsEngineOn();
	const bool bBlink = FMath::Frac(BlinkSec * BlinkHz) < 0.5;
	const FSLVehicleReadout Readout = Movement->GetReadout();
	const bool bHeadlights = USLServices::Find<ISLNightLights>(this)->GetHeadlights(*GetOwner()) != ESLHeadlights::Off;
	FSLCarLamps NewLamps;
	NewLamps.Head01 = bHeadlights ? 1.0f : 0.0f;
	NewLamps.Tail01 = NewLamps.Head01;
	NewLamps.Brake01 = bRunning && Readout.Brake01 >= BrakePedal01 ? 1.0f : 0.0f;
	NewLamps.Left01 = bBlink && (Indicator == ESLIndicator::Left || Indicator == ESLIndicator::Hazard) ? 1.0f : 0.0f;
	NewLamps.Right01 = bBlink && (Indicator == ESLIndicator::Right || Indicator == ESLIndicator::Hazard) ? 1.0f : 0.0f;
	NewLamps.Reverse01 = bRunning && Readout.Gear < 0 ? 1.0f : 0.0f;
	ShowLamps(NewLamps);
}

void USLCarLightsComponent::ShowLamps(const FSLCarLamps& NewLamps)
{
	// Nur bei einer Änderung, denn jeder Aufruf geht durch alle Materialien des Modells.
	if (bShown && NewLamps == Lamps)
	{
		return;
	}
	bShown = true;
	Lamps = NewLamps;
	const auto Show = [this](const TArray<FName>& Names, float Level01)
	{
		for (const FName Name : Names)
		{
			Mesh->SetScalarParameterValueOnMaterials(Name, Level01 * LampOn);
		}
	};
	Show(Params.HeadLight, Lamps.Head01);
	Show(Params.TailLight, Lamps.Tail01);
	Show(Params.BrakeLight, Lamps.Brake01);
	Show(Params.LeftBlinker, Lamps.Left01);
	Show(Params.RightBlinker, Lamps.Right01);
	Show(Params.ReverseLight, Lamps.Reverse01);
}
