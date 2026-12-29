// Rechnet eine Rauchwolke als echte Strömung in einem Würfel aus Zellen. Daraus entstehen die Bildfolgen für Rauch, Staub und Feuer.

#pragma once

#include "CoreMinimal.h"

/** Anfang und Eigenschaften einer Wolke. Längen als Anteil der Kantenlänge, Zeiten als Anteil der ganzen Aufnahme. */
struct FSLSmokeRecipe
{
	/** Gleicher Wert, gleiche Wolke. */
	int32 Seed = 1;

	/** Halbmesser der Quelle. */
	double SourceRadius = 0.14;

	/** Höhe der Quelle über dem Boden des Würfels. */
	double SourceHeight = 0.45;

	/** So lange kommt neuer Rauch nach. */
	double SourceTime = 0.1;

	/** So schnell schießt der Rauch nach oben, in Zellen je Schritt. */
	double Jet = 0.6;

	/** So stark wirbelt die Quelle, in Zellen je Schritt. */
	double Stir = 1.9;

	/** Wärme an der Quelle, 0 = kalter Rauch. */
	double Heat = 1.0;

	/** So viel Wärme bleibt je Schritt übrig. */
	double HeatKeep = 0.992;

	/** So viel Rauch bleibt je Schritt übrig. Flammen verlöschen, Rauch hält sich. */
	double SmokeKeep = 0.990;

	/** Auftrieb der Wärme. */
	double Lift = 0.05;

	/** Verstärkt kleine Wirbel, die das grobe Gitter sonst schluckt. */
	double Curl = 0.03;
};

/**
 * Halbe Lagrange-Rechnung mit Fehlerausgleich nach MacCormack, danach wird das Tempo quellfrei gemacht.
 * Rauch, Wärme und Druck liegen in der Mitte einer Zelle, das Tempo auf ihren Wänden: Speed[0] auf der Wand zur Zelle davor, 1 und 2 ebenso.
 * Der Würfel reist mit der Wolke mit, sonst stieße sie oben an.
 */
class SLEDITOR_API FSLSmokeSolver
{
public:
	/** Ein Schritt ist 1 / StepCount der Aufnahme. */
	FSLSmokeSolver(const FSLSmokeRecipe& InRecipe, int32 InSize, int32 InStepCount);

	void Step();

	int32 GetSize() const { return Size; }

	/** Rauch je Zelle, X läuft am schnellsten, Z zeigt nach oben. */
	const TArray<float>& GetSmoke() const { return Smoke; }
	const TArray<float>& GetHeat() const { return Heat; }

	/** Mittlere Abweichung von einer quellfreien Strömung im Rauch, in Anteilen je Schritt. Für Tests. */
	double GetDivergence() const;

private:
	using FField = TArray<float>;

	int32 At(int32 X, int32 Y, int32 Z) const { return X + Size * (Y + Size * Z); }

	void Feed();
	void Push();
	void AddCurl();
	void MakeSolenoidal();

	/** Lässt den Würfel mit dem mittleren Tempo des Rauchs reisen. */
	void Follow();

	/** Trägt ein Feld mit der Strömung weiter. WallAxis: Achse, auf deren Wänden es liegt, INDEX_NONE für die Mitte der Zellen. */
	void Carry(FField& Field, int32 WallAxis, float Keep);

	/** Ruft Row für jede Zeile entlang X innerhalb des Rands auf, auf allen Kernen. */
	void ForRows(TFunctionRef<void(int32 Y, int32 Z)> Row) const;

	FSLSmokeRecipe Recipe;
	int32 Size;
	int32 StepCount;
	int32 StepIndex = 0;

	FField Speed[3];
	/** Tempo am Anfang des Schritts, mit ihm wandert alles. */
	FField Flow[3];
	FField Smoke;
	FField Heat;

	/** Tempo des Würfels in Zellen je Schritt und sein Weg bisher. */
	FVector3f Travel = FVector3f::ZeroVector;
	FVector3f Travelled = FVector3f::ZeroVector;

	FField Pressure;
	FField Work[3];
};
