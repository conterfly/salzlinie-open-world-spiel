// HLSL-Stücke der Partikel-Materialien M_Fx* und M_RainSplash. Fly rechnet genau wie FSLFxFlight in SLRender/SLFxBurst.cpp.

#pragma once

#include "CoreMinimal.h"

namespace SLFxCode
{
	/**
	 * Steht vor Fly und Life. Data0 bis Data8 sind die 36 Zahlen aus FSLFxBurst, Quad ist die Farbe der Ecke: Darin steckt die Nummer
	 * des Teilchens. Ein lokales struct ist die einzige Art, in einem Custom-Knoten eine Funktion zu haben.
	 */
	inline const TCHAR* const Timing = TEXT(R"(
struct FRnd
{
	uint Number;
	uint Cycle;
	uint Seed;
	float Get(uint Channel)
	{
		uint Value = Number * 374761393u + Cycle * 668265263u + Seed * 1440662683u + Channel * 2654435761u;
		Value = (Value ^ (Value >> 13)) * 1274126177u;
		Value = (Value ^ (Value >> 15)) * 2246822519u;
		return (float)((Value ^ (Value >> 16)) & 0xFFFFu) / 65535.0;
	}
};
FRnd Rnd;
Rnd.Number = (uint)(round(Quad.r * 255.0) + 256.0 * round(Quad.g * 255.0));
Rnd.Cycle = 0u;
Rnd.Seed = (uint)Data8.y;
float Passed = Clock - Data0.x;
Passed += Passed < -2048.0 ? 4096.0 : 0.0;
bool bLoops = Data0.y >= 0.0;
float LifeSec = max(Data0.z, 0.001);
float Delay = (Rnd.Number + Rnd.Get(0u)) / max(Data8.x, 1.0) * (bLoops ? LifeSec : Data0.w);
float Running = Passed - Delay;
float CycleNumber = bLoops ? floor(Running / LifeSec) : 0.0;
float Seconds = Running - CycleNumber * LifeSec;
Rnd.Cycle = (uint)max(CycleNumber, 0.0) % 64u;
float OwnLife = LifeSec * (0.6 + 0.4 * Rnd.Get(1u));
bool bAlive = Rnd.Number < (uint)(Data8.x + 0.5) && Running >= 0.0 && Seconds < OwnLife && !(bLoops && Delay + CycleNumber * LifeSec > Data0.y) && Rnd.Get(18u) >= frac(Data8.y);
float Age01 = saturate(Seconds / OwnLife);
)");

