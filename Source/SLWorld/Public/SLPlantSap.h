// Was aus einer Pflanze kommt, wenn man sie schneidet oder anbohrt: Saft, Milch, Harz oder Schleim.
//
// Hier stehen nur Werte und Rechnung. Schneiden und Auffangen bauen darauf auf, Tropfen und Flecken auch.

#pragma once

#include "CoreMinimal.h"

#include "SLPlantSap.generated.h"

UENUM(BlueprintType)
enum class ESLSapKind : uint8
{
	/** Es kommt nichts, zum Beispiel aus trockenem Gras. */
	None,
	/** Klar und dünn wie Wasser: Birke, Palme, Klee. */
	Water,
	/** Weiß oder gefärbt, trocknet zu Gummi: Mohn. */
	Milk,
	/** Klebrig und zäh: Kiefer, Zypresse, Eukalyptus. */
	Resin,
	/** Glitschig: Kakteen, Agaven, Mittagsblume. */
	Slime,
	Count UMETA(Hidden)
};

/** Saft einer Art. Zahlen aus SourceData/015_Vegetation/SLVegetationDef.csv */
USTRUCT(BlueprintType)
struct SLWORLD_API FSLPlantSap
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap")
	ESLSapKind Kind = ESLSapKind::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap")
	FLinearColor Color = FLinearColor::White;

	/** So viel läuft aus einem frischen Schnitt von 10 cm Länge, bis er sich schließt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap", meta = (ClampMin = "0", ClampMax = "1000"))
	float CutMl = 0.0f;

	/** Zähigkeit im Vergleich zu Wasser. Honig liegt bei 5000. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap", meta = (ClampMin = "1", ClampMax = "100000"))
	float ViscosityFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap", meta = (ClampMin = "0", ClampMax = "100"))
	float SugarPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap")
	bool bPoisonous = false;

	/** So viel gibt ein Bohrloch in der Saftzeit am Tag. 0 = lässt sich nicht anzapfen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap", meta = (ClampMin = "0", ClampMax = "20"))
	float TapPerDayL = 0.0f;

	/** Saftzeit, 1 = Januar. Liegt der erste Monat hinter dem letzten, geht sie über den Jahreswechsel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap", meta = (ClampMin = "1", ClampMax = "12"))
	int32 TapFirstMonthNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sap", meta = (ClampMin = "1", ClampMax = "12"))
	int32 TapLastMonthNumber = 12;
};

/** Rechnet, was aus einer Wunde läuft. */
struct SLWORLD_API FSLPlantWound
{
	/** Ein Bohrloch gibt so lange Saft, dann hat der Baum es verschlossen. */
	static constexpr double TapLifeDays = 21.0;

	/** Danach ist nur noch eine Narbe zu sehen. */
	static constexpr double HealDays = 180.0;

	/** MonthNumber von 1 (Januar) bis 12. */
	static bool IsTapSeason(const FSLPlantSap& Sap, int32 MonthNumber);

	/** ml, die in AgeSec aus einem Schnitt gelaufen sind. Erst schnell, dann immer langsamer. Zäher Saft braucht länger. */
	static double GetCutMl(const FSLPlantSap& Sap, double LengthCm, double AgeSec);

	/** ml je Stunde aus einem Bohrloch, das vor AgeDays entstanden ist. 0 außerhalb der Saftzeit. */
	static double GetTapMlPerHour(const FSLPlantSap& Sap, int32 MonthNumber, double AgeDays);

	/** 0 = frisch, 1 = vernarbt. */
	static double GetHealed01(double AgeDays);
};
