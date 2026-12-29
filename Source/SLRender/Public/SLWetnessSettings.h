// Nässe, Pfützen, Haftung, Bodenwasser. Asset: /Game/SL/Render/026_Nasse-Oberflaechen/DA_WetnessSettings

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"

#include "SLWetnessSettings.generated.h"

class UMaterialParameterCollection;
class UTextureRenderTarget2D;

/** So viel Haftung bleibt einer Oberfläche, wenn sie ganz nass ist. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLWetFriction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Friction", meta = (SLRequired, Categories = "SL.Surface"))
	FGameplayTag Type;

	/** Faktor auf den trockenen Reibwert. Über 1 heißt: Nass greift es besser, z. B. Sand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Friction", meta = (ClampMin = "0.1", ClampMax = "1.5"))
	float WetFrictionFactor = 0.69f;
};

/** Ein Punkt der Kurve „so nass, so viel vom Verlust“. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLWetFrictionPoint
{
	GENERATED_BODY()

	FSLWetFrictionPoint() = default;
	FSLWetFrictionPoint(float InWetnessPct, float InLossShare01) : WetnessPct(InWetnessPct), LossShare01(InLossShare01) {}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Friction", meta = (ClampMin = "0", ClampMax = "100"))
	float WetnessPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Friction", meta = (ClampMin = "0", ClampMax = "1"))
	float LossShare01 = 0.0f;
};

/** Zeiten sind echte Minuten bei Zeitfaktor 1, wie beim Wetter. Nur das Bodenwasser rechnet in Spieltagen. */
UCLASS(BlueprintType)
class SLRENDER_API USLWetnessSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Faktor auf den trockenen Reibwert bei dieser Nässe. Ohne Zeile in WetFrictions gilt der Standardwert von FSLWetFriction. */
	float GetFrictionFactor(const FGameplayTag& Type, float WetnessPct) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** Von trocken bis ganz nass bei 6 mm/h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wetting", meta = (ClampMin = "1", ClampMax = "3600", Units = "s"))
	float WetSec = 90.0f;

	/** Dasselbe bei 25 mm/h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wetting", meta = (ClampMin = "1", ClampMax = "3600", Units = "s"))
	float HeavyWetSec = 30.0f;

	/** Bis die Pfützen bei 6 mm/h voll sind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wetting", meta = (ClampMin = "1", ClampMax = "7200", Units = "s"))
	float PuddleFillSec = 240.0f;

	/** Von ganz nass bis trocken bei Sonne und 30 Grad. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Drying", meta = (ClampMin = "0.1", ClampMax = "600", Units = "min"))
	float DrySunMin = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Drying", meta = (ClampMin = "0.1", ClampMax = "600", Units = "min"))
	float DryOvercastMin = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Drying", meta = (ClampMin = "0.1", ClampMax = "600", Units = "min"))
	float DryNightMin = 25.0f;

	/** Licht am Boden, ab dem die Sonne voll trocknet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Drying", meta = (ClampMin = "1", ClampMax = "150000"))
	float SunLx = 80000.0f;

	/** Licht am Boden unter geschlossenen Wolken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Drying", meta = (ClampMin = "1", ClampMax = "150000"))
	float OvercastLx = 12000.0f;

	/** So viel schneller trocknet es je Grad über 30, darunter langsamer. Wirkt nur auf den Teil der Sonne. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Drying", meta = (ClampMin = "0", ClampMax = "0.2"))
	float WarmthShare01 = 0.03f;

	/** So viel schneller trocknet es je m/s Wind über 3 m/s, darunter langsamer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Drying", meta = (ClampMin = "0", ClampMax = "0.2"))
	float WindShare01 = 0.04f;

	/** Volle Pfützen brauchen so viel mal länger als ein nasser Film. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Drying", meta = (ClampMin = "1", ClampMax = "20"))
	float PuddleDryFactor = 3.0f;

	/** So viel Wasser hält der Boden, das Gras und Bäume erreichen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Soil", meta = (ClampMin = "1", ClampMax = "500", Units = "mm"))
	float SoilCapacityMm = 80.0f;

	/** Wasser im Boden zu Beginn eines neuen Spiels. Die Geschichte beginnt in einem trockenen Jahr. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Soil", meta = (ClampMin = "0", ClampMax = "500", Units = "mm"))
	float StartSoilMm = 26.0f;

	/** Das verdunstet an einem Spieltag bei 20 Grad im Mittel, je Grad 5 % mehr oder weniger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Soil", meta = (ClampMin = "0", ClampMax = "30", Units = "mm"))
	float SoilLossMm = 3.0f;

	/** Unter diesem Anteil der Kapazität leiden die Pflanzen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Soil", meta = (ClampMin = "0.05", ClampMax = "1"))
	float DroughtStart01 = 0.4f;

	/** So viele Spieltage mit leerem Boden dauert es, bis alles vertrocknet ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Soil", meta = (ClampMin = "1", ClampMax = "365"))
	float DroughtDays = 24.0f;

	/** So viele Spieltage nach gutem Regen ist wieder alles grün. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Soil", meta = (ClampMin = "1", ClampMax = "365"))
	float RecoverDays = 6.0f;

	/** Je Oberfläche eine Zeile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Friction", meta = (SLRequired, TitleProperty = "Type"))
	TArray<FSLWetFriction> WetFrictions;

	/** Aufsteigend. Schon ein dünner Film kostet viel Haftung, der Rest des Wassers wenig. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Friction", meta = (SLRequired, TitleProperty = "WetnessPct"))
	TArray<FSLWetFrictionPoint> FrictionCurve = { { 0.0f, 0.0f }, { 20.0f, 0.55f }, { 50.0f, 0.85f }, { 100.0f, 1.0f } };

	/** Ab dieser Tiefe schwimmen Reifen auf. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Friction", meta = (ClampMin = "0.1", ClampMax = "10", Units = "cm"))
	float HydroplaneDepthCm = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Friction", meta = (ClampMin = "10", ClampMax = "300", Units = "km/h"))
	float HydroplaneSpeedKmh = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Friction", meta = (ClampMin = "0.05", ClampMax = "1"))
	float HydroplaneFrictionFactor = 0.25f;

	/** So lange bleibt die Bahn hinter einem Reifen dünner benetzt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Tracks", meta = (ClampMin = "0.1", ClampMax = "60", Units = "s"))
	float TireClearSec = 5.0f;

	/** Diesen Anteil der Nässe drückt ein Reifen zur Seite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Tracks", meta = (ClampMin = "0", ClampMax = "1"))
	float TireClear01 = 0.6f;

	/** Ein nasses Auto oder eine nasse Figur trocknet unter Dach in dieser Zeit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Drying", meta = (ClampMin = "0.1", ClampMax = "600", Units = "min"))
	float MoverDryMin = 8.0f;

	/** MPC_World mit Nässe, Pfützen und den Lagen der drei Karten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Materials", meta = (SLRequired))
	TObjectPtr<UMaterialParameterCollection> WorldParams;

	/** Höchster Punkt über jeder Stelle rund um die Kamera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Materials", meta = (SLRequired))
	TObjectPtr<UTextureRenderTarget2D> RoofTexture;

	/** Tiefe der Senken rund um die Kamera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Materials", meta = (SLRequired))
	TObjectPtr<UTextureRenderTarget2D> PuddleTexture;

	/** Bahnen, auf denen Reifen das Wasser verdrängt haben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Materials", meta = (SLRequired))
	TObjectPtr<UTextureRenderTarget2D> TireTexture;
};
