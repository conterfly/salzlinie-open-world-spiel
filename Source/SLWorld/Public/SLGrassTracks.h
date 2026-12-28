// Spuren im Gras: wann zuletzt jemand auf welche Stelle getreten ist. Reine Rechnung ohne Karte und ohne Grafikkarte.
//
// Ein Quadrat wandert mit der Kamera. Jede Stelle der Welt hat darin immer denselben Bildpunkt (Weltort modulo Kantenlänge),
// deshalb muss beim Wandern nichts verschoben werden. Das Material rechnet aus der Uhrzeit des Tritts, wie weit der Halm schon wieder steht.

#pragma once

#include "CoreMinimal.h"

class SLWORLD_API FSLGrassTracks
{
public:
	/** Auflösung des Quadrats. Das Render Target hat dieselbe. */
	static constexpr int32 PixelCount = 1024;

	/** Hier war noch niemand. */
	static constexpr float Never = -1000000.0f;

	FSLGrassTracks(double InSizeCm, double InRecoverSec);

	/** Verschiebt das Quadrat. Was neu hineinkommt, ist unberührt. */
	void MoveTo(const FVector2D& NewCenter);

	/** Drückt das Gras in einem Kreis nieder, in der Mitte ganz und am Rand kaum. Außerhalb des Quadrats ohne Wirkung. */
	void Press(const FVector2D& Place, double RadiusCm, double NowSec);

	/** Dasselbe für die ganze Grundfläche eines Körpers, z. B. eines Autos. Kleine Körper drücken einen einzigen Kreis. */
	void PressBox(const FTransform& Frame, const FBox& Local, double RadiusCm, double NowSec);

	/** 1 = liegt am Boden, 0 = steht wieder. Dieselbe Rechnung wie im Material. */
	double GetBend01(const FVector2D& Place, double NowSec) const;

	/** Geänderte Rechtecke seit dem letzten Aufruf, in Bildpunkten. Max gehört nicht mehr dazu. */
	TArray<FIntRect> TakeChanges();

	/** Uhr der Bildpunkte: Eine Einheit ist die Zeit, die Gras zum Aufrichten braucht. So kommt das Material ohne diese Zeit aus. */
	double GetClock(double NowSec) const { return NowSec / RecoverSec; }

	const TArray<float>& GetPixels() const { return Pixels; }
	FVector2D GetCenter() const { return Center; }
	double GetSizeCm() const { return SizeCm; }

private:
	/** Nummer des Bildpunkts in der Welt, noch nicht umgebrochen. */
	FIntPoint GetCell(const FVector2D& Place) const;

	/** Zellen, die das Quadrat gerade abdeckt. */
	FIntRect GetWindow() const;

	/** Setzt alle Zellen eines Rechtecks der Welt zurück. */
	void Clear(const FIntRect& Cells);

	/** Merkt sich ein Rechteck der Welt, am Rand des Bildes in bis zu vier Teilen. */
	void AddChange(const FIntRect& Cells);

	static int32 Wrap(int32 Cell) { return Cell & (PixelCount - 1); }

	double SizeCm;
	double RecoverSec;
	double CellCm;
	FVector2D Center = FVector2D::ZeroVector;

	/** Letzter Tritt auf der Uhr von GetClock, zeilenweise. */
	TArray<float> Pixels;
	TArray<FIntRect> Changes;
};
