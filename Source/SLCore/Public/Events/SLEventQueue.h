// Drei Warteschlangen, je Priorität eine. Einreihen darf jeder Thread, verteilt wird im Game Thread mit Zeitbudget.

#pragma once

#include "Containers/MpscQueue.h"
#include "CoreMinimal.h"
#include "Events/SLEventEnvelope.h"
#include "Events/SLEventRule.h"
#include "Templates/Function.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include <atomic>

class USLEventPolicy;

/**
 * Reihenfolge je Runde: alle Immediate, überfällige Low, fertig gesammelte, Normal, Low.
 * Immediate darf das Budget überziehen, alles andere wartet dann auf die nächste Runde.
 */
class SLCORE_API FSLEventQueue
{
public:
	using FDeliver = TFunctionRef<void(FSLEventEnvelope& /*Event*/)>;

	/** Vor dem ersten Push und danach nie wieder, denn andere Threads lesen die Regeln ohne Sperre. */
	void SetPolicy(const USLEventPolicy& Policy);

	/** Setzt Priorität und Runde und reiht ein. Aus jedem Thread erlaubt, ohne Sperre. */
	void Push(FSLEventEnvelope&& Event);

	/** Eine Runde. NowSec entscheidet nur, welche Sammlungen fertig sind. */
	void Pump(double NowSec, FDeliver Deliver);

	/** Verwirft alles, was noch wartet. */
	void Reset();

	/** Eingereiht, aber noch nicht zugestellt. Zusammengefasste zählen als eins. */
	int32 GetWaitingCount() const { return WaitingCount.load(std::memory_order_relaxed); }

	/** Zustellzeit der letzten Runde mit allen Empfängern. */
	double GetLastPumpMs() const { return LastPumpMs; }

	/** Zugestellte Ereignisse der letzten Runde. */
	int32 GetLastPumpCount() const { return LastPumpCount; }

private:
	using FQueue = TMpscQueue<FSLEventEnvelope>;

	/** Gleiche Ereignisse, von denen am Ende nur das stärkste ankommt. */
	struct FCollection
	{
		FSLEventEnvelope Strongest;
		TWeakObjectPtr<UObject> Key;
		double EndSec = 0.0;
	};

	/** Zeitnahme einer Runde. */
	struct FRound
	{
		FDeliver Deliver;
		double StartSec;

		/** Ende des letzten Schritts. Ein Schritt ist alles zwischen zwei Aufrufen von HasTime. */
		double LastSec;
		double LongestSec = 0.0;
		int32 DeliveredCount = 0;

		/** Ohne Immediate, aber mit allen, die nur in eine Sammlung kamen. */
		int32 HandledCount = 0;
	};

	/** Stellt alle Sammlungen zu, deren Zeit um ist. */
	void DeliverDue(FRound& Round, double NowSec);
	void DeliverOne(FRound& Round, FSLEventEnvelope& Event);

	/** false, wenn ein weiterer Schritt das Budget sprengen könnte. Einer je Runde geht immer, sonst käme ein langes Ereignis nie an. */
	bool HasTime(FRound& Round) const;

	/** Stellt zu oder legt das Ereignis zu seiner Sammlung. */
	void Handle(FRound& Round, FSLEventEnvelope& Event);

	/** false, wenn das Ereignis einzeln zugestellt werden muss. */
	bool Collect(FRound& Round, FSLEventEnvelope& Event);

	/** true, wenn Next das stärkere ist. Bei völligem Gleichstand gewinnt das neuere. */
	static bool IsStronger(const FSLEventRule& Rule, const FSLEventEnvelope& Next, const FSLEventEnvelope& Current);

	FQueue Immediate;
	FQueue Normal;
	FQueue Low;

	/** Nach SetPolicy unverändert. */
	TMap<FGameplayTag, FSLEventRule> Rules;
	double BudgetSec = 0.0;
	uint32 LowMaxFrameCount = 1;

	/** Nur im Game Thread. Meist leer, selten mehr als ein paar Autos. */
	TArray<FCollection> Collections;

	std::atomic<uint32> RoundNumber = 0;
	std::atomic<int32> WaitingCount = 0;
	double LastPumpMs = 0.0;
	int32 LastPumpCount = 0;
};
