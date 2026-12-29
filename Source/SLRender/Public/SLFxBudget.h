// Hält die Partikel in ihrem Budget: schätzt die Kosten jedes Effekts, drosselt und wirft das Unwichtigste zuerst weg.

#pragma once

#include "CoreMinimal.h"
#include "SLFxDef.h"
#include "UObject/Object.h"

#include "SLFxBudget.generated.h"

class USLFxSettings;
struct FSLFxBurst;

/** Blick des Spielers, soweit die Kosten davon abhängen. */
struct FSLFxView
{
	FVector Place = FVector::ZeroVector;

	/** Bildpunkte je cm in 1 cm Entfernung. 1440 Zeilen und 70 Grad Bildwinkel. */
	double PixelScale = 1830.0;
	double ScreenPixels = 2560.0 * 1440.0;
};

/** Was ein laufender Effekt gerade kostet. */
struct FSLFxLoad
{
	int32 Id = 0;
	ESLFxPriority Priority = ESLFxPriority::Normal;
	double DistanceM = 0.0;
	double CostMs = 0.0;
	int32 ParticleCount = 0;
};

/** Was ein Effekt abgeben muss. Keep01: Anteil seiner Teilchen, der bleibt, 0 = er verschwindet. */
struct FSLFxCut
{
	int32 Id = 0;
	double Keep01 = 1.0;
};

/**
 * Eine Zeitmessung nur für die Partikel gibt die Grafikkarte im Spiel nicht her, deshalb rechnet diese Klasse mit Teilchen und
 * bedeckten Bildpunkten. Die Preise dafür stehen in DA_FxSettings und werden mit SL.Render.028.GpuCost geeicht.
 */
UCLASS()
class SLRENDER_API USLFxBudget : public UObject
{
	GENERATED_BODY()

public:
	void SetUp(const USLFxSettings& InSettings);

	/** Kosten einer Ladung in ms. bLit für Rauch, der von allen Lampen beleuchtet wird. */
	double Estimate(const FSLFxBurst& Burst, const FVector& Place, double PassedSec, bool bLit, const FSLFxView& View, int32& OutParticleCount) const;

	/**
	 * Ein Schritt mit allen laufenden Effekten, gerechnet mit allen ihren Teilchen. Liefert für jeden, wie viel bleibt.
	 * Das Ferne verzichtet zuerst, dann das Unwichtige, gleich Wichtige teilen sich den Rest.
	 */
	TArray<FSLFxCut> Update(TConstArrayView<FSLFxLoad> Loads, double DeltaTime);

	/** Menge neuer Effekte, 1 = alles. */
	double GetAmount01() const { return Amount01; }

	/** Kosten nach dem letzten Schritt. */
	double GetCostMs() const { return CostMs; }
	int32 GetParticleCount() const { return ParticleCount; }

private:
	/** Ist das Budget fast voll, werden neue Effekte kleiner, danach langsam wieder größer. */
	void SetAmount(double Wanted01, double DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<const USLFxSettings> Settings;

	double Amount01 = 1.0;
	double CostMs = 0.0;
	double WaitSec = 0.0;
	int32 ParticleCount = 0;
};
