// Ereignisbus: Module melden, was passiert ist, ohne die Empfänger zu kennen (Master 4.3).
// Modul 005 ergänzt Warteschlange, Prioritäten, Umkreisfilter und Protokoll.

#pragma once

#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "Events/SLEventFilter.h"
#include "Events/SLEventLog.h"
#include "Events/SLEventQueue.h"
#include "GameplayTagContainer.h"
#include "Misc/Optional.h"
#include "SLEventHandle.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/UniquePtr.h"
#include "UObject/ObjectKey.h"
#include "UObject/SoftObjectPtr.h"

#include "SLEventBus.generated.h"

class USLEventPolicy;

DECLARE_DELEGATE_TwoParams(FSLEventDelegate, FGameplayTag /*Tag*/, const FInstancedStruct& /*Payload*/);

/**
 * Broadcast verteilt sofort und im Game Thread, in der Reihenfolge der Anmeldung.
 * BroadcastQueued darf aus jedem Thread kommen. Der Bus verteilt dann am Ende des Bildes, höchstens 0,15 ms lang.
 * Wann ein Ereignis drankommt und ob gleiche zusammengefasst werden, steht in DA_EventPolicy.
 *
 * Empfänger gelten nur für genau einen Tag, nicht für Unter-Tags, und werden immer im Game Thread gerufen.
 * Löst ein Ereignis das nächste aus, ist nach 8 Gliedern Schluss: Die Kette bricht mit einer Meldung im Log ab.
 *
 * An- und Abmelden ist auch während des Sendens erlaubt und wirkt ab dem nächsten Ereignis.
 * Zerstörte Empfänger werden übersprungen und entfernt.
 */
UCLASS(Config = Game)
class SLCORE_API USLEventBus final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Bus zum Kontext, z. B. einem Actor. Ohne laufendes Spiel nullptr. */
	static USLEventBus* Get(const UObject* WorldContext);

	/** Sendet an alle Empfänger. Aus Worker-Threads wird gemeldet und auf den Game Thread umgeleitet. */
	void Broadcast(FGameplayTag Tag, const FInstancedStruct& Payload);

	/** Wie Broadcast, verpackt den Struct selbst: Bus->BroadcastStruct(SLTags::Event_Save_Completed, Payload). */
	template <typename PayloadType>
	void BroadcastStruct(FGameplayTag Tag, const PayloadType& Payload)
	{
		Broadcast(Tag, FInstancedStruct::Make(Payload));
	}

	/**
	 * Reiht ein, statt sofort zu verteilen. Aus jedem Thread erlaubt und ohne Sperre. Worker müssen fertig sein, bevor das Spiel endet.
	 * Location ist nur nötig, wenn der Payload kein eigenes Feld Location hat und es Empfänger mit Umkreis gibt.
	 *
	 * Zeiger auf Objekte im Payload sind beim Zustellen nullptr, wenn das Objekt inzwischen zerstört ist.
	 */
	void BroadcastQueued(FGameplayTag Tag, FInstancedStruct Payload, const TOptional<FVector>& Location = {});

	/** Wie BroadcastQueued, verpackt den Struct selbst. */
	template <typename PayloadType>
	void BroadcastStructQueued(FGameplayTag Tag, const PayloadType& Payload, const TOptional<FVector>& Location = {})
	{
		BroadcastQueued(Tag, FInstancedStruct::Make(Payload), Location);
	}

	/** Verteilt Wartendes, bis das Zeitbudget verbraucht ist. Läuft von selbst einmal je Bild, in Tests von Hand. */
	void DispatchQueued();

	/** Mit eigener Uhrzeit, damit Tests nicht auf Sammelzeiten warten müssen. */
	void DispatchQueued(double NowSec);

	/**
	 * Meldet einen Empfänger an. Der Delegate muss an ein UObject gebunden sein (CreateUObject,
	 * CreateWeakLambda), denn der Bus hält Empfänger nur als schwache Referenz.
	 */
	FSLEventHandle Subscribe(FGameplayTag Tag, FSLEventDelegate Delegate);

	/** Wie Subscribe, aber nur für Ereignisse im Umkreis. Ereignisse ohne Ort kommen immer an. */
	FSLEventHandle SubscribeFiltered(FGameplayTag Tag, const FSLEventFilter& Filter, FSLEventDelegate Delegate);

	/** Meldet ab und setzt die Kennung zurück. Ungültige Kennungen sind erlaubt. */
	void Unsubscribe(FSLEventHandle& Handle);

	/** Zahl der Einträge zu einem Tag, für Tests und Debug-Anzeigen. */
	int32 GetSubscriberCount(FGameplayTag Tag) const;

	/** Tauscht die Regeln aus und leert Warteschlangen und Protokoll. Nur, solange kein anderer Thread sendet, z. B. in Tests. */
	void UsePolicy(const USLEventPolicy& NewPolicy);

	const USLEventPolicy& GetPolicy() const { return *Policy; }
	const FSLEventQueue& GetQueue() const { return Queue; }
	FSLEventLog& GetLog() { return Log; }

