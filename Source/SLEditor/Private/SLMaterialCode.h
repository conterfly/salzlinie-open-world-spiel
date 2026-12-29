// HLSL-Stücke der Mastermaterialien. Nur, was mit Knoten unleserlich wäre.

#pragma once

#include "CoreMinimal.h"

namespace SLMaterialCode
{
	/**
	 * Strahl vom Auge durch das Glas in einen gedachten Raum. Er trifft genau eine der fünf Flächen.
	 * Room: ganze Zahl = Variante, Rest = Reihenfolge, in der abends Lichter angehen.
	 */
	inline const TCHAR* const Room = TEXT(R"(
static const float3 WallColors[8] =
{
	float3(0.62, 0.55, 0.42), float3(0.40, 0.48, 0.52), float3(0.66, 0.62, 0.56), float3(0.50, 0.30, 0.24),
	float3(0.34, 0.42, 0.32), float3(0.70, 0.66, 0.50), float3(0.46, 0.44, 0.48), float3(0.58, 0.46, 0.36)
};
static const float3 FloorColors[4] = { float3(0.24, 0.15, 0.09), float3(0.32, 0.30, 0.28), float3(0.36, 0.24, 0.15), float3(0.20, 0.21, 0.24) };

int Variant = clamp((int)floor(Room), 0, 7);
float3 Dir = -normalize(ToCamera);
Dir.y = min(Dir.y, -0.001);
Dir.x = abs(Dir.x) < 0.0001 ? 0.0001 : Dir.x;
Dir.z = abs(Dir.z) < 0.0001 ? 0.0001 : Dir.z;
float3 Start = float3(Uv.x, 0.0, Uv.y);

float ToSide = ((Dir.x > 0.0 ? RoomSize.x : 0.0) - Start.x) / Dir.x;
float ToLevel = ((Dir.z > 0.0 ? RoomSize.z : 0.0) - Start.z) / Dir.z;
float ToBack = -RoomSize.y / Dir.y;
float3 Hit = Start + Dir * min(ToBack, min(ToSide, ToLevel));
float Depth01 = saturate(-Hit.y / RoomSize.y);

float3 Wall = WallColors[Variant];
float3 Color = Wall;
if (ToLevel < ToBack && ToLevel < ToSide)
{
	Color = Dir.z > 0.0 ? float3(0.75, 0.73, 0.69) : FloorColors[Variant % 4];
}
else if (ToBack < ToSide)
{
	// Rueckwand mit Tuer, Schrank oder Bild
	float2 Back = Hit.xz;
	float Center = lerp(0.8, RoomSize.x - 0.8, frac(Variant * 0.37));
	float2 Half = Variant % 3 == 0 ? float2(0.45, 1.05) : Variant % 3 == 1 ? float2(0.7, 0.9) : float2(0.5, 0.35);
	float Middle = Variant % 3 == 2 ? 1.6 : Half.y;
	bool InObject = abs(Back.x - Center) < Half.x && abs(Back.y - Middle) < Half.y;
	Color = InObject ? Wall * 0.45 + float3(0.04, 0.03, 0.02) : Wall;
}
Color *= lerp(1.0, 0.35, Depth01);

// Vorhaenge dicht hinter dem Glas, bei jeder zweiten Variante
if (Variant % 2 == 1)
{
	float Curtain = Start.x + Dir.x * (0.15 / -Dir.y);
	float FromSide = min(Curtain, RoomSize.x - Curtain);
	float Fold = 0.8 + 0.2 * sin(Curtain * 60.0);
	Color = FromSide < 0.85 ? lerp(Wall, float3(0.8, 0.78, 0.72), 0.6) * Fold : Color;
}
return float4(Color, frac(Room) < LitShare01 ? 1.0 : 0.0);
)");

	/**
	 * Metallplättchen im Autolack, jedes mit eigener Neigung. RGB = Normale, A = Anteil Metall.
	 * In der Ferne sind sie kleiner als ein Pixel, dann zählt nur noch ihr Mittelwert.
	 */
	inline const TCHAR* const Flakes = TEXT(R"(
float2 Scaled = UvM * FlakesPerM;
int2 Cell = (int2)floor(Scaled);
uint Hash = (uint)Cell.x * 374761393u + (uint)Cell.y * 668265263u;
Hash = (Hash ^ (Hash >> 13)) * 1274126177u;
Hash = Hash ^ (Hash >> 16);
float3 Random = float3((float)(Hash & 1023u), (float)((Hash >> 10) & 1023u), (float)((Hash >> 20) & 1023u)) / 1023.0;

// Kantenlaenge eines Pixels in 1 m Entfernung bei 1440p: rund 0.8 mm
float PixelCells = DepthCm * 0.01 * 0.0008 * FlakesPerM;
float Detail = saturate(2.0 - 2.0 * PixelCells);
float Flake = Random.z < Density01 ? 1.0 : 0.0;
float2 Tilt = (float2(Random.x, Random.y) * 2.0 - 1.0) * (TiltShare01 * Flake * Detail);
return float4(normalize(float3(Tilt.x, Tilt.y, 1.0)), lerp(Density01, Flake, Detail));
)");

	/** Anteile der drei Projektionen, zusammen 1. */
	inline const TCHAR* const TriplanarWeights = TEXT(R"(
float3 Weights = pow(abs(SurfaceNormal), 4.0);
return Weights / (Weights.x + Weights.y + Weights.z);
)");

