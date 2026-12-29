// HLSL-Stücke der Mastermaterialien. Nur, was mit Knoten unleserlich wäre.

#pragma once

#include "CoreMinimal.h"

namespace SLMaterialCode
{
	/**
	 * Strahl vom Auge durch das Glas in einen gedachten Raum. Er trifft genau eine der fünf Flächen.
	 * Room: ganze Zahl = Variante. Der Rest ist die Reihenfolge, in der abends Lichter angehen, siehe RoomLight.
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
return Color;
)");

	/**
	 * Lampe in einem Zimmer. OwnShare01: ab 1 eigener Anteil heller Zimmer (SLGlowData::LitShare01), darunter gilt LitShare01.
	 * Die Reihenfolge muss zu FSLLampSwitch::IsRoomLit passen. In einem Teil der Zimmer laeuft nur der Fernseher.
	 */
	inline const TCHAR* const RoomLight = TEXT(R"(
float Share01 = OwnShare01 >= 1.0 ? OwnShare01 - 1.0 : LitShare01;
if (frac(Room + Shift01) >= Share01)
{
	return float3(0.0, 0.0, 0.0);
}
float Mood = frac(Room * 7.137 + Shift01 * 3.71);
if (Mood > 0.93)
{
	// Bildschnitte im Film: springt etwa dreimal je Sekunde
	float Step = floor(TimeSec * 3.1 + Room * 10.0);
	float Beat = frac(sin(fmod(Step, 997.0) * 12.9898 + Room * 78.233) * 43758.5453);
	return float3(0.35, 0.52, 1.0) * lerp(0.12, 0.45, Beat);
}
float3 Tint = Mood < 0.6 ? float3(1.0, 0.68, 0.36) : Mood < 0.85 ? float3(1.0, 0.83, 0.62) : float3(0.9, 0.96, 1.0);
return Tint * lerp(0.45, 1.0, frac(Room * 13.71));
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

	/**
	 * Nässe einer Fläche. X: 0 bis 1, Y: Anteil unter freiem Himmel. Rechnet wie FSLRoofMap::GetShelter01 und FSLTrackMap::GetShare01.
	 * ObjectWet ab 2 ist die eigene Nässe eines Autos oder einer Figur, dann zählen Regen und Dächer der Karte nicht.
	 * Roof: Mitte des Quadrats, leer, Kantenlänge. Tires: Mitte, Uhr, Kantenlänge.
	 */
	inline const TCHAR* const Wetness = TEXT(R"(
if (ObjectWet >= 2.0)
{
	return float3(ObjectWet - 2.0, 1.0, 0.0);
}
float Open01 = 1.0;
// Sonne vormittags, mittags und nachmittags nach der Neigung der Flaeche.
float3 Sun = float3(SurfaceNormal.x * 0.819 + SurfaceNormal.z * 0.574, SurfaceNormal.y * 0.5 + SurfaceNormal.z * 0.866, SurfaceNormal.z * 0.574 - SurfaceNormal.x * 0.819);
Sun = clamp(Sun / float3(0.574, 0.866, 0.574), 0.0, 1.5);
if (Wets.x + Fills.x > 0.0)
{
	static const float RoofCells = 128.0;
	float3 Probe = Position + SurfaceNormal * 75.0;
	float2 FromRoof = abs(Probe.xy - Roof.xy);
	float2 FromSun = abs(Position.xy - Roof.xy);
	if (max(FromRoof.x, FromRoof.y) < Roof.w * 0.48)
	{
		float2 Scaled = Probe.xy * RoofCells / Roof.w - 0.5;
		float2 Low = floor(Scaled);
		float2 Mix = Scaled - Low;
		float4 Tops;
		Tops.x = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(0.5, 0.5)) / RoofCells), 0).r;
		Tops.y = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(1.5, 0.5)) / RoofCells), 0).r;
		Tops.z = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(0.5, 1.5)) / RoofCells), 0).r;
		Tops.w = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(1.5, 1.5)) / RoofCells), 0).r;
		float4 Covered = step(float4(Probe.z + 25.0, Probe.z + 25.0, Probe.z + 25.0, Probe.z + 25.0), Tops);
		Open01 = 1.0 - lerp(lerp(Covered.x, Covered.y, Mix.x), lerp(Covered.z, Covered.w, Mix.x), Mix.y);
	}
	if (max(FromSun.x, FromSun.y) < Roof.w * 0.48)
	{
		float2 Scaled = Position.xy * RoofCells / Roof.w - 0.5;
		float2 Low = floor(Scaled);
		float2 Mix = Scaled - Low;
		float3 LightA = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(0.5, 0.5)) / RoofCells), 0).gba;
		float3 LightB = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(1.5, 0.5)) / RoofCells), 0).gba;
		float3 LightC = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(0.5, 1.5)) / RoofCells), 0).gba;
		float3 LightD = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(1.5, 1.5)) / RoofCells), 0).gba;
		Sun *= lerp(lerp(LightA, LightB, Mix.x), lerp(LightC, LightD, Mix.x), Mix.y);
	}
}
float Wet01 = saturate(Wets.x - dot(Sun, float3(Wets.x - Wets.y, Wets.x - Wets.z, Wets.x - Wets.w))) * Share01;
float Fill01 = saturate(Fills.x - dot(Sun, float3(Fills.x - Fills.y, Fills.x - Fills.z, Fills.x - Fills.w)));
Wet01 *= Open01;
float2 FromTires = abs(Position.xy - Tires.xy);
if (Wet01 > 0.0 && SurfaceNormal.z > 0.7 && max(FromTires.x, FromTires.y) < Tires.w * 0.49)
{
	float PressedAt = Texture2DSampleLevel(TireMap, TireMapSampler, frac(Position.xy / Tires.w), 0).r;
	Wet01 *= 1.0 - TireClear01 * saturate(1.0 - (Tires.z - PressedAt));
}
return float3(max(Wet01, ObjectWet), Open01, Fill01);
)");

	/**
	 * Pfütze auf ebenem Boden. XY: Neigung der Wasserfläche aus Tropfenringen und Wind, Z: Anteil Wasserfläche, W: Rauheit des Wassers.
	 * Rechnet wie FSLWaterBalance::GetDepthCm. Hollows: Mitte des Quadrats, leer, Kantenlänge.
	 */
	inline const TCHAR* const Puddle = TEXT(R"(
float2 FromCenter = abs(Position.xy - Hollows.xy);
float Edge01 = max(FromCenter.x, FromCenter.y) / Hollows.w;
if (Fill01 <= 0.0 || SurfaceNormal.z < 0.9 || Edge01 > 0.49)
{
	return float4(0.0, 0.0, 0.0, 1.0);
}
float HollowCm = Texture2DSampleLevel(PuddleMap, PuddleMapSampler, frac(Position.xy / Hollows.w), 0).r * 5.1;
float DepthCm = max(min(HollowCm, 3.0) - 3.0 * (1.0 - Fill01), 0.0) * Open01;
float Water01 = smoothstep(0.02, 0.3, DepthCm) * saturate((0.49 - Edge01) * 10.0);
if (Water01 <= 0.0)
{
	return float4(0.0, 0.0, 0.0, 1.0);
}
// Zwei Lagen Tropfenringe, damit sich das Muster nicht sichtbar wiederholt. 16 Bilder in 4 x 4 Feldern.
float2 Slope = float2(0.0, 0.0);
// Weit weg waeren die Ringe nur Flimmern. Dort macht der Regen das Wasser stattdessen rauer.
float Near01 = saturate(1.5 - ViewCm / 2000.0);
if (Rings01 * Near01 > 0.0)
{
	for (int Layer = 0; Layer < 2; ++Layer)
	{
		float2 Uv = frac(Position.xy / (Layer == 0 ? 60.0 : 43.0) + Layer * float2(0.37, 0.61));
		float Frame = frac(TimeSec * 1.1 + Layer * 0.43) * 16.0;
		float First = floor(Frame);
		float Next = fmod(First + 1.0, 16.0);
		float2 Inside = clamp(Uv, 0.004, 0.996);
		float2 A = Texture2DSampleLevel(RingMap, RingMapSampler, (Inside + float2(fmod(First, 4.0), floor(First / 4.0))) * 0.25, 0).rg;
		float2 B = Texture2DSampleLevel(RingMap, RingMapSampler, (Inside + float2(fmod(Next, 4.0), floor(Next / 4.0))) * 0.25, 0).rg;
		Slope += (lerp(A, B, Frame - First) * 2.0 - 1.0) * Rings01 * Near01;
	}
}
// Wind kraeuselt nur tieferes Wasser.
float Ripple = 0.012 * min(length(WindMs.xy), 10.0) * saturate(DepthCm);
Slope += Ripple * float2(sin(Position.x * 0.31 + Position.y * 0.17 - TimeSec * 6.0), sin(Position.y * 0.37 - Position.x * 0.13 - TimeSec * 5.0));
return float4(Slope * Near01 * Water01, Water01, 0.08 + 0.17 * Rings01 * (1.0 - Near01));
)");

	/** Abdrücke aus RT_PrintMap, siehe FSLPrintMap: Neigung (XY, Weltachsen), Tiefe 0 bis 1, Fleck (über 0 Matsch, unter 0 Gummi). */
	inline const TCHAR* const Prints = TEXT(R"(
float2 FromCenter = abs(Position.xy - Prints.xy);
if (Share01 <= 0.0 || SurfaceNormal.z < 0.7 || max(FromCenter.x, FromCenter.y) > Prints.w * 0.49)
{
	return float4(0.0, 0.0, 0.0, 0.0);
}
static const int Cells = 2048;
float CellCm = Prints.w / Cells;
float2 Scaled = Position.xy / CellCm - 0.5;
int2 Low = int2(floor(Scaled));
float2 Mix = Scaled - floor(Scaled);
int Level = int(floor(Position.z / 150.0)) & 7;
float Depths[4];
float Stains[4];
for (int Index = 0; Index < 4; ++Index)
{
	// Vier Punkte von Hand mischen: Der Fleck traegt sein Stockwerk mit, das darf kein Filter verwischen.
	int2 Cell = (Low + int2(Index & 1, Index >> 1)) & (Cells - 1);
	float2 Bytes = PrintMap.Load(int3(Cell, 0)).rg * 255.0 + 0.5;
	int Mark = int(Bytes.y);
	int Away = abs((Mark >> 5) - Level);
	float Here = min(Away, 8 - Away) <= 1 ? Share01 : 0.0;
	int Stain = Mark & 31;
	Depths[Index] = floor(Bytes.x) * 0.1 * Here;
	Stains[Index] = (Stain > 15 ? (Stain - 15) / 16.0 : Stain / -15.0) * Here;
}
float2 Slope;
Slope.x = lerp(Depths[1] - Depths[0], Depths[3] - Depths[2], Mix.y) / CellCm;
Slope.y = lerp(Depths[2] - Depths[0], Depths[3] - Depths[1], Mix.x) / CellCm;
float DepthCm = lerp(lerp(Depths[0], Depths[1], Mix.x), lerp(Depths[2], Depths[3], Mix.x), Mix.y);
float Stain01 = lerp(lerp(Stains[0], Stains[1], Mix.x), lerp(Stains[2], Stains[3], Mix.x), Mix.y);
return float4(clamp(Slope, -1.2, 1.2), saturate(DepthCm / 3.0), Stain01);
)");

	/** Zweige weichen Koerpern aus, dicke Äste kaum. Ein gerammter Stamm schwingt um seinen Fuß. */
	inline const TCHAR* const Push = TEXT(R"(
float4 Bodies[6] = { Push0, Push1, Push2, Push3, Push4, Push5 };
float Loose01 = saturate((Position.z - Base.z) / 40.0) * saturate(max(Shares.r * 3.0, max(Shares.g * 4.0, Shares.b)));
// Kakteen und Agaven sind steif.
Loose01 *= saturate((SwayShare01 - 0.2) * 8.0);
float3 Move = float3(0.0, 0.0, 0.0);
for (int Index = 0; Index < 6; ++Index)
{
	float4 Body = Bodies[Index];
	float2 Away = Position.xy - Body.xy;
	float Beside = length(Away);
	float Above = max(abs(Position.z - Body.z) - 80.0, 0.0);
	float Near = sqrt(Beside * Beside + Above * Above);
	if (Near < Body.w * 1.6)
	{
		// Aussen ruecken die Zweige zusammen, innen bleibt genau der Koerper frei.
		float MoveCm = (Body.w - Near * 0.625) * Loose01;
		Move.xy += Away / max(Beside, 1.0) * MoveCm;
		Move.z -= 0.35 * MoveCm;
	}
}
float2 FromStem = Base.xy - Shake.xy;
if (dot(FromStem, FromStem) < 2500.0)
{
	Move.xy += Shake.zw * Shares.r * SwayShare01;
}
return Move;
)");

	/** Gras unter Füßen und Reifen in cm. Tracks: Mitte des Quadrats, Uhr, Kantenlänge. Rechnet wie FSLTrackMap::GetShare01. */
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