private:
	struct FSubscriber
	{
		FSLEventDelegate Delegate;
		TOptional<FSLEventFilter> Filter;
		uint64 Id = 0;

		/** Letztes Ereignis, das der Empfänger noch bekommt. Begrenzt heißt: abgemeldet. */
		uint64 LastSerial = MAX_uint64;
	};

	struct FChannel
	{
		/** Eigene Zeiger, damit Einträge beim Anmelden während des Sendens nicht im Speicher wandern. */
		TArray<TUniquePtr<FSubscriber>> Subscribers;

		/** Größer 0, solange dieser Kanal sendet. Dann darf nichts aus der Liste entfernt werden. */
		int32 SendDepth = 0;
		bool bHasStaleSubscribers = false;
	};

	struct FPayloadInfo
	{
		/** Abstand des Feldes Location vom Anfang des Structs, INDEX_NONE ohne Feld. */
		int32 LocationOffset = INDEX_NONE;
		bool bHasObjects = false;
	};

	static void RemoveStaleSubscribers(FChannel& Channel);

	void LoadPolicy();
	bool HandleTicker(float DeltaSec);

	/** false mit Meldung, wenn die Kette von Ereignissen zu lang ist. */
	bool CheckChain(FGameplayTag Tag, int32 InChainIndex) const;

	/** Schreibt ins Protokoll und ruft alle Empfänger. */
	void Send(const FSLEventEnvelope& Event);
	void CallSubscribers(FGameplayTag Tag, const FInstancedStruct& Payload, const TOptional<FVector>& Location);

	/** Ergänzt einen Protokolleintrag um den Ort und zeigt ihn bei sl.Events.Show an. bWatchObjects: Zeiger im Payload sind noch nicht beobachtet. */
	void FinishRecord(FSLEventEnvelope& Entry, bool bWatchObjects);

	/** Feld Location des Payloads. Nicht gesetzt, wenn es keins gibt. */
	TOptional<FVector> FindLocation(const FInstancedStruct& Payload);

	static TOptional<FVector> ReadLocation(const FPayloadInfo& Info, const FInstancedStruct& Payload);
	const FPayloadInfo& GetPayloadInfo(const UScriptStruct& Struct);

	/** Aus DefaultGame.ini. Fehlt das Asset, gelten die Regeln aus dem Code. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLEventPolicy> PolicyAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLEventPolicy> Policy;

	FSLEventQueue Queue;
	FSLEventLog Log;
	FTSTicker::FDelegateHandle Ticker;

	/** Gemerkt je Struct, denn die Suche über die Reflexion ist zu langsam für jedes Ereignis. */
	TMap<TObjectKey<UScriptStruct>, FPayloadInfo> PayloadInfos;

	/** Das wievielte Glied einer Kette gerade zugestellt wird, 0 außerhalb. */
	int32 ChainIndex = 0;
	int32 MaxChainCount = 8;

	/** Eigene Zeiger, damit ein Kanal beim Anmelden anderer Tags nicht im Speicher wandert. */
	TMap<FGameplayTag, TUniquePtr<FChannel>> Channels;

	/** Fortlaufende Nummer des letzten Ereignisses. */
	uint64 EventSerial = 0;
	uint64 LastHandleId = 0;
};