	/** Mischt die Neigungen der drei Projektionen auf die Normale der Fläche, Ergebnis in Weltachsen. */
	inline const TCHAR* const TriplanarNormal = TEXT(R"(
float3 FromX = SurfaceNormal + float3(0.0, AlongX.x, AlongX.y);
float3 FromY = SurfaceNormal + float3(AlongY.x, 0.0, AlongY.y);
float3 FromZ = SurfaceNormal + float3(AlongZ.x, AlongZ.y, 0.0);
return normalize(FromX * Weights.x + FromY * Weights.y + FromZ * Weights.z);
)");

	/**
	 * Bewegung im Wind in cm, in drei Ebenen aus den Eckfarben: Rot = Stamm, Grün = Ast, Blau = Blatt, Alpha = Takt des Asts.
	 * Der Stamm neigt sich mit dem Wind, in der stärksten Böe genau um WindTipCm. Äste wippen, Blätter flattern. Böen ziehen als Wellen über die Karte.
	 */
	inline const TCHAR* const Sway = TEXT(R"(
float SpeedMs = length(WindMs.xy);
float2 Along = SpeedMs > 0.01 ? WindMs.xy / SpeedMs : float2(1.0, 0.0);
float Beat = Shares.a * 6.2831853;
float Wave = dot(Position.xy, Along) * 0.0006 - TimeSec * 1.1;
float Gust = 0.7 + 0.2 * sin(Wave) + 0.1 * sin(Wave * 2.7);
float TrunkCm = WindTipCm * Shares.r * Gust;
float BranchCm = 0.4 * WindTipCm * Shares.g * sin(TimeSec * 2.1 + Wave + Beat);
float LeafCm = 0.2 * min(SpeedMs, 12.0) * Shares.b * sin(TimeSec * 9.0 + Beat * 7.0 + Position.z * 0.05);
return float3(Along.x * TrunkCm, Along.y * TrunkCm, BranchCm + LeafCm) * SwayShare01;
)");

	/**
	 * Eigener Farbton einer Pflanze und ihrer Blätter. X: Mischung aus Color und SecondColor, Y: Durchhalten bei Dürre.
	 * Jede Pflanze hat ihren eigenen Einschlag, jedes Blatt auch. Spitzen vertrocknen zuerst.
	 */
	inline const TCHAR* const PlantTone = TEXT(R"(
float Plant01 = frac(sin(dot(frac(Base.xy * 0.0013), float2(12.9898, 78.233))) * 43758.5453);
float Tone01 = saturate(LeafUv.x + 0.4 * (Plant01 - 0.5));
return float2(Tone01, 0.4 * Plant01 + 0.3 * LeafUv.x + 0.3 * (1.0 - saturate(Along01)));
)");

	/** So trocken ist es an einer Stelle, 0 bis 1. Senken von einigen Metern bleiben länger grün, dort kommen auch Boden und Pflanzen überein. */
	inline const TCHAR* const Dryness = TEXT(R"(
float2 PlaceM = Position.xy * 0.01;
float Damp01 = 0.5 + 0.25 * sin(PlaceM.x * 0.21 + 1.3 * sin(PlaceM.y * 0.13)) + 0.25 * sin(PlaceM.y * 0.17 - 1.7 * sin(PlaceM.x * 0.09));
return saturate((1.4 * Drought - 0.6 * Damp01 - 0.4 * Endurance01) * 2.5);
)");

	/** Gras unter Füßen und Reifen in cm. Tracks: Mitte des Quadrats, Uhr, Kantenlänge. Rechnet wie FSLGrassTracks::GetBend01. */
	inline const TCHAR* const Bend = TEXT(R"(
float2 FromCenter = abs(Position.xy - Tracks.xy);
if (max(FromCenter.x, FromCenter.y) > Tracks.w * 0.49)
{
	return float3(0.0, 0.0, 0.0);
}
float PressedAt = Texture2DSampleLevel(TrackMap, TrackMapSampler, frac(Position.xy / Tracks.w), 0).r;
float Bend01 = saturate(1.0 - (Tracks.z - PressedAt));
return float3(0.0, 0.0, -0.9 * Bend01 * max(Position.z - Base.z, 0.0));
)");

	/** Vier Wellen laufen mit dem Wind über tiefes Wasser, Regen macht die Fläche unruhig. Ergebnis: Normale. */
	inline const TCHAR* const Waves = TEXT(R"(
static const float2 Turns[4] = { float2(1.0, 0.0), float2(0.94, 0.34), float2(0.87, -0.5), float2(0.64, 0.77) };
float SpeedMs = length(WindMs.xy);
float2 Along = SpeedMs > 0.01 ? WindMs.xy / SpeedMs : float2(1.0, 0.0);
float2 PositionM = Position.xy * 0.01;
float2 Slope = float2(0.0, 0.0);
float LengthM = 4.0;
for (int Wave = 0; Wave < 4; ++Wave)
{
	float2 Dir = float2(Along.x * Turns[Wave].x - Along.y * Turns[Wave].y, Along.x * Turns[Wave].y + Along.y * Turns[Wave].x);
	float PerM = 6.2831853 / LengthM;
	Slope += Dir * cos(PerM * dot(Dir, PositionM) - sqrt(9.81 * PerM) * TimeSec);
	LengthM *= 0.47;
}
Slope *= WaveSlope * (0.3 + 0.1 * min(SpeedMs, 12.0) + Rain01);
return normalize(float3(-Slope.x, -Slope.y, 1.0));
)");
}
