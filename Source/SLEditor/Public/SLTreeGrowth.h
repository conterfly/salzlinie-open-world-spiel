// Lässt das Gerüst eines Baums oder Strauchs Jahr für Jahr wachsen. Reine Logik ohne Mesh und ohne Karte.
//
// Jede Knospe misst ihr Licht. Das Licht aller Knospen eines Asts bestimmt, wie viel Kraft er im nächsten Jahr bekommt.
// Äste im Schatten sterben ab, Triebe wachsen ins Helle. Vorbild ist das Modell von Palubicki und anderen (2009).
// Deshalb formt der Standort den Baum: im Wald schlank mit hoher Krone, frei stehend breit und tief beastet.

#pragma once

#include "CoreMinimal.h"
#include "SLPlantTypes.h"

#include "SLTreeGrowth.generated.h"

/** Wuchsform einer Art. Längen zählen in Trieben, die Größe in cm kommt erst am Schluss dazu. */
USTRUCT()
struct FSLGrowthRules
{
	GENERATED_BODY()

	/** Höhe des fertigen Baums in Trieben. Mehr ergibt feinere Äste. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "80"))
	int32 TallCount = 0;

	/** Stämme aus einer Wurzel. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "1", ClampMax = "30"))
	int32 StemCount = 1;

	/** Neigung der Stämme, wenn es mehrere gibt. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "80"))
	float StemDeg = 0.0f;

	/** Vorrang der Spitze vor den Seiten. Über 0,5 bleibt ein Stamm bis oben, darunter teilt er sich in Äste. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.3", ClampMax = "0.95"))
	float Lead01 = 0.5f;

	/** Vorrang der Spitze im Alter. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.3", ClampMax = "0.95"))
	float OldLead01 = 0.5f;

	/** Wuchskraft aus dem gesammelten Licht. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.5", ClampMax = "6"))
	float VigorFactor = 2.0f;

	/** Winkel zwischen Ast und Seitenast. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "5", ClampMax = "110"))
	float BranchDeg = 55.0f;

	/** Seitenknospen je Knoten. Ab 3 stehen sie als Quirl am Ende des Jahrestriebs, wie bei Kiefern. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "1", ClampMax = "6"))
	int32 BudCount = 1;

	/** Zug zum Licht. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "2"))
	float LightPullFactor = 0.4f;

	/** Zug des Stamms nach oben. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "-1", ClampMax = "3"))
	float StemUpFactor = 0.3f;

	/** Zug der Äste nach oben, negativ hängen sie. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "-1", ClampMax = "3"))
	float SideUpFactor = 0.0f;

	/** So viel Licht je Trieb braucht ein Ast zum Überleben. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "1"))
	float ShedLevel01 = 0.1f;

	/** Zufällige Richtungsänderung je Trieb. Hoch bei knorrigen Arten. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "60"))
	float GnarlDeg = 6.0f;

	/** Bis hier trägt der Stamm keine Äste, weil Tiere sie abfressen oder Schatten sie absterben lässt. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0", ClampMax = "30"))
	float BareM = 0.0f;

	/** Dicke der feinsten Triebe. Yuccas haben kaum Zweige, sondern dicke Arme. */
	UPROPERTY(EditAnywhere, Category = "SL|Vegetation", meta = (ClampMin = "0.2", ClampMax = "20"))
	float TipCm = 0.7f;
};

/** Ein Trieb. Eltern stehen immer vor ihren Kindern. */
struct FSLTreeNode
{
	FVector Place = FVector::ZeroVector;
	/** INDEX_NONE am Fuß eines Stamms. */
	int32 Parent = INDEX_NONE;
	/** Fortsetzung desselben Asts, INDEX_NONE an der Spitze. */
	int32 Next = INDEX_NONE;
	/** 0 Stamm, 1 Ast am Stamm, 2 Zweig am Ast und so weiter. */
	int32 Order = 0;
	/** Alter in Jahren. */
	int32 Age = 0;
	/** Licht am Trieb, 0 bis 1. */
	double Light01 = 0.0;
	double RadiusCm = 0.0;
};

struct SLEDITOR_API FSLTreeGrowth
{
	/** Gerüst eines Baums in cm, Fuß bei null. Seed macht jeden Baum anders, dieselbe Zahl ergibt immer denselben. */
	static TArray<FSLTreeNode> Grow(const FSLGrowthRules& Rules, ESLPlantHabit Habit, int32 Seed, double HeightCm, double TrunkCm);
};
