#include "SLEventBus.h"

#include "Async/Async.h"
#include "Engine/GameInstance.h"
#include "SLCoreCsv.h"
#include "SLGameInstanceLookup.h"
#include "SLLog.h"

void USLEventBus::Deinitialize()
{
	Channels.Reset();
	Super::Deinitialize();
}

USLEventBus* USLEventBus::Get(const UObject* WorldContext)
{
	const UGameInstance* const GameInstance = SLCore::FindGameInstance(WorldContext);
	return GameInstance ? GameInstance->GetSubsystem<USLEventBus>() : nullptr;
}

void USLEventBus::Broadcast(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	if (!ensureMsgf(IsInGameThread(), TEXT("Ereignis %s kommt aus einem Worker-Thread und wird umgeleitet"), *Tag.ToString()))
	{
		AsyncTask(ENamedThreads::GameThread, [WeakThis = TWeakObjectPtr<USLEventBus>(this), Tag, Payload]()
		{
			if (USLEventBus* const Bus = WeakThis.Get())
			{
				Bus->Broadcast(Tag, Payload);
			}
		});
		return;
	}

	if (!ensureMsgf(Tag.IsValid(), TEXT("Ereignis ohne gueltigen Tag")))
	{
		return;
	}

	CSV_SCOPED_TIMING_STAT(SLCore, EventBus);

	const TUniquePtr<FChannel>* const FoundChannel = Channels.Find(Tag);
	if (FoundChannel == nullptr)
	{
		// Kein Empfänger ist kein Fehler (Master 4.3).
		return;
	}

	FChannel& Channel = **FoundChannel;
	const uint64 Serial = ++EventSerial;

	// Wer sich ab jetzt anmeldet, steht hinter SubscriberCount und bekommt erst das nächste Ereignis.
	const int32 SubscriberCount = Channel.Subscribers.Num();

	++Channel.SendDepth;
	for (int32 Index = 0; Index < SubscriberCount; ++Index)
	{
		FSubscriber& Subscriber = *Channel.Subscribers[Index];
		if (Serial > Subscriber.LastSerial)
		{
			continue;
		}

		// ExecuteIfBound prüft die schwache Referenz und liefert false, wenn das Objekt zerstört ist.
		if (!Subscriber.Delegate.ExecuteIfBound(Tag, Payload))
		{
			Subscriber.LastSerial = 0;
			Channel.bHasStaleSubscribers = true;
		}
	}
	--Channel.SendDepth;

	RemoveStaleSubscribers(Channel);
}

FSLEventHandle USLEventBus::Subscribe(FGameplayTag Tag, FSLEventDelegate Delegate)
{
	FSLEventHandle Handle;
	if (!ensureMsgf(IsInGameThread(), TEXT("Anmelden ist nur im Game Thread erlaubt: %s"), *Tag.ToString())
		|| !ensureMsgf(Tag.IsValid(), TEXT("Anmeldung ohne gueltigen Tag"))
		|| !ensureMsgf(Delegate.GetUObject() != nullptr, TEXT("Empfaenger von %s ist nicht an ein UObject gebunden"), *Tag.ToString()))
	{
		return Handle;
	}

	TUniquePtr<FChannel>& Channel = Channels.FindOrAdd(Tag);
	if (!Channel.IsValid())
	{
		Channel = MakeUnique<FChannel>();
	}

	Handle.Tag = Tag;
	Handle.Id = ++LastHandleId;

	TUniquePtr<FSubscriber> Subscriber = MakeUnique<FSubscriber>();
	Subscriber->Delegate = MoveTemp(Delegate);
	Subscriber->Id = Handle.Id;
	Channel->Subscribers.Add(MoveTemp(Subscriber));
	return Handle;
}

void USLEventBus::Unsubscribe(FSLEventHandle& Handle)
{
	if (!Handle.IsValid() || !ensureMsgf(IsInGameThread(), TEXT("Abmelden ist nur im Game Thread erlaubt: %s"), *Handle.Tag.ToString()))
	{
		return;
	}

	// Kopie, weil die Kennung im Delegate liegen kann, der gleich gelöscht wird.
	const FSLEventHandle Removed = Handle;
	Handle.Reset();

	const TUniquePtr<FChannel>* const FoundChannel = Channels.Find(Removed.Tag);
	if (FoundChannel == nullptr)
	{
		return;
	}

	FChannel& Channel = **FoundChannel;
	for (const TUniquePtr<FSubscriber>& Subscriber : Channel.Subscribers)
	{
		if (Subscriber->Id == Removed.Id)
		{
			// Laufende Ereignisse gehen noch durch, spätere nicht mehr.
			Subscriber->LastSerial = FMath::Min(Subscriber->LastSerial, EventSerial);
			Channel.bHasStaleSubscribers = true;
			break;
		}
	}

	RemoveStaleSubscribers(Channel);
}

int32 USLEventBus::GetSubscriberCount(FGameplayTag Tag) const
{
	const TUniquePtr<FChannel>* const Channel = Channels.Find(Tag);
	return Channel ? (*Channel)->Subscribers.Num() : 0;
}

void USLEventBus::RemoveStaleSubscribers(FChannel& Channel)
{
	if (Channel.SendDepth > 0 || !Channel.bHasStaleSubscribers)
	{
		return;
	}

	Channel.bHasStaleSubscribers = false;
	Channel.Subscribers.RemoveAll([](const TUniquePtr<FSubscriber>& Subscriber)
	{
		return Subscriber->LastSerial != MAX_uint64;
	});
}
