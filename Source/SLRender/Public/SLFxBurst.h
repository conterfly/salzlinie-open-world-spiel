// Eine Ladung Teilchen: 36 Zahlen, aus denen die Grafikkarte jede Flugbahn selbst ausrechnet.

#pragma once

#include "CoreMinimal.h"

/**
 * Wird als Custom Primitive Data an das Material übergeben, genau in dieser Reihenfolge. Längen in cm, Zeiten in s, Tempo in cm/s.
 * Keine Rechnung je Bild auf dem Prozessor: Ort, Größe und Alter folgen nur aus diesen Werten und der Uhr.
 */
struct FSLFxBurst
{
	/** Auf der Uhr FxClockSec aus MPC_World. */
	float StartSec = 0.0f;

	/** So lange nach StartSec entsteht noch Neues. Unter 0: einmaliger Effekt, jedes Teilchen lebt nur einmal. */
	float StopSec = -1.0f;
	float LifeSec = 1.0f;
	float BirthSec = 0.0f;

	FVector3f Axis = FVector3f::UpVector;
	float CosSpread = 1.0f;

	FVector3f Move = FVector3f::ZeroVector;
	float Source = 0.0f;

	float MinSpeed = 0.0f;
	float MaxSpeed = 0.0f;
	float Drag = 1.0f;
	float Lift = 0.0f;

	FVector3f Air = FVector3f::ZeroVector;
	float Swirl = 0.0f;

	/** Neigung des Bodens darunter. Z folgt daraus, der Boden zeigt immer nach oben. */
	float GroundX = 0.0f;
	float GroundY = 0.0f;

	/** Höhe der Quelle über dem Boden, senkrecht gemessen. */
	float GroundHeight = 0.0f;
	float Bounce = 0.0f;

	float StartSize = 1.0f;
	float EndSize = 1.0f;
	float SpinRad = 0.0f;
	float StreakSec = 0.0f;

	FLinearColor Color = FLinearColor::White;

	/** Teilchen, die wirklich fliegen. Das Mesh kann mehr Vierecke haben. */
	float Count = 0.0f;

	/** Ganze Zahl von 0 bis 4095. Der Rest hinter dem Komma ist der Anteil der Teilchen, die das Budget gerade weglässt. */
	float Seed = 0.0f;
	float Glow = 0.0f;

	/** Nummer aus ESLFxShape. */
	float Shape = 0.0f;
};

static_assert(sizeof(FSLFxBurst) == 36 * sizeof(float));

/** Zustand eines Teilchens. */
struct FSLFxParticle
{
	/** Bezogen auf die Quelle. */
	FVector3f Place = FVector3f::ZeroVector;
	FVector3f Speed = FVector3f::ZeroVector;
	float Size = 0.0f;

	/** 0 = gerade entstanden, 1 = am Ende. */
	float Age01 = 0.0f;
	bool bAlive = false;
};

/** Dieselbe Rechnung wie SLFxCode::Fly im Material. Der Prozessor braucht sie für Umriss, Budget und Tests. */
struct SLRENDER_API FSLFxFlight
{
	/** StopSec eines Effekts, der bis auf Weiteres läuft. */
	static constexpr float Endless = 1.0e9f;

	/** Nach so vielen Sekunden beginnt die Uhr von vorn, damit float genau bleibt. */
	static constexpr double ClockWrapSec = 4096.0;

	/** Vielfaches der Lebenszeit, nach dem sich ein laufender Effekt wiederholt. */
	static constexpr int32 CycleCount = 64;

	/** Zeit seit StartSec, auch über den Umlauf der Uhr hinweg. */
	static double GetPassedSec(const FSLFxBurst& Burst, double ClockSec);

	static FSLFxParticle Get(const FSLFxBurst& Burst, int32 Index, double PassedSec);

	/** Umriss aller Teilchen über die ganze Zeit, bezogen auf die Quelle. Mit etwas Rand. */
	static FBox GetBounds(const FSLFxBurst& Burst);

	/** Zeit, nach der von einem einmaligen Effekt nichts mehr zu sehen ist. */
	static double GetLengthSec(const FSLFxBurst& Burst) { return static_cast<double>(Burst.BirthSec) + Burst.LifeSec; }

	/** Zufall eines Teilchens, 0 bis 1. Channel trennt Richtung, Tempo, Größe und so weiter. */
	static float GetRandom01(uint32 Index, uint32 Cycle, uint32 Seed, uint32 Channel);
};
