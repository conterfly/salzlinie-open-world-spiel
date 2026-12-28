// Ablauf des Wetters, Böen, Blitz, Regentropfen und Nebel. Asset: /Game/SL/Render/023_Wetter/DA_WeatherSettings

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SLTypes.h"

#include "SLWeatherSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;
class USLClimateDef;
class USLWeatherDef;

/** Aussehen dessen, was durch die Luft fliegt: Regentropfen oder Sand. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLFallLook
{
	GENERATED_BODY()

	FSLFallLook() = default;
	FSLFallLook(float InSpeedMs, float InStreakSec, float InWidthCm, float InBrightnessFactor, const FLinearColor& InColor)
		: SpeedMs(InSpeedMs), StreakSec(InStreakSec), WidthCm(InWidthCm), BrightnessFactor(InBrightnessFactor), Color(InColor) {}

	/** Mittleres Tempo nach unten. Jeder Tropfen weicht um bis zu 20 % ab, bei 7,5 sind es 6 bis 9 m/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall", meta = (ClampMin = "0", ClampMax = "20"))
	float SpeedMs = 7.5f;

	/** Belichtungszeit. So lange fliegt ein Tropfen, während er im Bild einen Strich zieht. Schneller heißt längerer Strich. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall", meta = (ClampMin = "0.001", ClampMax = "0.1", Units = "s"))
	float StreakSec = 0.035f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall", meta = (ClampMin = "0.05", ClampMax = "50", Units = "cm"))
	float WidthCm = 0.35f;

	/** Helligkeit im Vergleich zum Himmel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall", meta = (ClampMin = "0", ClampMax = "4"))
	float BrightnessFactor = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall")
	FLinearColor Color = FLinearColor::White;
};

UCLASS(BlueprintType)
class SLRENDER_API USLWeatherSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	static constexpr int32 WeatherCount = 8;

	/** nullptr, wenn das Asset unvollständig ist. */
	const USLWeatherDef* FindWeather(ESLWeather Weather) const;

	/** Klima dieser Region, sonst das erste der Liste. nullptr ohne Klimatabellen. */
	const USLClimateDef* FindClimate(FName RegionId) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** In der Reihenfolge von ESLWeather. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (SLRequired))
	TArray<TObjectPtr<USLWeatherDef>> Weathers;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (SLRequired))
	TArray<TObjectPtr<USLClimateDef>> Climates;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather")
	ESLWeather StartWeather = ESLWeather::Fair;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather")
	FName StartRegionId = TEXT("Region.PortHalden");

	/** Gleiche Zahl, gleiche Wetterfolge in jedem neuen Spiel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (ClampMin = "0", ClampMax = "2000000000"))
	int32 SeedNumber = 23;

	/** Echte Zeit vom Beginn eines Wechsels bis zum nächsten. Nach dem längsten Übergang bleiben mindestens 6 min. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "11", ClampMax = "120", Units = "min"))
	float MinStayMin = 11.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "11", ClampMax = "120", Units = "min"))
	float MaxStayMin = 19.0f;

	/** So oft darf dasselbe Wetter gleich noch einmal kommen. 1 = höchstens doppelt so lang wie MaxStayMin. Gilt nicht für das übliche Wetter einer Region. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0", ClampMax = "10"))
	int32 MaxRepeatCount = 1;

	/** Übergang zwischen ähnlichem Wetter in echter Zeit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "1", ClampMax = "300", Units = "s"))
	float MinBlendSec = 120.0f;

	/** Übergang zwischen ganz verschiedenem Wetter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "1", ClampMax = "300", Units = "s"))
	float MaxBlendSec = 300.0f;

	/** Echte Sekunden je Spielstunde. Springt die Uhr vor, läuft das Wetter um so viel weiter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "1", ClampMax = "3600", Units = "s"))
	float GameHourSec = 120.0f;

	/** 0 = Es folgt fast nur ähnliches Wetter. 1 = Jedes Wetter folgt gleich oft auf jedes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Time", meta = (ClampMin = "0", ClampMax = "1"))
	float SurpriseShare01 = 0.15f;

	/** Böen sind um so viel stärker als der mittlere Wind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wind", meta = (ClampMin = "0", ClampMax = "1"))
	float GustShare01 = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wind", meta = (ClampMin = "1", ClampMax = "60", Units = "s"))
	float GustSec = 9.0f;

	/** Dorthin weht der Wind meistens. 0 = Osten, 90 = Süden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wind", meta = (ClampMin = "0", ClampMax = "360", Units = "deg"))
	float MainWindDeg = 20.0f;

	/** So weit weicht er bei jedem Wechsel höchstens davon ab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wind", meta = (ClampMin = "0", ClampMax = "180", Units = "deg"))
	float WindSpreadDeg = 60.0f;

	/** Weiter reicht der räumliche Nebel nicht, dahinter rechnet die Engine einfach. In ihm stehen Lichtstrahlen und Schatten der Wolken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fog", meta = (ClampMin = "50", ClampMax = "10000", Units = "m"))
	float FogRangeM = 1500.0f;

	/** 0 streut nach allen Seiten, 0,9 fast nur nach vorn. Mehr macht Strahlen gegen die Sonne deutlicher. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fog", meta = (ClampMin = "0", ClampMax = "0.9"))
	float FogForward01 = 0.5f;

	/** Bei diesem Niederschlag sind alle Tropfen des Regenvolumens zu sehen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall", meta = (ClampMin = "1", ClampMax = "100"))
	float FullRainMmH = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall")
	FSLFallLook Rain = FSLFallLook(7.5f, 0.035f, 0.35f, 0.35f, FLinearColor(0.85f, 0.92f, 1.0f));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall")
	FSLFallLook Dust = FSLFallLook(0.6f, 0.01f, 1.2f, 0.5f, FLinearColor(0.75f, 0.52f, 0.28f));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall", meta = (SLRequired))
	TObjectPtr<UStaticMesh> FallMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fall", meta = (SLRequired))
	TObjectPtr<UMaterialInterface> FallMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (ClampMin = "1", ClampMax = "600", Units = "s"))
	float MinStrikeSec = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (ClampMin = "1", ClampMax = "600", Units = "s"))
	float MaxStrikeSec = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (ClampMin = "0.1", ClampMax = "20", Units = "km"))
	float MinStrikeKm = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (ClampMin = "0.1", ClampMax = "20", Units = "km"))
	float MaxStrikeKm = 6.0f;

	/** Schall braucht für einen Kilometer 2,9 s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (ClampMin = "0", ClampMax = "10", Units = "s"))
	float ThunderPerKmSec = 2.9f;

	/** Alle Lichtimpulse eines Blitzes zusammen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (ClampMin = "0.05", ClampMax = "2", Units = "s"))
	float FlashSec = 0.4f;

	/** Lichtstärke. 200 Millionen cd geben in 1 km Entfernung 200 lx, so viel wie ein helles Zimmer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (ClampMin = "0", ClampMax = "10000000000"))
	float FlashCd = 200000000.0f;

	/** So hell glüht die Wolke rund um den Blitz von innen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (ClampMin = "0", ClampMax = "1000000"))
	float CloudGlowCdPerM2 = 3000.0f;

	/** Leuchtdichte des Blitzkanals. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (ClampMin = "0", ClampMax = "10000000"))
	float BoltCdPerM2 = 200000.0f;

	/** Verästelte Blitze, der Fuß liegt im Nullpunkt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lightning", meta = (SLRequired))
	TArray<TObjectPtr<UStaticMesh>> BoltMeshes;
};
