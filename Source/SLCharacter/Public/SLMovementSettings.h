// Alle Zahlen der Bewegung zu Fuß. Asset: /Game/SL/Character/031_Laufen/DA_Movement_Default

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SLMovementTypes.h"

#include "SLMovementSettings.generated.h"

/** Wirkung eines Untergrunds auf das Tempo. */
USTRUCT(BlueprintType)
struct SLCHARACTER_API FSLSurfaceSpeed
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface", meta = (SLRequired, Categories = "SL.Surface"))
	FGameplayTag Type;

	/** 0,8 heißt 20 % langsamer als auf Asphalt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface", meta = (ClampMin = "0.1", ClampMax = "1.5"))
	float SpeedFactor = 1.0f;
};

UCLASS(BlueprintType)
class SLCHARACTER_API USLMovementSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Tempo einer Gangart auf Asphalt in cm/s. */
	double GetSpeedCmPerSec(ESLGait Gait) const;

	/** 1,0, wenn es für den Untergrund keine Zeile gibt. */
	float GetSurfaceFactor(const FGameplayTag& Type) const;

	/** Faktor auf das Tempo, wenn die Füße so tief einsinken. */
	float GetSinkFactor(float SinkCm) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "0.5", ClampMax = "3"))
	float WalkMps = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "1", ClampMax = "6"))
	float JogMps = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "2", ClampMax = "12"))
	float SprintMps = 6.5f;

	/** Vom Stand bis zum Joggen. Bis zum Sprint dauert es entsprechend länger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "0.05", ClampMax = "3"))
	float AccelerateSec = 0.35f;

	/** Weg vom Loslassen im Sprint bis zum Stand. Aus dem Joggen ist er entsprechend kürzer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "0.2", ClampMax = "10"))
	float StopDistanceM = 1.8f;

	/** So viel länger ist der Anhalteweg auf ganz nassem Boden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "1", ClampMax = "3"))
	float WetStopFactor = 1.15f;

	/** So stark drückt ein Schuh beim Gehen auf den Boden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "5", ClampMax = "500"))
	float FootPressureKpa = 60.0f;

	/** Wer so tief einsinkt, kommt nur noch mit DeepSpeedFactor voran. Dazwischen wird gemischt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "1", ClampMax = "100", Units = "cm"))
	float DeepSinkCm = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "0.1", ClampMax = "1"))
	float DeepSpeedFactor = 0.4f;

	/** Drehung der Figur in Laufrichtung, je Sekunde. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "90", ClampMax = "2000"))
	float TurnDeg = 540.0f;

	/** Ab diesem Ausschlag des Sticks joggt die Figur, darunter geht sie. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "0.2", ClampMax = "1"))
	float JogStick01 = 0.6f;

	/** Höhe der Füße im Scheitel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Jump", meta = (ClampMin = "0.1", ClampMax = "3"))
	float JumpHeightM = 0.55f;

	/** Anteil der Beschleunigung, der in der Luft wirkt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Jump", meta = (ClampMin = "0", ClampMax = "1"))
	float AirControl01 = 0.1f;

	/** Höchstes Hindernis, das die Figur ohne Sprung übersteigt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Ground", meta = (ClampMin = "0", ClampMax = "100"))
	float StepHeightCm = 45.0f;

	/** Steiler geht die Figur nicht hinauf. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Ground", meta = (ClampMin = "0", ClampMax = "80"))
	float MaxSlopeDeg = 44.0f;

	/** So weit darf die Mitte der Figur über eine Kante hinaus, bevor sie hinuntersteigt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Ground", meta = (ClampMin = "0", ClampMax = "34"))
	float PerchRadiusCm = 15.0f;

	/** Bewegt sich der Boden schneller, z. B. ein Autodach, meldet die Figur, dass sie dort nicht stehen kann. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Ground", meta = (ClampMin = "1", ClampMax = "100"))
	float MaxBaseKmh = 10.0f;

	/** Abstand zwischen zwei Abfragen des Untergrunds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface", meta = (ClampMin = "0.02", ClampMax = "1"))
	float SurfaceCheckSec = 0.1f;

	/** Nur Untergründe, die das Tempo ändern. Alle anderen gelten wie Asphalt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Surface", meta = (SLRequired, TitleProperty = "Type"))
	TArray<FSLSurfaceSpeed> SurfaceSpeeds;

	/** So tief darf das Becken sinken, damit der tiefere Fuß den Boden erreicht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Feet", meta = (ClampMin = "0", ClampMax = "50"))
	float PelvisDropCm = 25.0f;

	/** Zeitkonstante, mit der Füße und Becken einer Stufe folgen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Feet", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float FootBlendSec = 0.04f;

	/** So weit voraus sucht ein schwingender Fuß den Boden, damit er vor der Stufe hochkommt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Feet", meta = (ClampMin = "0", ClampMax = "0.5"))
	float FootLookAheadSec = 0.08f;

	/** Weiter weg lässt sich nichts benutzen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Interaction", meta = (ClampMin = "0.5", ClampMax = "10"))
	float InteractRangeM = 2.0f;

	/** Ein Auto ist groß, und die Figur läuft selbst zu seiner Tür (Modul 050). Gilt für den Objekttyp Vehicle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Interaction", meta = (ClampMin = "0.5", ClampMax = "10"))
	float VehicleRangeM = 3.0f;

	/** Voller Winkel um die Blickrichtung, also je zur Hälfte nach links und rechts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Interaction", meta = (ClampMin = "10", ClampMax = "360"))
	float InteractAngleDeg = 60.0f;

	/** Abstand zwischen zwei Suchen nach einem Ziel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Interaction", meta = (ClampMin = "0.02", ClampMax = "1"))
	float InteractCheckSec = 0.1f;

	/** Kommt die Kamera näher an die Figur, blendet sie der eigene Spieler aus. Der Schatten bleibt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "200"))
	float HideBodyCm = 50.0f;
};
