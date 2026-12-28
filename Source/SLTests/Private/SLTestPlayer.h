// Lokaler Spieler mit ASLPlayerController für Tests, ohne Fenster. Tasten laufen durch Enhanced Input.

#pragma once

#include "CoreMinimal.h"
#include "SLTestGame.h"
#include "Templates/UniquePtr.h"
#include "UObject/StrongObjectPtr.h"

class ASLPlayerController;
class ULocalPlayer;
class USLInputComponent;
struct FGameplayTag;
struct FKey;

/** Die Zeit läuft nur mit Step. Gespeicherte Tastenbelegungen des Nutzers werden weder benutzt noch verändert. */
class FSLTestPlayer
{
public:
	/** Mit eigener Welt. */
	FSLTestPlayer();

	/** In einer vorhandenen Welt, die länger lebt und schon für das Spiel vorbereitet ist. Ihr Tick zählt dann die Zeit. */
	explicit FSLTestPlayer(FSLTestGame& ExistingGame);

	~FSLTestPlayer();

	FSLTestPlayer(const FSLTestPlayer&) = delete;
	FSLTestPlayer& operator=(const FSLTestPlayer&) = delete;

	/** false, wenn Spieler, Eingabekomponente oder Tastenbelegung fehlen. */
	bool IsReady() const;

	ASLPlayerController* GetController() const { return Controller; }
	USLInputComponent* GetInput() const;

	void Press(const FKey& Key);
	void Release(const FKey& Key);

	/** Löst eine Achsen-Aktion wie Look im nächsten Frame einmal aus, an Tasten und Totzone vorbei. */
	void InjectAxis(const FGameplayTag& Tag, const FVector2D& Axis);

	/** Lässt Frames von 10 ms ablaufen, mindestens einen. */
	void Step(float Seconds = 0.0f);

	/** Ein Frame mit dieser Dauer. */
	void StepFrame(float FrameSec);

	/** Übernimmt geänderte Kontexte. Im Spiel macht das die Engine zwischen zwei Frames. */
	void ApplyContexts();

private:
	void Join();
	void SendKey(const FKey& Key, bool bDown);

	/** Leer, wenn die Welt jemand anderem gehört. */
	TUniquePtr<FSLTestGame> OwnGame;
	FSLTestGame& Game;
	TStrongObjectPtr<ULocalPlayer> LocalPlayer;

	/** Gehört der Testwelt. */
	ASLPlayerController* Controller = nullptr;
};
