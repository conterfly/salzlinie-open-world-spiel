// Umschlag um ein Ereignis, solange es wartet und im Protokoll steht.

#pragma once

#include "CoreMinimal.h"
#include "Events/SLEventPriority.h"
#include "GameplayTagContainer.h"
#include "Misc/Optional.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/WeakObjectPtrTemplates.h"

struct SLCORE_API FSLEventEnvelope
{
	/**
	 * Merkt sich die Objekte im Payload als schwache Referenz. In jedem Thread erlaubt.
	 * Die Speicherbereinigung kennt wartende Ereignisse nicht, darum sind die Zeiger im Payload allein nicht sicher.
	 */
	void WatchObjects();

	/** Setzt Zeiger auf inzwischen zerstörte Objekte im Payload auf nullptr. Vor jedem Lesen nötig, nur im Game Thread. */
	void DropLostObjects();

	FGameplayTag Tag;
	FInstancedStruct Payload;
	ESLEventPriority Priority = ESLEventPriority::Normal;

	/** Sekunden seit Programmstart. */
	double SentSec = 0.0;

	/** Weltposition in cm. Ohne Angabe gilt das Feld Location im Payload, falls es eins gibt. */
	TOptional<FVector> Location;

	/** Zahl der Verteilrunden, die beim Senden schon vorbei waren. */
	uint32 SentRound = 0;

	/** Das wievielte Glied einer Kette von Ereignissen, die einander auslösen. */
	int32 ChainIndex = 1;

	/** Zahl der Ereignisse, die in diesem stecken. */
	int32 MergedCount = 1;

private:
	/** In der Reihenfolge von SLEventPayload::VisitObjects. */
	TArray<FWeakObjectPtr, TInlineAllocator<2>> Objects;
};
