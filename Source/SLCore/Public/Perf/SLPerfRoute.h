// Messroute: Strecke, Dauer, Uhrzeit und Wetter einer festen Kamerafahrt. Jede Leistungsmessung fliegt dieselbe Strecke (Master 5).
// Asset: /Game/SL/Core/008_Automatische-Tests/DA_PerfRoute_M1. Zum Verschieben der Punkte dient ASLPerfRouteActor.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SLTypes.h"

#include "SLPerfRoute.generated.h"

UCLASS(BlueprintType)
class SLCORE_API USLPerfRoute : public UDataAsset
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* M1PackageName = TEXT("/Game/SL/Core/008_Automatische-Tests/DA_PerfRoute_M1");

	/** Darunter umschließt die Strecke nichts. */
	static constexpr int32 MinPointCount = 3;

	/** Lädt die Route. Fehlt das Asset, nullptr. */
	static USLPerfRoute* Load(const TCHAR* PackageName = M1PackageName);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** Kameraorte in der Welt in cm. Die Strecke ist geschlossen: Nach dem letzten Punkt folgt der erste. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Route", meta = (SLRequired))
	TArray<FVector> Points;

	/** Dauer eines Umlaufs, also eines Laufs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Route", meta = (ClampMin = "10", ClampMax = "600", Units = "s"))
	float LapSec = 60.0f;

	/** So weit voraus blickt die Kamera. Dadurch schwenkt sie weich um Ecken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Route", meta = (ClampMin = "0.1", ClampMax = "10", Units = "s"))
	float LookAheadSec = 2.4f;

	/** Gewertete Läufe. Davor läuft immer ein Umlauf ohne Wertung, in dem Shader und Texturen fertig werden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Measure", meta = (ClampMin = "1", ClampMax = "20"))
	int32 RunCount = 3;

	/** Ruhe vor jedem Lauf, damit sich Belichtung und Lumen einstellen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Measure", meta = (ClampMin = "0", ClampMax = "120", Units = "s"))
	float WarmUpSec = 10.0f;

	/** Erlaubter Abstand zwischen dem schnellsten und dem langsamsten Lauf, bezogen auf das Mittel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Measure", meta = (ClampMin = "0.1", ClampMax = "50", Units = "Percent"))
	float MaxSpreadPct = 3.0f;

	/** Spielzeit zu Beginn jedes Laufs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Conditions", meta = (ClampMin = "0", ClampMax = "23.99", Units = "Hours"))
	float StartHour = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Conditions")
	ESLWeather Weather = ESLWeather::Clear;

	/** Fester Zufallswert zu Beginn jedes Laufs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Conditions", meta = (ClampMin = "0", ClampMax = "1000000"))
	int32 SeedNumber = 8;
};
