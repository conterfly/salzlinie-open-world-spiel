// Aufgezeichnete Eingaben: Stand der Welt am Anfang, danach jede Taste mit ihrem Zeitpunkt.

#pragma once

#include "CoreMinimal.h"
#include "Save/SLSaveData.h"

/** Eine Taste, ein Mausweg oder ein Stickwert. */
struct FSLInputEvent
{
	/** Ab hier wirkt die Eingabe, in Sekunden seit Beginn der Aufnahme. */
	double TimeSec = 0.0;
	FName Key;

	/** EInputEvent der Engine. */
	uint8 Event = 0;
	float Amount = 0.0f;
	int32 SampleCount = 1;
};

/** Ein Bild der Aufnahme, gemessen vor der Bewegung. */
struct FSLInputFrame
{
	double TimeSec = 0.0;
	FRotator View = FRotator::ZeroRotator;

	/** Ort der Figur oder ihres Autos, um die Abweichung beim Abspielen zu messen. */
	FVector Location = FVector::ZeroVector;

	/** Tempo der Figur in cm/s. Der Spielstand kennt es nicht, ohne es begänne die Wiedergabe im Stand. */
	FVector Velocity = FVector::ZeroVector;
	bool bFalling = false;
};

/** Startwert für den Zufall. */
struct FSLInputSeed
{
	double TimeSec = 0.0;
	int32 Seed = 0;
};

struct SLCORE_API FSLInputRecording
{
	FSLSaveData Start;

	/** Tasten, die schon vor dem Anfang gedrückt waren. */
	TArray<FSLInputEvent> Held;

	TArray<FSLInputEvent> Events;
	TArray<FSLInputFrame> Frames;
	TArray<FSLInputSeed> Seeds;
	double DurationSec = 0.0;

	bool IsValid() const { return Frames.Num() >= 2 && DurationSec > 0.0; }

	/** Hängt eine Aufnahme an, die genau dort beginnt, wo diese endet. Ihr Anfangsstand entfällt. */
	void Append(const FSLInputRecording& Next);

	/** Bild davor und danach gemischt. */
	FSLInputFrame GetFrameAt(double TimeSec) const;

	TArray<uint8> Encode() const;

	/** false bei fremden oder beschädigten Daten. */
	static bool Decode(const TArray<uint8>& Bytes, FSLInputRecording& OutRecording);
};
