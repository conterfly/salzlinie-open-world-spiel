// Abdrücke rund um die Kamera: Tiefe von Fuß- und Reifenspuren, Matsch und Gummi auf hartem Boden. Reine Rechnung ohne Grafikkarte.
//
// Zwei Bytes je Bildpunkt genügen: Tiefe in Millimetern und ein Fleck mit seinem Stockwerk. So erscheint der Schmutz aus dem
// ersten Stock nicht im Keller darunter.

#pragma once

#include "CoreMinimal.h"
#include "SLWanderMap.h"

/** Ein Bildpunkt, so wie er in RT_PrintMap liegt. */
struct FSLPrintPixel
{
	/** Tiefe in Stufen von DepthStepCm. */
	uint8 Depth = 0;

	/** Obere drei Bits: Stockwerk. Untere fünf: 0 = sauber, 1 bis 15 = Gummi, 16 bis 31 = Matsch. */
	uint8 Mark = 0;
};

/** Was ein Schuh oder ein Reifen hinterlässt. */
struct FSLPrintLook
{
	double DepthCm = 0.0;
	double Mud01 = 0.0;
	double Rubber01 = 0.0;
};

/** Zeit, bis ein tiefer Abdruck oder ein kräftiger Fleck ganz verschwunden ist. */
struct FSLPrintFading
{
	double DepthSec = 1200.0;
	double MudSec = 900.0;
	double RubberSec = 2700.0;
};

class SLRENDER_API FSLPrintMap
{
public:
	/** 2 cm je Bildpunkt auf 40 m. Das Render Target hat dieselbe Auflösung, das Material kennt sie auch. */
	static constexpr int32 PixelCount = 2048;
	static constexpr double SizeCm = 4000.0;

	static constexpr double DepthStepCm = 0.1;

	/** Höhe eines Stockwerks und Zahl der Stockwerke, nach denen sich die Nummern wiederholen. */
	static constexpr double LevelCm = 150.0;
	static constexpr int32 LevelCount = 8;

	/** Zu dieser Tiefe gehört FSLPrintFading::DepthSec. Flachere Abdrücke sind früher weg. */
	static constexpr double DeepCm = 3.0;

	FSLPrintMap();

	void MoveTo(const FVector2D& NewCenter) { Map.MoveTo(NewCenter); }

	/** Bahn eines Reifens mit Profil. RolledCm ist der Weg des Reifens bis From, damit das Profil von Stück zu Stück weiterläuft. */
	void StampTire(const FVector& From, const FVector& To, double WidthCm, double RolledCm, const FSLPrintLook& Look);

	/** Eine Sohle: Ballen, schmaler Mittelfuß und Ferse. Forward zeigt zu den Zehen. */
	void StampFoot(const FVector& Place, const FVector& Forward, double LengthCm, bool bLeft, const FSLPrintLook& Look);

	/** Lässt alles ein Stück verblassen. Je Aufruf kommt nur ein Teil der Zeilen dran. */
	void Advance(double Seconds, const FSLPrintFading& Fading);

	double GetDepthCm(const FVector& Place) const;
	double GetMud01(const FVector& Place) const;
	double GetRubber01(const FVector& Place) const;

	const TSLWanderMap<FSLPrintPixel>& GetMap() const { return Map; }
	TArray<FIntRect> TakeChanges() { return Map.TakeChanges(); }

private:
	/** Schritte von 1, um die ein Durchgang alle Bildpunkte verblassen lässt. */
	struct FFade
	{
		int32 Depth = 0;
		int32 Mud = 0;
		int32 Rubber = 0;
	};

	/** GetShare01 liefert für eine Stelle, wie kräftig der Abdruck dort ist. */
	void Stamp(const FVector2D& Min, const FVector2D& Max, double HeightCm, const FSLPrintLook& Look, TFunctionRef<double(const FVector2D&)> GetShare01);

	void StartPass(const FSLPrintFading& Fading);

	/** false, wenn die Zeile danach leer ist. */
	bool FadeRow(int32 Row);

	/** Leerer Bildpunkt, wenn der Ort in einem anderen Stockwerk liegt. */
	FSLPrintPixel Read(const FVector& Place) const;

	TSLWanderMap<FSLPrintPixel> Map;

	/** Zeilen des Bildes, in denen etwas steht. */
	TBitArray<> UsedRows;

	FFade Fade;
	int32 NextRow = 0;

	/** Zeit seit dem Beginn des letzten Durchgangs. */
	double PassSec = 0.0;

	/** Angefangene Schritte, die für den nächsten Durchgang übrig bleiben. */
	double DepthRest = 0.0;
	double MudRest = 0.0;
	double RubberRest = 0.0;
};
