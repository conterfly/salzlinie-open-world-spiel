// Ein Baustein, aus dem Effekte bestehen, z. B. Qualm, Funken oder Steinchen. Höchstens 15 gibt es, sie stehen in SLFxPart.csv.

#pragma once

#include "CoreMinimal.h"

#include "SLFxPart.generated.h"

/** Womit ein Baustein gezeichnet wird. Je Eintrag ein Material. */
UENUM(BlueprintType)
enum class ESLFxLook : uint8
{
	/** Bildfolge einer gerechneten Wolke, vom Licht der Szene beleuchtet. M_FxSmoke */
	Smoke,
	/** Bildfolge einer gerechneten Flamme, leuchtet selbst. M_FxFire */
	Fire,
	/** Glühender Strich entlang der Flugbahn. M_FxSpark */
	Spark,
	/** Wassertropfen und Spritzer. M_FxDrop */
	Drop,
	/** Feste Stücke, die sich drehen: Steinchen, Splitter, Blätter. M_FxBit */
	Bit,
	Count UMETA(Hidden)
};

/** Form eines festen Stücks, nur bei ESLFxLook::Bit. */
UENUM(BlueprintType)
enum class ESLFxShape : uint8
{
	Stone,
	Leaf,
	Glass,
	Splinter,
	Clump,
	Grass
};

USTRUCT(BlueprintType)
struct SLRENDER_API FSLFxPart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx")
	ESLFxLook Look = ESLFxLook::Smoke;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx")
	ESLFxShape Shape = ESLFxShape::Stone;

	/** So lange lebt ein Teilchen höchstens. Jedes bekommt 60 bis 100 % davon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0.02", ClampMax = "60"))
	float LifeSec = 1.0f;

	/** In dieser Zeit kommen bei einem einmaligen Effekt alle Teilchen nach und nach. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "10"))
	float BirthSec = 0.0f;

	/** Tempo beim Start, das langsamste und das schnellste Teilchen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "200"))
	float MinSpeedMps = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "200"))
	float MaxSpeedMps = 1.0f;

	/** Halber Öffnungswinkel um die Normale der Fläche. 180 = in alle Richtungen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "180"))
	float SpreadDeg = 30.0f;

	/** Luftwiderstand: Dieser Anteil des Tempos geht je Sekunde verloren. Rauch 3, Stein 0,1 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0.05", ClampMax = "50"))
	float DragFactor = 1.0f;

	/** Schwerkraft und Auftrieb zusammen als Vielfaches von 9,81 m/s2. -1 = fällt frei, 0 = schwebt, über 0 = steigt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "-2", ClampMax = "2"))
	float LiftFactor = 0.0f;

	/** So sehr treibt der Wind die Teilchen mit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "1"))
	float Wind01 = 1.0f;

	/** Dieser Anteil vom Tempo der Quelle bleibt den Teilchen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "1"))
	float Move01 = 0.3f;

	/** So weit taumeln die Teilchen am Ende um ihre Bahn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "500"))
	float SwirlCm = 0.0f;

	/** Dieser Anteil des Tempos bleibt nach einem Aufprall. 0 = bleibt liegen oder kriecht über den Boden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "0.9"))
	float Bounce01 = 0.0f;

	/** Umkreis, in dem die Teilchen entstehen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "2000"))
	float SourceCm = 5.0f;

	/** Durchmesser am Anfang und am Ende. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0.05", ClampMax = "3000"))
	float StartSizeCm = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0.05", ClampMax = "3000"))
	float EndSizeCm = 10.0f;

	/** Drehung je Sekunde. Jedes Teilchen dreht anders schnell, höchstens so. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "3600"))
	float SpinDeg = 0.0f;

	/** Belichtungszeit: So lang wird ein fliegender Funke oder Tropfen zum Strich. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "0.2"))
	float StreakSec = 0.0f;

	/** Grundfarbe, bei Feuer und Funken die Farbe des Lichts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx")
	FLinearColor Color = FLinearColor::White;

	/** Deckkraft an der dichtesten Stelle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "1"))
	float Opacity01 = 1.0f;

	/** Leuchtdichte an der heißesten Stelle in cd/m². Kerze 5.000, Funken 1.000.000 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fx", meta = (ClampMin = "0", ClampMax = "100000000"))
	float GlowCdM2 = 0.0f;
};
