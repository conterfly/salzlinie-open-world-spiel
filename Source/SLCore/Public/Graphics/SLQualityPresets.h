// Katalog der Grafikeinstellungen: 22 Optionen mit ihren Stufen und Kosten, dazu die Zahlen für Einmessung und dynamische Auflösung (Modul 030).
// Asset: /Game/SL/Render/030_Grafikeinstellungen/DA_QualityPresets, gebaut aus den drei CSV-Dateien in SourceData/030_Grafikeinstellungen.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Graphics/SLBenchmarkScene.h"
#include "Graphics/SLGraphicsOption.h"
#include "Graphics/SLGraphicsStep.h"

#include "SLQualityPresets.generated.h"

UCLASS(BlueprintType)
class SLCORE_API USLQualityPresets : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Name der Option → Name der gewählten Stufe. */
	using FChoices = TMap<FName, FName>;

	static constexpr int32 OptionCount = 22;
	static constexpr int32 PresetCount = static_cast<int32>(ESLGraphicsPreset::Custom);
	static constexpr int32 SceneCount = 3;

	/** So viele Optionen dürfen höchstens einen Neustart brauchen. */
	static constexpr int32 MaxRestartCount = 3;

	const FSLGraphicsOption* FindOption(FName Option) const;
	const FSLGraphicsOption* FindOption(ESLGraphicsKind Kind) const;
	const FSLGraphicsStep* FindStep(FName Option, FName Step) const;

	/** Stufen einer Option von billig nach teuer. */
	TArray<const FSLGraphicsStep*> GetSteps(FName Option) const;

	/** true, wenn eine Variable der Option erst nach einem Neustart wirkt. */
	bool NeedsRestart(FName Option) const;

	/** Alle Optionen, die in Choices fehlen oder eine unbekannte Stufe haben, bekommen ihre DefaultStep. Unbekannte Optionen fliegen raus. Zahl der Korrekturen. */
	int32 Repair(FChoices& Choices) const;

	/** Setzt alle Optionen, die an der Stufe hängen. Custom ändert nichts. */
	void SetPreset(ESLGraphicsPreset Preset, FChoices& Choices) const;

	ESLGraphicsPreset FindPreset(const FChoices& Choices) const;

	/** Erwartete Rechenzeit der Grafikkarte auf dem Zielsystem bei dieser Zahl von Bildpunkten auf dem Schirm. */
	double GetGpuMs(const FChoices& Choices, double ScreenPixelCount) const;

	/** Geplanter Speicher auf der Grafikkarte. */
	double GetMemoryMB(const FChoices& Choices, double ScreenPixelCount) const;

	/** Nimmt der Reihe nach die Stufe zurück, die am meisten Speicher spart, bis LimitMB passt. Zahl der Schritte. */
	int32 FitMemory(FChoices& Choices, double ScreenPixelCount, double LimitMB) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics", meta = (SLRequired, TitleProperty = "Id"))
	TArray<FSLGraphicsOption> Options;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Graphics", meta = (SLRequired, TitleProperty = "Step"))
	TArray<FSLGraphicsStep> Steps;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark", meta = (SLRequired, TitleProperty = "Name"))
	TArray<FSLBenchmarkScene> Scenes;

	/** Bildschirm, für den die Kosten in Steps gelten: 2560 x 1440. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "100000", ClampMax = "40000000"))
	int32 ReferencePixelCount = 3686400;

	/** Hochrechnung, für die die Kosten in Steps gelten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "10", ClampMax = "100"))
	float ReferenceScalePct = 66.7f;

	/** Rechenzeit, die keine Option ändert: Figuren, Autos, Oberfläche und Verwaltung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "0", ClampMax = "20"))
	float BaseGpuMs = 2.35f;

	/** Speicher, den keine Option ändert, ohne die Bildpuffer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "0", ClampMax = "24000"))
	float BaseMemoryMB = 3000.0f;

	/** Bildpuffer je Million Bildpunkte auf dem Schirm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "0", ClampMax = "2000"))
	float MegapixelMB = 250.0f;

	/** Ab diesem Anteil am Speicher der Grafikkarte warnt das Menü. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "10", ClampMax = "100"))
	float MaxMemoryPct = 90.0f;

	/** Dauer einer gewerteten Szene. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark", meta = (ClampMin = "1", ClampMax = "60"))
	float SceneSec = 10.0f;

	/** Ruhe vor jeder Szene, damit sich Belichtung, Lumen und Texturen einstellen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark", meta = (ClampMin = "0", ClampMax = "30"))
	float SceneWarmUpSec = 4.0f;

	/** Danach bricht die Einmessung ab und nimmt, was sie schon weiß. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark", meta = (ClampMin = "10", ClampMax = "120"))
	float MaxBenchmarkSec = 45.0f;

	/** Die beste Stufe, bei der 99 von 100 Bildern darunter bleiben, gewinnt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark", meta = (ClampMin = "1", ClampMax = "100"))
	float TargetPercentileMs = 18.0f;

	/** Ziel der dynamischen Auflösung bei 60 Bildern je Sekunde. Der Rest bis 16,7 ms ist Reserve. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|DynamicRes", meta = (ClampMin = "1", ClampMax = "100"))
	float TargetGpuMs = 15.5f;

	/** Kleinste Auflösung als Anteil der gewählten Hochrechnung. Bei Quality sind 60 Prozent davon 40 Prozent der Bildschirmkante. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|DynamicRes", meta = (ClampMin = "0.3", ClampMax = "1"))
	float MinScaleFactor = 0.6f;

	/** Nach einem Wechsel der Auflösung kehrt das Spiel in dieser Zeit zur alten zurück, wenn niemand zustimmt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Display", meta = (ClampMin = "5", ClampMax = "60"))
	float RevertSec = 15.0f;

private:
	/** So viel mehr oder weniger Bildpunkte rechnet die Karte im Vergleich zum Zielsystem. */
	double GetPixelFactor(const FChoices& Choices, double ScreenPixelCount) const;
};