	/** Ort des Teilchens (At), Tempo (Speed) und Größe (Size). bLies: liegt still am Boden. */
	inline const TCHAR* const Fly = TEXT(R"(
struct FCone
{
	float3 Get(float3 Axis, float CosSpread, float First, float Second)
	{
		float Cos = lerp(1.0, CosSpread, First);
		float Sin = sqrt(max(1.0 - Cos * Cos, 0.0));
		float Turn = 6.2831853 * Second;
		float3 Helper = abs(Axis.z) < 0.9 ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0);
		float3 Side = normalize(cross(Helper, Axis));
		return Axis * Cos + (Side * cos(Turn) + cross(Axis, Side) * sin(Turn)) * Sin;
	}
};
struct FPath
{
	float3 From;
	float3 Start;
	float3 End;
	float Drag;
	float3 Place(float T) { return From + End * T + (Start - End) * ((1.0 - exp(-Drag * T)) / Drag); }
	float3 Tempo(float T) { return End + (Start - End) * exp(-Drag * T); }
};
FCone Cone;
FPath Path;
Path.Drag = max(Data3.z, 0.01);
Path.End = Data4.xyz + float3(0.0, 0.0, Data3.w / Path.Drag);
Path.Start = Data2.xyz + Cone.Get(Data1.xyz, Data1.w, Rnd.Get(2u), Rnd.Get(3u)) * lerp(Data3.x, Data3.y, Rnd.Get(4u));
float3 Ground = float3(Data5.xy, sqrt(max(1.0 - dot(Data5.xy, Data5.xy), 0.01)));
float Base = Data5.z * Ground.z;
Path.From = Cone.Get(float3(0.0, 0.0, 1.0), -1.0, Rnd.Get(5u), Rnd.Get(6u)) * (Data2.w * pow(max(Rnd.Get(7u), 0.000001), 1.0 / 3.0));
Path.From += Ground * max(-(Base + dot(Path.From, Ground)), 0.0);

// Aufprall: Der Zeitpunkt wird eingegrenzt, danach beginnt ein neuer Flug. Hoechstens dreimal.
float Left = Seconds;
bool bLies = false;
[loop] for (int Bounce = 0; Bounce < 3; ++Bounce)
{
	if (Data5.w <= 0.0 || bLies || !bAlive || Base + dot(Path.Place(Left), Ground) >= 0.0)
	{
		break;
	}
	float Low = 0.0;
	float High = Left;
	[loop] for (int Split = 0; Split < 12; ++Split)
	{
		float Middle = 0.5 * (Low + High);
		if (Base + dot(Path.Place(Middle), Ground) < 0.0)
		{
			High = Middle;
		}
		else
		{
			Low = Middle;
		}
	}
	float3 Hit = Path.Place(Low);
	float3 Impact = Path.Tempo(Low);
	float Into = dot(Impact, Ground);
	Path.From = Hit + Ground * max(-(Base + dot(Hit, Ground)), 0.0);
	Path.Start = (Impact - Ground * Into) * 0.7 + Ground * (abs(Into) * Data5.w);
	Left -= Low;
	bLies = abs(Into) * Data5.w < 25.0;
}
float3 At = bLies ? Path.From : Path.Place(Left);
float3 Speed = bLies ? float3(0.0, 0.0, 0.0) : Path.Tempo(Left);
if (!bLies && Data4.w > 0.0)
{
	float3 Wave = float3(Rnd.Get(8u), Rnd.Get(9u), Rnd.Get(10u));
	float3 Swing = sin(6.2831853 * Wave + Seconds * (1.5 + 2.0 * Wave)) - sin(6.2831853 * Wave);
	At += Swing * float3(1.0, 1.0, 0.5) * (Data4.w * 0.5 * Age01);
}
At += Ground * max(-(Base + dot(At, Ground)), 0.0);
float Size = lerp(Data6.x, Data6.y, 1.0 - (1.0 - Age01) * (1.0 - Age01)) * (0.7 + 0.6 * Rnd.Get(11u));

// Alles bezogen auf die Quelle. Source ist ihr Ort, von der Kamera aus gesehen.
float3 Source = FromEye - LocalPos;
float3 View = At + Source;
float FromEyeCm = max(length(View), 1.0);
float3 Away = View / FromEyeCm;
float PixelCm = 2.0 * FromEyeCm * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w;
float2 Corner = float2(Uv.x - 0.5, 0.5 - Uv.y);
)");

	/** Rauch und Feuer: Viereck, das zur Kamera schaut und sich dreht. W ist die Größe in cm. */
	inline const TCHAR* const PuffCorner = TEXT(R"(
float3 Right = normalize(cross(float3(0.0, 0.0, 1.0), Away) + float3(0.00001, 0.0, 0.0));
float3 Up = cross(Away, Right);
float Angle = (Rnd.Get(12u) - 0.5) * 1.2 + (Rnd.Get(13u) - 0.5) * 2.0 * Data6.z * Seconds;
float2 Turned = float2(Corner.x * cos(Angle) - Corner.y * sin(Angle), Corner.x * sin(Angle) + Corner.y * cos(Angle)) * Size;
return float4((bAlive ? At + Right * Turned.x + Up * Turned.y : float3(0.0, 0.0, 0.0)) - LocalPos, Size);
)");

	/** Funken und Tropfen: Strich entlang der Flugbahn. W: Deckkraft, denn schmaler als ein Bildpunkt würde es flimmern. */
	inline const TCHAR* const StreakCorner = TEXT(R"(
float Tempo = length(Speed);
float3 Along = Tempo > 1.0 ? Speed / Tempo : float3(0.0, 0.0, 1.0);
float3 Across = cross(Along, Away);
Across /= max(length(Across), 0.05);
float Width = max(Size, PixelCm * 1.2);
float Reach = max(Tempo * Data6.w, Width);
float Dim = saturate(Size / Width) * saturate(FromEyeCm / 40.0 - 0.3);
return float4((bAlive ? At + Along * (Reach * Corner.y) + Across * (Width * Corner.x) : float3(0.0, 0.0, 0.0)) - LocalPos, bAlive ? Dim : 0.0);
)");

	/** Feste Stücke: flache Teile, die im Raum taumeln und am Ende flach liegen. W ist der Zufall für Form und Farbe. */
	inline const TCHAR* const BitCorner = TEXT(R"(
float3 Tumble = Cone.Get(float3(0.0, 0.0, 1.0), -1.0, Rnd.Get(12u), Rnd.Get(13u));
float Angle = 6.2831853 * Rnd.Get(14u) + Data6.z * (0.4 + 0.6 * Rnd.Get(15u)) * Seconds;
float3 Edge = normalize(cross(abs(Tumble.z) < 0.9 ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0), Tumble));
float3 First = Edge * cos(Angle) + cross(Tumble, Edge) * sin(Angle);
float3 Second = normalize(Tumble * 0.7 + cross(First, Tumble));
Second = normalize(Second - First * dot(Second, First));
if (bLies)
{
	First = normalize(First - Ground * dot(First, Ground) + float3(0.0001, 0.0, 0.0));
	Second = cross(Ground, First);
	At += Ground * 0.3;
}
float Shown = max(Size, PixelCm);
return float4((bAlive ? At + (First * Corner.x + Second * Corner.y) * Shown : float3(0.0, 0.0, 0.0)) - LocalPos, Rnd.Get(16u));
)");

	/** X: Alter 0 bis 1, Y: Drehung des Vierecks, Z: Zufall, W: 1 solange es lebt. Läuft je Ecke. */
	inline const TCHAR* const Life = TEXT(R"(
float Angle = PuffTurn * ((Rnd.Get(12u) - 0.5) * 1.2 + (Rnd.Get(13u) - 0.5) * 2.0 * Data6.z * Seconds);
return float4(Age01, Angle, Rnd.Get(17u), bAlive ? 1.0 : 0.0);
)");

	/**
	 * Holt das Bild zum Alter aus der Bildfolge mit 8 x 8 Bildern und mischt zwei Nachbarn, damit nichts springt.
	 * Jedes zweite Teilchen ist gespiegelt.
	 */
	inline const TCHAR* const Page = TEXT(R"(
float Frame = min(Life.x, 0.999) * 63.0;
float First = floor(Frame);
float2 In = float2(Life.z > 0.5 ? 1.0 - Uv.x : Uv.x, Uv.y);
In = clamp(In, 0.004, 0.996);
float2 Dx = ddx(Uv) / 8.0;
float2 Dy = ddy(Uv) / 8.0;
float4 Now = Texture2DSampleGrad(Book, BookSampler, (float2(fmod(First, 8.0), floor(First / 8.0)) + In) / 8.0, Dx, Dy);
float Next = min(First + 1.0, 63.0);
float4 Then = Texture2DSampleGrad(Book, BookSampler, (float2(fmod(Next, 8.0), floor(Next / 8.0)) + In) / 8.0, Dx, Dy);
return lerp(Now, Then, Frame - First);
)");

	/** Richtung, aus der diese Stelle der Wolke Licht bekommt, in der Welt. Damit beleuchtet jede Lampe der Szene die richtige Seite. */
	inline const TCHAR* const SmokeNormal = TEXT(R"(
float2 Side = Page.xy * 2.0 - 1.0;
Side.x *= Life.z > 0.5 ? -1.0 : 1.0;
Side = float2(Side.x * cos(Life.y) - Side.y * sin(Life.y), Side.x * sin(Life.y) + Side.y * cos(Life.y));
float Front = sqrt(saturate(1.0 - dot(Side, Side))) * 0.8 + 0.2;
return normalize(ResolvedView.ViewRight * Side.x + ResolvedView.ViewUp * Side.y - ResolvedView.ViewForward * Front);
)");

	/** Deckkraft einer Wolke. Direkt vor der Kamera wird sie dünner, sonst wäre das Bild plötzlich weiß. */
	inline const TCHAR* const SmokeAlpha = TEXT(R"(
float In01 = saturate(Life.x * 20.0);
float Out01 = saturate((1.0 - Life.x) * 4.0);
float DepthCm = length(FromEye);
float Near01 = saturate(DepthCm / max(Size, 1.0) - 0.15) * saturate(DepthCm / 40.0 - 0.5);
return saturate(Density * Opacity01 * In01 * Out01 * Near01) * Life.w;
)");

	/** RGB: Licht der Flamme in cd/m2, A: Deckkraft des Rußes. */
	inline const TCHAR* const FireLight = TEXT(R"(
float Heat = saturate(Page.r * (1.0 - 0.35 * Life.x));
float Alpha = Page.g * saturate(Life.x * 20.0) * saturate((1.0 - Life.x) * 5.0) * Life.w * saturate(length(FromEye) / max(Size, 1.0) - 0.1);
float3 Tint = lerp(float3(1.0, 0.13, 0.012), Color.rgb, saturate(Heat * 1.25));
return float4(Tint * (Glow * Heat * Heat * Heat * Alpha), saturate(Alpha * Color.a));
)");

	/** Licht eines Funkens. Er kühlt ab: erst weißgelb, dann rot. */
	inline const TCHAR* const SparkLight = TEXT(R"(
float Side = saturate(1.0 - abs(2.0 * Uv.x - 1.0));
float Ends = saturate(4.0 * Uv.y) * saturate(4.0 - 4.0 * Uv.y);
float Heat = 1.0 - Life.x;
float3 Tint = Color.rgb * float3(1.0, lerp(0.35, 1.0, Heat), lerp(0.08, 1.0, Heat * Heat));
return Tint * (Glow * Heat * Heat * Side * Side * Ends * Dim * Life.w);
)");

	/** Deckkraft eines Tropfens. */
	inline const TCHAR* const DropAlpha = TEXT(R"(
float2 In = Uv * 2.0 - 1.0;
float Round = saturate(1.0 - dot(In * float2(1.0, 0.9), In * float2(1.0, 0.9)));
return sqrt(Round) * Opacity01 * Dim * saturate((1.0 - Life.x) * 6.0) * Life.w;
)");

	/** Umriss eines festen Stücks. Shape ist die Nummer aus ESLFxShape. Über 0,5 ist Material. */
	inline const TCHAR* const BitMask = TEXT(R"(
float2 In = Uv * 2.0 - 1.0;
float Turn = atan2(In.y, In.x);
float Far = length(In);
float Ragged = 0.72 + 0.14 * sin(3.0 * Turn + 40.0 * Random01) + 0.09 * sin(5.0 * Turn + 90.0 * Random01);
float Inside = Ragged - Far;
if (Shape > 0.5 && Shape < 1.5)
{
	// Blatt: vorn spitz, Rand leicht gezackt.
	float Along = In.x * 0.5 + 0.5;
	Inside = 0.62 * sin(3.14159 * pow(Along, 0.8)) * (0.94 + 0.06 * sin(60.0 * Along)) - abs(In.y);
}
else if (Shape > 1.5 && Shape < 2.5)
{
	// Scherbe: Dreieck mit zufaelliger Spitze.
	float Tip = 1.2 * Random01 - 0.6;
	Inside = min(min(In.y + 0.8, 0.9 - In.y - 1.6 * abs(In.x - Tip * (In.y * 0.5 + 0.5))), 1.0 - abs(In.x));
}
else if (Shape > 2.5 && Shape < 3.5)
{
	Inside = 0.1 + 0.08 * sin(9.0 * In.x + 30.0 * Random01) - abs(In.y) - 0.12 * abs(In.x);
}
else if (Shape > 4.5)
{
	Inside = 0.09 * saturate(1.05 - abs(In.x)) + 0.02 - abs(In.y - 0.25 * In.x * In.x);
}
return saturate(0.5 + Inside * 8.0) * LifeW;
)");

	/** Farbe eines festen Stücks: jedes ein wenig anders, Blätter mit heller Mittelrippe. */
	inline const TCHAR* const BitColor = TEXT(R"(
float3 Own = Color.rgb * (0.7 + 0.6 * Random01);
float Rib = Shape > 0.5 && Shape < 1.5 ? saturate(1.0 - abs(Uv.y * 2.0 - 1.0) * 16.0) : 0.0;
return clamp(Own * (1.0 + 0.5 * Rib), 0.02, 0.9);
)");

	inline const TCHAR* const BitRoughness = TEXT(R"(
return Shape > 1.5 && Shape < 2.5 ? 0.12 : 0.85;
)");

	/** Fläche des Stücks aus der Lage auf dem Bildschirm, immer zur Kamera hin. */
	inline const TCHAR* const BitNormal = TEXT(R"(
float3 Flat = normalize(cross(ddy(FromEye), ddx(FromEye)));
return dot(Flat, FromEye) > 0.0 ? -Flat : Flat;
)");

	/**
	 * Steht der Tropfen unter einem Dach? Rechnet wie FSLRoofMap::IsRainBlocked. World: Ort in der Welt, Flight: Flugrichtung,
	 * Roof: Mitte des Quadrats, leer, Kantenlänge. Setzt bBlocked.
	 */
	inline const TCHAR* const Roof = TEXT(R"(
bool bBlocked = false;
{
	float RoofTop = -1000000.0;
	float2 Off = abs(World.xy - RoofLay.xy);
	if (max(Off.x, Off.y) <= RoofLay.w * 0.48)
	{
		RoofTop = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((floor(World.xy * 128.0 / RoofLay.w) + 0.5) / 128.0), 0).r;
	}
	if (RoofTop > World.z + 5.0)
	{
		float3 Back = -Flight / max(-Flight.z, 0.1 * length(Flight));
		[loop] for (int Step = 1; Step <= 4; ++Step)
		{
			float3 Earlier = World + Back * ((RoofTop - World.z) * Step / 4.0);
			float Top = -1000000.0;
			Off = abs(Earlier.xy - RoofLay.xy);
			if (max(Off.x, Off.y) <= RoofLay.w * 0.48)
			{
				Top = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((floor(Earlier.xy * 128.0 / RoofLay.w) + 0.5) / 128.0), 0).r;
			}
			bBlocked = bBlocked || Top > Earlier.z - 25.0;
		}
	}
}
)");

	/**
	 * Kleine Krone, wo ein Tropfen auftrifft: genau auf dem höchsten festen Punkt aus der Dachkarte, also nie unter einem Dach.
	 * Der Ort bleibt in der Welt stehen, auch wenn die Kamera fährt. W: Alter 0 bis 1, unter 0 unsichtbar.
	 */
	inline const TCHAR* const SplashMove = TEXT(R"(
struct FRnd
{
	float Get(uint Number, uint Cycle, uint Channel)
	{
		uint Value = Number * 374761393u + Cycle * 668265263u + Channel * 2654435761u;
		Value = (Value ^ (Value >> 13)) * 1274126177u;
		Value = (Value ^ (Value >> 15)) * 2246822519u;
		return (float)((Value ^ (Value >> 16)) & 0xFFFFu) / 65535.0;
	}
};
FRnd Rnd;
uint Number = (uint)(round(Quad.r * 255.0) + 256.0 * round(Quad.g * 255.0));
float Phase = Clock / PeriodSec + Rnd.Get(Number, 0u, 0u);
uint Cycle = (uint)Phase;
float Age01 = frac(Phase);
float2 Seed = float2(Rnd.Get(Number, Cycle, 1u), Rnd.Get(Number, Cycle, 2u));
float2 Flat = (frac(Seed - Eye.xy / BoxSize) - 0.5) * BoxSize;
float2 World = Eye.xy + Flat;
float2 Off = abs(World - RoofLay.xy);
bool bShown = Rnd.Get(Number, Cycle, 3u) < Shown01 && max(Off.x, Off.y) <= RoofLay.w * 0.48;
float Top = -1000000.0;
if (bShown)
{
	// Auf glattem Boden gemischt, an Kanten zaehlt die eigene Zelle.
	float2 Scaled = World * 128.0 / RoofLay.w - 0.5;
	float2 Low = floor(Scaled);
	float2 Mix = Scaled - Low;
	float4 Tops;
	Tops.x = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(0.5, 0.5)) / 128.0), 0).r;
	Tops.y = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(1.5, 0.5)) / 128.0), 0).r;
	Tops.z = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(0.5, 1.5)) / 128.0), 0).r;
	Tops.w = Texture2DSampleLevel(RoofMap, RoofMapSampler, frac((Low + float2(1.5, 1.5)) / 128.0), 0).r;
	float Most = max(max(Tops.x, Tops.y), max(Tops.z, Tops.w));
	float Least = min(min(Tops.x, Tops.y), min(Tops.z, Tops.w));
	float Own = Mix.y < 0.5 ? (Mix.x < 0.5 ? Tops.x : Tops.y) : (Mix.x < 0.5 ? Tops.z : Tops.w);
	Top = Most - Least < 25.0 ? lerp(lerp(Tops.x, Tops.y, Mix.x), lerp(Tops.z, Tops.w, Mix.x), Mix.y) : Own;
	bShown = Top > -900000.0;
}
float3 At = float3(Flat, Top - Eye.z);
float FromEyeCm = max(length(At), 1.0);
float3 Away = At / FromEyeCm;
float3 Right = normalize(cross(float3(0.0, 0.0, 1.0), Away) + float3(0.00001, 0.0, 0.0));
float PixelCm = 2.0 * FromEyeCm * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w;
// Ganz nah und am Rand des Feldes wachsen die Kronen aus dem Nichts, sonst springen sie beim Gehen auf.
float Fade = saturate(FromEyeCm / 50.0 - 0.3) * saturate((0.5 * BoxSize - length(Flat)) / 200.0);
float Size = max(lerp(2.0, 5.5, sqrt(Age01)) * (0.6 + 0.8 * Rnd.Get(Number, Cycle, 4u)), 2.0 * PixelCm) * Fade;
float3 Corner = Right * ((Uv.x - 0.5) * Size) + float3(0.0, 0.0, (1.0 - Uv.y) * Size * 0.8);
return float4((bShown ? At + Corner : float3(0.0, 0.0, 0.0)) - LocalPos, bShown ? Age01 : -1.0);
)");

	/** Deckkraft der Krone: ein dünner Rand, aus dem sieben Tröpfchen springen und wieder fallen. */
	inline const TCHAR* const SplashShape = TEXT(R"(
if (Age01 < 0.0)
{
	return 0.0;
}
float2 In = float2(Uv.x * 2.0 - 1.0, 1.0 - Uv.y);
float Alpha = 0.0;
float Hop = 4.0 * Age01 * (1.0 - Age01);
[unroll] for (int Index = 0; Index < 7; ++Index)
{
	float Turn = 0.449 * Index + 0.2;
	float2 Drop = float2(cos(Turn) * (0.25 + 0.65 * Age01), Hop * (0.55 + 0.3 * frac(Index * 0.618)));
	float Far = length((In - Drop) * float2(1.0, 0.8));
	Alpha += saturate(1.0 - Far / 0.13);
}
float Wall = saturate(1.0 - abs(length(In * float2(1.0, 1.0 / max(0.7 * Hop, 0.05))) - (0.3 + 0.5 * Age01)) * 9.0);
return saturate(Alpha + 0.5 * Wall * (1.0 - Age01)) * saturate((1.0 - Age01) * 4.0) * 0.75;
)");
}
