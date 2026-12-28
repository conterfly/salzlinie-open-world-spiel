// Zieht das nächste Wetter aus den Anteilen eines Klimas. Reine Rechnung ohne Welt, deshalb leicht zu testen.

#pragma once

#include "CoreMinimal.h"
#include "Containers/StaticArray.h"
#include "SLTypes.h"

class USLClimateDef;
class USLWeatherSettings;
struct FRandomStream;

/** Ein Eintrag der Vorhersage. */
struct FSLWeatherStep
{
	ESLWeather Weather = ESLWeather::Clear;

	/** Echte Zeit vom Beginn des Wechsels bis zum nächsten. */
	double StaySec = 0.0;
};

/**
 * Übergangsmatrix nach Metropolis und Hastings: Sie bevorzugt ähnliches Wetter und trifft trotzdem auf Dauer genau die Anteile
 * aus der Klimatabelle. Von Hand gepflegte Matrizen (8 x 8 Werte je Monat und Region) könnten das nicht garantieren.
 * Eine Bilanz gleicht Zufall aus: Nach einer langen Regenzeit wird trockenes Wetter wahrscheinlicher.
 */
class SLRENDER_API FSLWeatherSequence
{
public:
	static constexpr int32 Count = 8;
	using FRow = TStaticArray<double, Count>;

	/** Settings muss leben, solange die Folge benutzt wird. */
	void SetUp(const USLWeatherSettings& InSettings);

	/** Wahrscheinlichkeit für jedes Wetter nach From, Summe 1. Month von 0 bis 11. */
	FRow GetRow(const USLClimateDef& Climate, int32 Month, ESLWeather From) const;

	/** Zieht ein Wetter samt Dauer. Kommt From noch einmal, bleibt es einfach länger so. */
	FSLWeatherStep Draw(const USLClimateDef& Climate, int32 Month, ESLWeather From, FRandomStream& Random);

	/** Vergisst, was bisher zu oft oder zu selten kam. Nötig nach einem Wechsel des Klimas. */
	void ResetBalance()
	{
		Balance = FRow(InPlace, 0.0);
		RepeatCount = 0;
	}

	/** Schreibt oder liest die Bilanz, für den Spielstand. */
	void Serialize(FArchive& Ar);

	/** Unterschied zweier Wetterlagen, 0 = gleich, 1 = ganz verschieden. */
	double GetDistance01(ESLWeather A, ESLWeather B) const;

	/** Dauer des Übergangs in echten Sekunden. Je größer der Unterschied, desto länger. */
	double GetBlendSec(ESLWeather From, ESLWeather To) const;

private:
	const USLWeatherSettings* Settings = nullptr;

	/** Zeit in Sekunden, die jedem Wetter noch fehlt (über 0) oder die es zu viel hatte (unter 0). */
	FRow Balance = FRow(InPlace, 0.0);

	/** Wie oft das letzte Wetter schon verlängert wurde. */
	int32 RepeatCount = 0;

	/** Wie gern B auf A folgt. In beide Richtungen gleich, die größte Zeile hat die Summe 1. */
	TStaticArray<FRow, Count> Steps;
};
