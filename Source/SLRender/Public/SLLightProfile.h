// Lichtverteilung einer Leuchte, wie sie in einer IES-Datei steht.

#pragma once

#include "CoreMinimal.h"

#include "SLLightProfile.generated.h"

/**
 * Lichtstärke je Richtung. VerticalDeg ist der Winkel zur Achse der Lampe. HorizontalDeg läuft um die Achse:
 * 0 zeigt zur Y-Achse der Lampe, 90 gegen ihre Z-Achse. So liest es auch der Shader der Engine (IESLightProfilesCommon.ush).
 */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLLightProfile
{
	GENERATED_BODY()

	/** Aufsteigend, 0 = genau nach vorn. Hinter dem letzten Winkel gilt dessen Wert weiter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "180"))
	TArray<float> VerticalDeg;

	/** Aufsteigend. Ein einziger Winkel heißt: ringsum gleich. Endet die Liste bei 90 oder 180, spiegelt sich der Rest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "360"))
	TArray<float> HorizontalDeg;

	/** Erst alle senkrechten Winkel zum ersten waagerechten, dann zum zweiten und so weiter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "10000000"))
	TArray<float> IntensityCd;

	bool IsValid() const { return !VerticalDeg.IsEmpty() && !HorizontalDeg.IsEmpty() && IntensityCd.Num() == VerticalDeg.Num() * HorizontalDeg.Num(); }

	/** Dazwischen wird linear gemischt. */
	double GetCd(double Vertical, double Horizontal) const;

	/** Wie GetCd, für eine Richtung in den Achsen der Lampe. Muss nicht normiert sein. */
	double GetCdTowards(const FVector& LocalDirection) const;

	/** Lichtstrom in alle Richtungen zusammen. */
	double GetFluxLm() const;

	double GetPeakCd() const;
};
