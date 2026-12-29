// Gemeinsame Datentypen aus Master 4.2. Änderungen nur additiv und mit Eintrag in Docs/STATUS.md.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/ObjectPtr.h"

#include "SLTypes.generated.h"

class AActor;

/** Die 8 Wetterzustände aus Master 1.4. */
UENUM(BlueprintType)
enum class ESLWeather : uint8
{
	Clear,
	Fair,
	Cloudy,
	Overcast,
	Fog,
	Rain,
	Thunderstorm,
	Sandstorm
};

/** Lebenslauf einer Mission. */
UENUM(BlueprintType)
enum class ESLMissionState : uint8
{
	Locked,
	Available,
	Active,
	Succeeded,
	Failed
};

/** Untergrund an einem Ort. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLSurfaceState
{
	GENERATED_BODY()

	/** Reibwert bei diesem Tempo. In tiefem Wasser schwimmt der Reifen ab HydroplaneSpeedKmh auf, kurz davor lässt er schon nach. */
	float GetFriction(float SpeedKmh) const;

	/** So tief drückt sich eine Last ein, z. B. ein Schuh mit 60 kPa. 0 auf hartem Boden. */
	float GetSinkCm(float PressureKpa) const;

	/** Rollwiderstand eines Reifens samt der Arbeit, die Spur in den weichen Boden zu drücken. */
	float GetTireResistance(float LoadN, float WidthCm, float RadiusCm) const;

	/** So tief steht ein rollender Reifen im Boden. Je tiefer, desto länger liegt er auf und desto mehr trägt ihn. */
	float GetTireSinkCm(float LoadN, float WidthCm, float RadiusCm) const;

	/** Art des Untergrunds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	FGameplayTag Type;

	/** Reibwert bei langsamer Fahrt, 1,0 entspricht griffigem Asphalt. Reifen fragen GetFriction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float Friction = 1.0f;

	/** Nässe, 0 bis 100. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float WetnessPct = 0.0f;

	/** Tiefe stehenden Wassers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float WaterDepthCm = 0.0f;

	/** Rollwiderstand als Anteil der Radlast, 0,013 entspricht Asphalt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float RollingResistance = 0.013f;

	/** Ab diesem Tempo trägt das Wasser den Reifen. 0 = hier nie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float HydroplaneSpeedKmh = 0.0f;

	/** Reibwert eines Reifens, der aufschwimmt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float HydroplaneFriction = 0.25f;

	/** Neigung des Bodens. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	FVector Normal = FVector::UpVector;

	/** Wasser in der obersten Bodenschicht, 0 staubtrocken, 40 feucht, 90 Matsch. Asphalt und Beton haben keine. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float MoisturePct = 0.0f;

	/** Dicke der Schicht, die nachgibt. 0 = harter Boden. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float SoftDepthCm = 0.0f;

	/** Bei diesem Druck sinkt etwas 1 cm tief ein. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float StiffnessKpa = 0.0f;

	/** So viel wirbelt auf, 0 bis 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float Dust01 = 0.0f;

	/** Wärme an der Oberfläche. In der Sonne viel mehr als in der Luft. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Surface")
	float TemperatureC = 20.0f;
};

/** Fahrspur in der Nähe eines Ortes. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLLaneInfo
{
	GENERATED_BODY()

	/** INDEX_NONE, wenn es keine Spur gibt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Road")
	int32 LaneId = INDEX_NONE;

	/** Nächster Punkt auf der Spurmitte, Weltposition in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Road")
	FVector Position = FVector::ZeroVector;

	/** Fahrtrichtung, normiert. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Road")
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Road")
	float SpeedLimitKmh = 0.0f;
};

/** Wetter samt laufendem Übergang von Current nach Target. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLWeatherState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Weather")
	ESLWeather Current = ESLWeather::Clear;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Weather")
	ESLWeather Target = ESLWeather::Clear;

	/** Fortschritt des Übergangs, 0 bis 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Weather")
	float Alpha = 0.0f;

	/** Niederschlag in mm je Stunde. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Weather")
	float RainMmH = 0.0f;

	/** Windrichtung und Windstärke in m/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Weather")
	FVector WindMs = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Weather")
	float TemperatureC = 20.0f;
};

/** Eingaben für ein Fahrzeug. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLVehicleInput
{
	GENERATED_BODY()

	/** -1 bis 1. Negativ heißt: bis zum Stand bremsen und danach rückwärts fahren. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Vehicle")
	float Throttle = 0.0f;

	/** 0 bis 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Vehicle")
	float Brake = 0.0f;

	/** -1 (links) bis 1 (rechts). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Vehicle")
	float Steer = 0.0f;

	/** 0 bis 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Vehicle")
	float Handbrake = 0.0f;
};

/** Zustand eines Fahrzeugs. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLVehicleState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Vehicle")
	float SpeedKmh = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Vehicle")
	float EngineRpm = 0.0f;

	/** Tankfüllung, 0 bis 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Vehicle")
	float Fuel01 = 0.0f;

	/** Schaden, 0 (heil) bis 1 (zerstört). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Vehicle")
	float Damage01 = 0.0f;

	/** -1 rückwärts, 0 Leerlauf, ab 1 vorwärts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Vehicle")
	int32 Gear = 0;
};

/** Ein Treffer oder Aufprall. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLHitInfo
{
	GENERATED_BODY()

	/** Verursacher, kann fehlen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Damage")
	TObjectPtr<AActor> Instigator = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Damage")
	TObjectPtr<AActor> Target = nullptr;

	/** Weltposition in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Damage")
	FVector Location = FVector::ZeroVector;

	/** Impuls in kg*cm/s, wie ihn Chaos erwartet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Damage")
	FVector Impulse = FVector::ZeroVector;

	/** Tempo, mit dem beide aufeinandertreffen. 0, wenn es keine Rolle spielt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Damage")
	float SpeedKmh = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Damage")
	float Damage = 0.0f;

	/** Schadensart. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Damage")
	FGameplayTag Type;
};

/** Eine begangene oder beobachtete Tat. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLCrimeEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Law")
	FGuid Id;

	/** Art der Tat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Law")
	FGameplayTag Type;

	/** Weltposition in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Law")
	FVector Location = FVector::ZeroVector;

	/** Spielstunden seit Beginn, siehe USLWorldClockSubsystem::GetTotalGameHours. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Law")
	double GameTime = 0.0;

	/** Schwere, 1 bis 5. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Law")
	int32 Severity = 1;

	/** Tatverdächtiger, kann fehlen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Law")
	TObjectPtr<AActor> Suspect = nullptr;
};

/** Eine Erinnerung eines Passanten. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLMemoryEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|AI")
	FGuid Npc;

	/** Thema der Erinnerung. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|AI")
	FGameplayTag Type;

	/** -1 (Hass) bis 1 (Zuneigung). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|AI")
	float Feeling = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|AI")
	int32 GameDay = 0;
};

/** Eine Buchung. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLMoneyPayload
{
	GENERATED_BODY()

	/** Betrag in Cent, negativ bei Ausgaben. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Economy")
	int64 Cents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Economy")
	FGameplayTag Reason;
};
