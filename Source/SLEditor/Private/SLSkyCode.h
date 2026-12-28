// HLSL-Stücke für M_VolumetricCloud und M_NightSky. Die Wolkenformeln stehen ein zweites Mal in SLRender/FSLCloudField.

#pragma once

#include "CoreMinimal.h"

namespace SLSkyCode
{
	/**
	 * Grobe Form ohne Rauschen: untere, mittlere und obere Schicht in YZW. X über 0 heißt, hier kann Wolke sein.
	 * Die Engine rechnet dieses Stück zuerst und überspringt den Rest, wenn X 0 ist. Position und Altitude in cm.
	 */
	inline const TCHAR* const CloudCover = TEXT(R"(
struct FCloudTool
{
	float GetWeather(float2 AtM, float TilePerM, float4 Offset, float3 Channel, Texture2D Map, SamplerState MapSampler)
	{
		// Zweite Lage 1.618-mal so gross und um 0.6 rad gedreht
		float2 Turned = float2(AtM.x * 0.8253356 - AtM.y * 0.5646425, AtM.x * 0.5646425 + AtM.y * 0.8253356);
		float First = dot(Texture2DSampleLevel(Map, MapSampler, AtM * TilePerM - Offset.xy, 0).rgb, Channel);
		float Second = dot(Texture2DSampleLevel(Map, MapSampler, Turned * TilePerM / 1.618 - Offset.zw, 0).rgb, Channel);
		float Mean = 0.5 * (First + Second);
		return Mean < 0.5 ? 2.0 * Mean * Mean : 1.0 - 2.0 * (1.0 - Mean) * (1.0 - Mean);
	}

	float GetTower(float Above, float Softness, float H)
	{
		// Nach oben wird jede Wolke schmaler. Grosse wachsen dadurch hoch, kleine bleiben flach.
		return saturate((Above - 0.55 * H * H) / Softness) * smoothstep(0.0, 0.16, H) * (1.0 - smoothstep(0.85, 1.0, H));
	}

	float GetVeil(float Above, float Softness, float H)
	{
		return saturate(Above / Softness) * 4.0 * H * (1.0 - H);
	}

	bool IsIn(float4 Layer, float H)
	{
		return H > 0.0 && H < 1.0 && Layer.z < 1.0;
	}
};
FCloudTool Tool;

float3 AtM = Position * 0.01;
float HeightM = Altitude * 0.01;
float3 Cover = 0.0;
float H = (HeightM - LowLayer.x) / LowLayer.y;
if (Tool.IsIn(LowLayer, H))
{
	Cover.x = Tool.GetTower(Tool.GetWeather(AtM.xy, TilesPerM.x, LowOffset, float3(1.0, 0.0, 0.0), WeatherMap, WeatherMapSampler) - LowLayer.z, Shape.x, H);
}
H = (HeightM - MiddleLayer.x) / MiddleLayer.y;
if (Tool.IsIn(MiddleLayer, H))
{
	Cover.y = Tool.GetVeil(Tool.GetWeather(AtM.xy, TilesPerM.y, MiddleOffset, float3(0.0, 1.0, 0.0), WeatherMap, WeatherMapSampler) - MiddleLayer.z, Shape.x, H);
}
H = (HeightM - HighLayer.x) / HighLayer.y;
if (Tool.IsIn(HighLayer, H))
{
	Cover.z = Tool.GetVeil(Tool.GetWeather(AtM.xy, TilesPerM.z, HighOffset, float3(0.0, 0.0, 1.0), WeatherMap, WeatherMapSampler) - HighLayer.z, Shape.x, H);
}
// Dichte Luft um eine Kamera, die in einer Wolke steckt
float Near = Inside.w * saturate(2.0 - 2.0 * distance(AtM, Inside.xyz) / Shape.z);
return float4(Cover.x + Cover.y + Cover.z + Near, Cover);
)");

