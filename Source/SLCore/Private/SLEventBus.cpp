#include "SLEventBus.h"

#include "Async/Async.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Events/SLEventPayload.h"
#include "Events/SLEventPolicy.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLCoreCsv.h"
#include "SLGameInstanceLookup.h"
#include "SLLog.h"
#include "UObject/UnrealType.h"

#if WITH_SL_DEBUG

namespace
{
	/** So lange steht eine Zeile der Live-Liste auf dem Bildschirm. */
	constexpr float ShowSec = 6.0f;

	TAutoConsoleVariable<int32> CVarShowEvents(
		TEXT("sl.Events.Show"), 0,
		TEXT("1 zeigt jedes Ereignis live auf dem Bildschirm, 0 schaltet die Liste aus"));
}

#endif

void USLEventBus::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadPolicy();
	// Der Ticker läuft am Ende jedes Bildes. So kommt noch im selben Bild an, was die Spiellogik darin eingereiht hat.
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &USLEventBus::HandleTicker));
}

void USLEventBus::Deinitialize()
{
	FTSTicker::RemoveTicker(Ticker);
	Queue.Reset();
	Log.Reset(0);
	Channels.Reset();
	Super::Deinitialize();
}

void USLEventBus::LoadPolicy()
{
	const USLEventPolicy* Loaded = nullptr;
	if (!PolicyAsset.IsNull() && FPackageName::DoesPackageExist(PolicyAsset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: winziges Asset, wird einmal beim Start gebraucht.
		Loaded = PolicyAsset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLCore, Display, TEXT("DA_EventPolicy fehlt, es gelten die Regeln aus dem Code. Abhilfe: Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		USLEventPolicy* const Fallback = NewObject<USLEventPolicy>(this);
		Fallback->Rules = USLEventPolicy::GetDefaultRules();
		Loaded = Fallback;
	}
	UsePolicy(*Loaded);
}

void USLEventBus::UsePolicy(const USLEventPolicy& NewPolicy)
{
	check(IsInGameThread());
	Policy = &NewPolicy;
	Queue.Reset();
	Queue.SetPolicy(NewPolicy);
	MaxChainCount = NewPolicy.MaxChainCount;
#if !WITH_SL_DEBUG
	Log.Reset(0);
#else
	Log.Reset(NewPolicy.LogEntryCount);
#endif
}

bool USLEventBus::HandleTicker(float DeltaSec)
{
	DispatchQueued();
	return true;
}

void USLEventBus::DispatchQueued()
{
	DispatchQueued(FPlatformTime::Seconds());
}

void USLEventBus::DispatchQueued(double NowSec)
{
	if (!ensureMsgf(IsInGameThread(), TEXT("Verteilen ist nur im Game Thread erlaubt")) || Queue.GetWaitingCount() == 0)
	{
		return;
	}
	SL_TIMING_SCOPE(SLCore, EventQueue, Gameplay);
	Queue.Pump(NowSec, [this](FSLEventEnvelope& Event) { Send(Event); });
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

	const int32 NextIndex = ChainIndex + 1;
	if (!CheckChain(Tag, NextIndex))
	{
		return;
	}
	const TGuardValue<int32> Guard(ChainIndex, NextIndex);
	if (Log.IsEnabled())
	{
		FSLEventEnvelope& Entry = Log.AddSlot();
		Entry.Tag = Tag;
		Entry.Payload = Payload;
		Entry.Priority = ESLEventPriority::Immediate;
		Entry.SentSec = FPlatformTime::Seconds();
		Entry.ChainIndex = NextIndex;
		FinishRecord(Entry, true);
	}
	CallSubscribers(Tag, Payload, {});
}

void USLEventBus::BroadcastQueued(FGameplayTag Tag, FInstancedStruct Payload, const TOptional<FVector>& Location)
{
	if (!ensureMsgf(Tag.IsValid(), TEXT("Ereignis ohne gueltigen Tag")))
	{
		return;
	}
	FSLEventEnvelope Event;
	Event.Tag = Tag;
	Event.Payload = MoveTemp(Payload);
	Event.Location = Location;
	Event.SentSec = FPlatformTime::Seconds();
	if (IsInGameThread())
	{
		Event.ChainIndex = ChainIndex + 1;
		if (!CheckChain(Tag, Event.ChainIndex))
		{
			return;
		}
	}
	Event.WatchObjects();
	Queue.Push(MoveTemp(Event));
}

void USLEventBus::Send(const FSLEventEnvelope& Event)
{
	const TGuardValue<int32> Guard(ChainIndex, Event.ChainIndex);
	if (Log.IsEnabled())
	{
		FSLEventEnvelope& Entry = Log.AddSlot();
		Entry = Event;
		FinishRecord(Entry, false);
	}
	CallSubscribers(Event.Tag, Event.Payload, Event.Location);
}

bool USLEventBus::CheckChain(FGameplayTag Tag, int32 InChainIndex) const
{
	if (InChainIndex <= MaxChainCount)
	{
		return true;
	}
	UE_LOG(LogSLCore, Error, TEXT("%s verworfen: Mehr als %d Ereignisse haben einander ausgeloest. Vermutlich sendet ein Empfaenger das Ereignis, auf das er wartet"),
		*Tag.ToString(), MaxChainCount);
	return false;
}

void USLEventBus::FinishRecord(FSLEventEnvelope& Entry, bool bWatchObjects)
{
	if (Entry.Payload.IsValid())
	{
		const FPayloadInfo& Info = GetPayloadInfo(*Entry.Payload.GetScriptStruct());
		if (bWatchObjects && Info.bHasObjects)
		{
			Entry.WatchObjects();
		}
		if (!Entry.Location.IsSet())
		{
			Entry.Location = ReadLocation(Info, Entry.Payload);
		}
	}
#if WITH_SL_DEBUG
	if (CVarShowEvents.GetValueOnGameThread() != 0 && GEngine != nullptr)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, ShowSec, FColor::Cyan, Entry.Tag.ToString() + TEXT("  ") + FSLEventLog::GetPayloadText(Entry));
	}
#endif
}

