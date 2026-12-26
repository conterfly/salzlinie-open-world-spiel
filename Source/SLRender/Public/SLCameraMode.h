// Ein Kameramodus: Werte als Data Asset und die Berechnung dazu.
// Assets: /Game/SL/Render/029_Kamera/DA_CameraMode_<Name>

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SLCameraPose.h"

#include "SLCameraMode.generated.h"

UENUM(BlueprintType)
enum class ESLCameraMotion : uint8
{
	/** Kreist hinter der Figur, gesteuert mit Maus oder Stick. */
	Follow,
	/** Bleibt stehen, wo sie beim Wechsel war. */
	Free
};

/** Werte eines Modus. Sie kommen aus SourceData/029_Kamera/SLCameraModes.csv und gehören danach dem Nutzer. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLCameraModeValues
{
	GENERATED_BODY()

	/** Unter diesem Tag ruft ISLCameraDirector::PushMode den Modus auf. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (SLRequired, Categories = "SL.Camera"))
	FGameplayTag Mode;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera")
	ESLCameraMotion Motion = ESLCameraMotion::Follow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "2000"))
	float DistanceCm = 320.0f;

	/** Drehpunkt über der Mitte der Figur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "-100", ClampMax = "500"))
	float HeightCm = 60.0f;

	/** Versatz nach rechts, negativ nach links. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "-200", ClampMax = "200"))
	float ShoulderCm = 0.0f;

	/** Waagerechtes Sichtfeld bei 16:9, im Stand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "20", ClampMax = "120"))
	float FovDeg = 75.0f;

	/** Sichtfeld ab FastSpeedKmh. Dazwischen wächst es gleichmäßig. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "20", ClampMax = "120"))
	float FastFovDeg = 75.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "1", ClampMax = "500"))
	float FastSpeedKmh = 200.0f;

	/** Nachlauf hinter Fahrtrichtung und Tempo. 0: Die Kamera dreht sich nur mit Maus oder Stick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "2"))
	float LagSec = 0.0f;

	/** Glättet Bordsteine, Stufen und Federung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "1"))
	float HeightLagSec = 0.08f;

	/** So lange nach der letzten Blickeingabe schwenkt die Kamera hinter die Figur zurück. 0: nie. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "60"))
	float RecenterDelaySec = 0.0f;

	/** Zeitkonstante des Rückschwenks. Nach dem Fünffachen fehlen noch rund 4 %. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "0.05", ClampMax = "5"))
	float RecenterSec = 0.25f;

	/** Neigung des Blicks nach dem Rückschwenk. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "-89", ClampMax = "89"))
	float RecenterPitchDeg = -8.0f;

	/** Schräglage in der Kurve bei einer Querbeschleunigung von 1 g und darüber. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "3"))
	float MaxRollDeg = 0.0f;

	/** Blick nach unten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "-89", ClampMax = "0"))
	float MinPitchDeg = -70.0f;

	/** Blick nach oben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "89"))
	float MaxPitchDeg = 70.0f;

	/** Maus und Stick im Verhältnis zur Grundeinstellung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "0.05", ClampMax = "2"))
	float LookFactor = 1.0f;
};

/** Was der Modus über die Figur wissen muss. */
struct FSLCameraTarget
{
	/** Mitte der Figur in der Welt. */
	FVector Center = FVector::ZeroVector;

	FRotator Heading = FRotator::ZeroRotator;
	FVector VelocityCmPerSec = FVector::ZeroVector;

	/** Blickrichtung des Spielers, Winkel zwischen -180 und 180. */
	FRotator Look = FRotator::ZeroRotator;

	/** Zeit seit der letzten Bewegung von Maus oder Stick. */
	double LookIdleSec = 0.0;
};

/** Gedächtnis eines laufenden Modus. Das Data Asset selbst ändert sich im Spiel nie. */
struct FSLCameraModeState
{
	/** false: Der nächste Aufruf übernimmt die Figur, wie sie ist, ohne Nachlauf. */
	bool bStarted = false;

	double CenterZ = 0.0;
	double HeadingYawDeg = 0.0;
	FVector VelocityCmPerSec = FVector::ZeroVector;
	double RollDeg = 0.0;

	/** Drehgeschwindigkeit des Rückschwenks in Grad je Sekunde. */
	double RecenterYawSpeed = 0.0;
	double RecenterPitchSpeed = 0.0;
};

UCLASS(BlueprintType)
class SLRENDER_API USLCameraMode : public UDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * Lage der Kamera für dieses Bild. In Folge-Modi ist Rotation zugleich die neue Blickrichtung des Spielers,
	 * abgesehen von der Schräglage. Freie Modi berechnen nichts, dort hält der Kameramanager das letzte Bild fest.
	 */
	FSLCameraPose Update(double DeltaTime, const FSLCameraTarget& Target, FSLCameraModeState& State) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ShowOnlyInnerProperties))
	FSLCameraModeValues Values;

private:
	/** Dreht den Blick mit der Figur mit und nach einer Pause hinter sie zurück. */
	FRotator UpdateLook(double DeltaTime, const FSLCameraTarget& Target, FSLCameraModeState& State) const;

	/** Schräglage aus der Querbeschleunigung. Positiv neigt nach rechts, also in eine Rechtskurve hinein. */
	void UpdateRoll(double DeltaTime, const FSLCameraTarget& Target, FSLCameraModeState& State) const;
};
