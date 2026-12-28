// HLSL-Stücke für M_Precipitation: 6.000 Tropfen, die nur die Grafikkarte bewegt. Die Werte dafür schreibt SLRender/USLFallComponent.

#pragma once

#include "CoreMinimal.h"

namespace SLWeatherCode
{
	/**
	 * XYZ: Verschiebung der Ecke in cm. W: Deckkraft des ganzen Tropfens. Läuft je Ecke, nicht je Bildpunkt.
	 * Random.r wählt die Stufe des Tempos, Random.g entscheidet, ab welcher Regenmenge es diesen Tropfen gibt.
	 */
	inline const TCHAR* const FallMove = TEXT(R"(
float3 Box = float3(BoxSize, BoxSize, BoxHeight);
// SM_Precipitation hat je Tropfen ein Quadrat von 2 cm. Seine Mitte ist der Startplatz im Volumen.
float3 Seed = (LocalPos - float3(2.0 * Uv.x - 1.0, 0.0, 1.0 - 2.0 * Uv.y)) / Box + 0.5;
float Share = 0.8 + 0.1 * round(Random.r * 4.0);
float3 Place = frac(Seed + Travel.xyz - float3(0.0, 0.0, Share * Travel.w));
float3 At = (Place - 0.5) * Box;

float3 Flight = Velocity.xyz - float3(0.0, 0.0, Share * Velocity.w);
float Speed = max(length(Flight), 1.0);
float3 Along = Flight / Speed;
float FromEye = max(length(At), 1.0);
float3 Across = cross(Along, At / FromEye);
Across /= max(length(Across), 0.05);

// Schmaler als ein Bildpunkt wuerde flimmern. Dann lieber breiter und dafuer durchsichtiger.
float Width = max(Drop.y, FromEye * 0.0006);
float Streak = min(Speed * Drop.x, 150.0);
float Edge = max(max(abs(Place.x - 0.5), abs(Place.y - 0.5)), abs(Place.z - 0.5));
float Fade = Drop.y / Width * saturate((0.5 - Edge) * 10.0) * saturate(FromEye / 60.0 - 0.5);
float Shown = Random.g < Drop.z ? 1.0 : 0.0;
float3 Corner = Along * (Streak * (0.5 - Uv.y)) + Across * (Width * (Uv.x - 0.5));
return float4((At + Corner) * Shown - LocalPos, Fade * Shown);
)");

	/** RGB: Licht des Tropfens, A: Deckkraft. Sky ist die Leuchtdichte des Himmels. */
	inline const TCHAR* const FallShape = TEXT(R"(
float Side = 1.0 - abs(2.0 * Uv.x - 1.0);
float Ends = saturate(4.0 * Uv.y) * saturate(4.0 - 4.0 * Uv.y);
float Alpha = Fade * Side * Ends;
// Ein Tropfen steht im Freien und faengt vom Blitz einen Teil des Lichts der ganzen Wolke.
return float4((Sky + 0.3 * FlashCdPerM2) * Tint.rgb * Alpha, Alpha);
)");
}
