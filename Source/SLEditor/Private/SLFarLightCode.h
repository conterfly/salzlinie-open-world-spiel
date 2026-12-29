// HLSL-Stücke von M_FarLight.

#pragma once

#include "CoreMinimal.h"

namespace SLFarLightCode
{
	/**
	 * Zieht das winzige Viereck einer Lampe zur Kamera hin auf, nie kleiner als PixelCount Bildpunkte.
	 * Liefert die Verschiebung und in w die Leuchtdichte je cd: Der Punkt strahlt in jeder Entfernung gleich viel Licht ab.
	 */
	inline const TCHAR* const Move = TEXT(R"(
float DistanceCm = max(length(Center), 1.0);
float3 Away = Center / DistanceCm;
float3 Side = normalize(cross(float3(0.0, 0.0, 1.0), Away) + float3(0.00001, 0.0, 0.0));
float3 Up = cross(Away, Side);
float PixelCm = 2.0 * DistanceCm * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w;
float HalfCm = max(LampHalfCm, 0.5 * PixelCount * PixelCm);

// Nah sieht man die Laterne selbst. Brennt die Lampe nicht, schrumpft das Viereck auf einen Punkt.
float Near01 = smoothstep(0.8 * StartM * 100.0, 1.2 * StartM * 100.0, DistanceCm);
float Lit = Order01 >= Gone01 && Order01 < 1.0 - Waiting01 ? 1.0 : 0.0;
float Level = Near01 * Lit * (1.0 - Off01);
float2 Corner = (Uv * 2.0 - 1.0) * (Level > 0.0 ? HalfCm : 0.0);
float AreaM2 = 4.0 * HalfCm * HalfCm / 10000.0;
return float4(Side * Corner.x + Up * Corner.y, Level / AreaM2);
)");
}
