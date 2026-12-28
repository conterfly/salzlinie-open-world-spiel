#include "Events/SLEventQueue.h"

#include "Events/SLEventPayload.h"
#include "Events/SLEventPolicy.h"
#include "HAL/PlatformTime.h"

void FSLEventQueue::SetPolicy(const USLEventPolicy& Policy)
{
	check(IsInGameThread());
	Rules.Reset();
	for (const FSLEventRule& Rule : Policy.Rules)
	{
		if (Rule.Tag.IsValid())
		{
			Rules.Add(Rule.Tag, Rule);
		}
	}
	BudgetSec = Policy.FrameBudgetMs / 1000.0;
	LowMaxFrameCount = static_cast<uint32>(FMath::Max(1, Policy.LowMaxFrameCount));
}

void FSLEventQueue::Push(FSLEventEnvelope&& Event)
{
	const FSLEventRule* const Rule = Rules.Find(Event.Tag);
	Event.Priority = Rule != nullptr ? Rule->Priority : ESLEventPriority::Normal;
	Event.SentRound = RoundNumber.load(std::memory_order_relaxed);
	FQueue& Queue = Event.Priority == ESLEventPriority::Immediate ? Immediate : Event.Priority == ESLEventPriority::Low ? Low : Normal;
	WaitingCount.fetch_add(1, std::memory_order_relaxed);
	Queue.Enqueue(MoveTemp(Event));
}

void FSLEventQueue::Pump(double NowSec, FDeliver Deliver)
{
	check(IsInGameThread());
	const uint32 Number = RoundNumber.fetch_add(1, std::memory_order_relaxed) + 1;
	const double StartSec = FPlatformTime::Seconds();
	FRound Round{ Deliver, StartSec, StartSec };

	// Auch was ein Empfänger jetzt neu als Immediate schickt, kommt noch in dieser Runde an. Endlos geht das nicht, der Bus begrenzt Ketten.
	while (TOptional<FSLEventEnvelope> Event = Immediate.Dequeue())
	{
		DeliverOne(Round, *Event);
	}
	Round.LastSec = FPlatformTime::Seconds();

	// Überfällig ist, was sonst erst nach der erlaubten Zahl von Bildern ankäme.
	for (const FSLEventEnvelope* First = Low.Peek(); First != nullptr && HasTime(Round); First = Low.Peek())
	{
		if (Number - First->SentRound < LowMaxFrameCount)
		{
			break;
		}
		TOptional<FSLEventEnvelope> Event = Low.Dequeue();
		Handle(Round, *Event);
	}

	DeliverDue(Round, NowSec);
	for (FQueue* const Queue : { &Normal, &Low })
	{
		while (HasTime(Round))
		{
			TOptional<FSLEventEnvelope> Event = Queue->Dequeue();
			if (!Event.IsSet())
			{
				break;
			}
			Handle(Round, *Event);
		}
	}

	// Nach einem langen Bild kann die Sammelzeit schon um sein, wenn das Ereignis erst aus der Warteschlange kommt.
	DeliverDue(Round, NowSec);

	LastPumpMs = (FPlatformTime::Seconds() - Round.StartSec) * 1000.0;
	LastPumpCount = Round.DeliveredCount;
}

void FSLEventQueue::Reset()
{
	for (FQueue* const Queue : { &Immediate, &Normal, &Low })
	{
		while (Queue->Dequeue().IsSet())
		{
			WaitingCount.fetch_sub(1, std::memory_order_relaxed);
		}
	}
	WaitingCount.fetch_sub(Collections.Num(), std::memory_order_relaxed);
	Collections.Reset();
}

void FSLEventQueue::DeliverDue(FRound& Round, double NowSec)
{
	for (int32 Index = 0; Index < Collections.Num() && HasTime(Round);)
	{
		if (Collections[Index].EndSec > NowSec)
		{
			++Index;
			continue;
		}
		// Erst entfernen, dann zustellen: Der Empfänger kann über den Bus wieder hierher gelangen.
		FSLEventEnvelope Event = MoveTemp(Collections[Index].Strongest);
		Collections.RemoveAt(Index);
		++Round.HandledCount;
		DeliverOne(Round, Event);
	}
}

void FSLEventQueue::DeliverOne(FRound& Round, FSLEventEnvelope& Event)
{
	WaitingCount.fetch_sub(1, std::memory_order_relaxed);
	Event.DropLostObjects();
	Round.Deliver(Event);
	++Round.DeliveredCount;
}

bool FSLEventQueue::HasTime(FRound& Round) const
{
	const double Sec = FPlatformTime::Seconds();
	Round.LongestSec = FMath::Max(Round.LongestSec, Sec - Round.LastSec);
	Round.LastSec = Sec;
	return Round.HandledCount == 0 || Sec - Round.StartSec + Round.LongestSec < BudgetSec;
}

void FSLEventQueue::Handle(FRound& Round, FSLEventEnvelope& Event)
{
	++Round.HandledCount;
	if (!Collect(Round, Event))
	{
		DeliverOne(Round, Event);
	}
}

bool FSLEventQueue::Collect(FRound& Round, FSLEventEnvelope& Event)
{
	const FSLEventRule* const Rule = Rules.Find(Event.Tag);
	if (Rule == nullptr || Rule->CoalesceSec <= 0.0f || USLEventPolicy::IsCrime(Event.Tag))
	{
		return false;
	}

	Event.DropLostObjects();
	UObject* Key = nullptr;
	if (!Rule->KeyField.IsNone())
	{
		// Ohne Objekt ist unklar, was zusammengehört.
		Key = SLEventPayload::GetObject(Event.Payload, Rule->KeyField).Get(nullptr);
		if (Key == nullptr)
		{
			return false;
		}
	}

	const int32 Index = Collections.IndexOfByPredicate([&Event, Key](const FCollection& Collection)
	{
		return Collection.Strongest.Tag == Event.Tag && Collection.Key == Key;
	});
	if (Index != INDEX_NONE && Event.SentSec < Collections[Index].EndSec)
	{
		FSLEventEnvelope& Strongest = Collections[Index].Strongest;
		Strongest.DropLostObjects();
		const int32 MergedCount = Strongest.MergedCount + Event.MergedCount;
		if (IsStronger(*Rule, Event, Strongest))
		{
			Strongest = MoveTemp(Event);
		}
		Strongest.MergedCount = MergedCount;
		WaitingCount.fetch_sub(1, std::memory_order_relaxed);
		return true;
	}

	FCollection Next;
	Next.EndSec = Event.SentSec + Rule->CoalesceSec;
	Next.Key = Key;
	Next.Strongest = MoveTemp(Event);
	if (Index == INDEX_NONE)
	{
		Collections.Add(MoveTemp(Next));
		return true;
	}

	// Nach einem langen Bild wartet die alte Sammlung noch. Sie geht zuerst hinaus, damit die Reihenfolge stimmt.
	Swap(Collections[Index], Next);
	DeliverOne(Round, Next.Strongest);
	return true;
}

bool FSLEventQueue::IsStronger(const FSLEventRule& Rule, const FSLEventEnvelope& Next, const FSLEventEnvelope& Current)
{
	for (const FName Field : Rule.RankFields)
	{
		const double NextValue = SLEventPayload::GetNumber(Next.Payload, Field).Get(0.0);
		const double CurrentValue = SLEventPayload::GetNumber(Current.Payload, Field).Get(0.0);
		if (NextValue != CurrentValue)
		{
			return NextValue > CurrentValue;
		}
	}
	return true;
}
