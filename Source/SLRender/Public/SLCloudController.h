// Steuert die Wolken einer Karte: Himmelsbild überblenden, mit dem Wind ziehen, Flug durch eine Wolke. Sitzt an ASLSkyRig.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SLCloudField.h"
#include "SLSkyState.h"
#include "UObject/SoftObjectPtr.h"

#include "SLCloudController.generated.h"

class UMaterialParameterCollectionInstance;
class USLCloudSettings;
class UVolumetricCloudComponent;

/** Was der Nachthimmel wissen muss. Alle Vektoren sind Einheitsvektoren in Weltachsen. */
struct FSLNightView
{
	FVector ToMoon = FVector::UpVector;

	/** Vom Mond zur Sonne. Davon hängt ab, welche Seite leuchtet. */
	FVector MoonToSun = FVector::UpVector;

	/** Drehung des Sternenhimmels aus USLSunMath::GetStarRotation. Sein Nordpol ist oben im Mondgesicht. */
	FQuat StarRotation = FQuat::Identity;
};

/** Tickt nicht selbst. ASLSkyRig ruft Advance auf, damit Licht und Wolken im selben Frame zusammenpassen. */
UCLASS(Config = Game)
class SLRENDER_API USLCloudController : public UActorComponent
{
	GENERATED_BODY()

public:
	USLCloudController();

	/** DA_CloudSettings. Fehlt es, gelten mit einer Warnung im Log die Standardwerte der Klasse und es gibt keine Wolken. */
	static const USLCloudSettings& LoadSettings();

	/** Überträgt Aufbau und Kosten auf die Komponente der Engine und stellt beim ersten Mal das Startbild ein. */
	const USLCloudSettings& SetUp(UVolumetricCloudComponent& Clouds);

	/** Blendet in Seconds vom jetzigen Bild auf dieses, auch mitten in einem anderen Wechsel. 0 = sofort. */
	UFUNCTION(BlueprintCallable, Category = "SL|Sky")
	void SetSky(const FSLSkyState& NewSky, float Seconds);

	/** Ein Schritt in echten Sekunden. Camera ist der Ort des Betrachters in cm. */
	void Advance(UVolumetricCloudComponent& Clouds, double Seconds, const FVector& Camera);

	/** Ein Blitz, der die Wolke von innen erhellt. Ort in cm. */
	void SetFlash(const FVector& Place, double CdPerM2) const;

	/** Schreibt Mond und Sterne nach MPC_Sky. */
	void SetNight(const FSLNightView& Night) const;

	/** Himmel in diesem Moment, auch mitten im Überblenden. */
	const FSLSkyState& GetState() const { return State; }

	bool IsBlending() const { return BlendLeftSec > 0.0; }

	/** Rechnet dieselben Wolken wie das Bild: Dichte und Sonnenlicht an einem Ort. */
	const FSLCloudField& GetField() const { return Field; }

	/** Sicht am Ort der Kamera in Metern. Außerhalb von Wolken sehr groß. */
	double GetSightM() const;

	/** Zug der unteren Schicht in m/s, XY in Weltachsen. */
	FVector2D GetDriftMs() const { return DriftDirection * DriftSpeedMs; }

private:
	/** 1/m, mitten in einer Wolke größer 0. */
	double GetInsideDensityPerM() const;

	/** nullptr ohne MPC_Sky. */
	UMaterialParameterCollectionInstance* GetParams() const;

	void WriteClouds(const FVector& Camera) const;

	/** Bei wolkenlosem Himmel zeichnet die Engine nichts und braucht keine GPU-Zeit. */
	void ShowClouds(UVolumetricCloudComponent& Clouds) const;

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLCloudSettings> SettingsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLCloudSettings> Settings;

	UPROPERTY(Transient)
	FSLSkyState State;

	FSLSkyState From;
	FSLSkyState Target;
	double BlendSec = 0.0;
	double BlendLeftSec = 0.0;

	FSLCloudField Field;

	/** Letzte Windrichtung. Bei Windstille ziehen die Wolken langsam so weiter. */
	FVector2D DriftDirection = FVector2D(1.0, 0.0);
	double DriftSpeedMs = 0.0;

	/** 0 = klare Luft an der Kamera, 1 = mitten in einer Wolke. */
	double Inside01 = 0.0;
};