TOptional<FVector> USLEventBus::FindLocation(const FInstancedStruct& Payload)
{
	const UScriptStruct* const Struct = Payload.GetScriptStruct();
	return Struct != nullptr ? ReadLocation(GetPayloadInfo(*Struct), Payload) : TOptional<FVector>();
}

TOptional<FVector> USLEventBus::ReadLocation(const FPayloadInfo& Info, const FInstancedStruct& Payload)
{
	return Info.LocationOffset != INDEX_NONE ? TOptional<FVector>(*reinterpret_cast<const FVector*>(Payload.GetMemory() + Info.LocationOffset)) : TOptional<FVector>();
}

const USLEventBus::FPayloadInfo& USLEventBus::GetPayloadInfo(const UScriptStruct& Struct)
{
	if (const FPayloadInfo* const Known = PayloadInfos.Find(&Struct))
	{
		return *Known;
	}
	FPayloadInfo Info;
	if (const FStructProperty* const Field = SLEventPayload::FindLocationField(Struct))
	{
		Info.LocationOffset = Field->GetOffset_ForInternal();
	}
	Info.bHasObjects = Struct.RefLink != nullptr;
	return PayloadInfos.Add(&Struct, Info);
}

void USLEventBus::CallSubscribers(FGameplayTag Tag, const FInstancedStruct& Payload, const TOptional<FVector>& Location)
{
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
	TOptional<FVector> Place = Location;
	bool bPlaceKnown = Place.IsSet();

	++Channel.SendDepth;
	for (int32 Index = 0; Index < SubscriberCount; ++Index)
	{
		FSubscriber& Subscriber = *Channel.Subscribers[Index];
		if (Serial > Subscriber.LastSerial)
		{
			continue;
		}
		if (Subscriber.Filter.IsSet())
		{
			if (!bPlaceKnown)
			{
				Place = FindLocation(Payload);
				bPlaceKnown = true;
			}
			if (Place.IsSet() && !Subscriber.Filter->Accepts(*Place))
			{
				continue;
			}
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

FSLEventHandle USLEventBus::SubscribeFiltered(FGameplayTag Tag, const FSLEventFilter& Filter, FSLEventDelegate Delegate)
{
	const FSLEventHandle Handle = Subscribe(Tag, MoveTemp(Delegate));
	if (Handle.IsValid())
	{
		Channels.FindChecked(Tag)->Subscribers.Last()->Filter = Filter;
	}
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
