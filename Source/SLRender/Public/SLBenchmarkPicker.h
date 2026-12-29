// Rechnet aus wenigen Messungen aus, welche Grafikstufe der Rechner schafft (Modul 030). Reine Mathematik, ohne Karte testbar.

#pragma once

#include "CoreMinimal.h"
#include "Graphics/SLGraphicsTypes.h"

class USLQualityPresets;

class SLRENDER_API FSLBenchmarkPicker
{
public:
	/** Choices: Einstellungen des Spielers, daraus zählt nur die Hochrechnung. Presets muss länger leben als dieses Objekt. */
	FSLBenchmarkPicker(const USLQualityPresets& InPresets, const TMap<FName, FName>& Choices, double ScreenPixelCount);

	/** Ergebnis einer Szene: 99 von 100 Bildern hat die Grafikkarte in PercentileMs geschafft. */
	void Add(ESLGraphicsPreset Preset, int32 Scene, double PercentileMs);

	/** Mit dieser Stufe bringt die nächste Szene am meisten Wissen. */
	ESLGraphicsPreset GetNextPreset() const;

	/** Beste Stufe, die in der schwersten Szene unter TargetPercentileMs bleibt. Low, wenn keine passt. High ohne Messung. */
	ESLGraphicsPreset GetBest() const;

	/** Erwartete Zeit der schwersten Szene mit dieser Stufe. Vorher muss eine Messung da sein. */
	double Predict(ESLGraphicsPreset Preset) const;

	/** Nummern der Szenen in FSLBenchmarkScene, die schwerste zuerst. Danach trocknet auch die Straße von selbst. */
	static TArray<int32> GetSceneOrder(const USLQualityPresets& Presets);

private:
	struct FSample
	{
		int32 Level = 0;

		/** Langsamer (über 1) oder schneller als das Zielsystem. */
		double SlowFactor = 1.0;
	};

	const USLQualityPresets& Presets;

	/** Erwartete Zeit je Stufe auf dem Zielsystem. */
	TArray<double> ReferenceMs;
	TArray<FSample> Samples;
};