	/**
	 * X: Lichtschwächung in 1/m. Y: Helligkeit der Tröpfchen, in den Furchen zwischen zwei Beulen dunkler. Cover kommt aus CloudCover.
	 * ShadowDistance über 0 heißt Schattenstrahl, dort reicht das grobe Rauschen.
	 */
	inline const TCHAR* const CloudDensity = TEXT(R"(
float3 AtM = Position * 0.01;
float3 Uvw = AtM * TilesPerM.w - Noise.xyz;
// Luecken zwischen den Blasen fressen den Rand an, die Blasen bleiben als Beulen stehen.
float Bubble = Texture3DSampleLevel(CloudShape, CloudShapeSampler, Uvw, 0).r;
float Eaten = (1.0 - Bubble) * Noise.w;
float3 Core = saturate((Cover.yzw - Eaten) / (1.0 - Eaten));
float Far = distance(AtM, Inside.xyz);
float Fine = saturate(1.6 - Far / 20000.0);
float Ridge = Bubble;
if (ShadowDistance <= 0.0 && Fine > 0.0 && Core.x > 0.0)
{
	// Oben kleine Beulen wie bei Blumenkohl, unten Fetzen
	float Small = Texture3DSampleLevel(CloudDetail, CloudDetailSampler, Uvw * 8.0, 0).r;
	float H = saturate((AtM.z - LowLayer.x) / LowLayer.y);
	if (Far < 4000.0)
	{
		// Im Vorbeiflug noch eine Stufe feiner, eine Kachel ist dann 160 m gross
		Small = lerp(Small, Texture3DSampleLevel(CloudDetail, CloudDetailSampler, Uvw * 30.0, 0).r, 0.35 * saturate(2.0 - Far / 2000.0));
	}
	float Bitten = lerp(Small, 1.0 - Small, saturate(H * 6.0)) * 0.6 * Fine * saturate(1.0 - Core.x / 0.7);
	Ridge = lerp(Ridge, Small, 0.4 * Fine);
	Core.x = saturate((Core.x - Bitten) / (1.0 - Bitten));
}
// Dichte Wolken haben eine feste Oberflaeche, Schleier laufen weich aus.
float3 Body = float3(smoothstep(0.0, 0.45, Core.x), Core.yz * Core.yz);
float Near = Inside.w * saturate(2.0 - 2.0 * Far / Shape.z);
return float2(dot(Body, float3(LowLayer.w, MiddleLayer.w, HighLayer.w)) + Near, lerp(0.75, 1.0, smoothstep(0.25, 0.75, Ridge)));
)");

	/** Ein Blitz leuchtet aus dem Inneren der Wolke. Wo sie dick ist, dringt nur ein Glühen nach außen. Leuchtdichte je Meter. */
	inline const TCHAR* const CloudFlash = TEXT(R"(
if (Flash.w <= 0.0)
{
	return 0.0;
}
float Far = distance(Position * 0.01, Flash.xyz) / 350.0;
return float3(0.8, 0.87, 1.0) * (Flash.w * Extinction * pow(1.0 + Far * Far, -1.5));
)");

	/**
	 * Alles, was die Atmosphäre nicht selbst zeichnet: Sterne, Milchstraße und Mond, in cd/m². ToCamera zeigt zum Auge.
	 * Star: Farbe und Helligkeit aus SM_SkyDome, siehe FSLSkyDome::PackStar. Exposure: Leuchtdichte mal Exposure = 1 ist weiß.
	 */
	inline const TCHAR* const NightSky = TEXT(R"(
float3 Dir = -normalize(ToCamera);

// Tief am Horizont geht das Licht durch viel Luft, Blau verschwindet zuerst.
float Air = 1.0 / max(Dir.z + 0.03, 0.03);
float3 Clear = exp(-float3(0.06, 0.11, 0.23) * Air) * smoothstep(-0.01, 0.02, Dir.z);

float3 Side = cross(Pole.xyz, SpringPoint.xyz);
float3 Fixed = float3(dot(Dir, SpringPoint.xyz), dot(Dir, Side), dot(Dir, Pole.xyz));
float2 MapUv = float2(frac(atan2(-Fixed.y, Fixed.x) / 6.2831853), acos(clamp(Fixed.z, -1.0, 1.0)) / 3.1415927);
float3 Light = Texture2DSampleLevel(MilkyWay, MilkyWaySampler, MapUv, 0).rgb * Stars.y;

if (Star.a > 0.0)
{
	float2 FromCenter = Uv * 2.0 - 1.0;
	float Magnitude = 8.0 - 9.5 * Star.a;
	Light += Star.rgb * Stars.x * pow(10.0, -0.4 * Magnitude) * exp(-4.5 * dot(FromCenter, FromCenter));
}

float SinHalf = sqrt(1.0 - MoonDirection.w * MoonDirection.w);
float3 Right = normalize(cross(Pole.xyz, MoonDirection.xyz));
float3 Up = cross(MoonDirection.xyz, Right);
float2 Face = float2(dot(Dir, Right), dot(Dir, Up)) / SinHalf;
float FromMiddle = length(Face);
if (FromMiddle < 1.0 && dot(Dir, MoonDirection.xyz) > 0.0)
{
	float3 Normal = Right * Face.x + Up * Face.y - MoonDirection.xyz * sqrt(1.0 - FromMiddle * FromMiddle);
	// Mondstaub streut fast ueberall gleich hell, erst dicht an der Schattengrenze wird es dunkel.
	float Lit = smoothstep(0.0, 0.3, dot(Normal, MoonSun.xyz));
	float Surface = Texture2DSampleLevel(MoonMap, MoonMapSampler, Face * float2(0.5, -0.5) + 0.5, 0).r;
	float Brightness = min(MoonSun.w, Pole.w / max(Exposure, 0.000001));
	// Der dunkle Teil verdeckt die Sterne und bekommt einen Rest Licht von der Erde.
	float3 Moon = float3(1.0, 0.97, 0.91) * Surface * Brightness * (Lit + 0.002);
	Light = lerp(Light, Moon, 1.0 - smoothstep(0.96, 1.0, FromMiddle));
}
return Light * Clear;
)");
}
