// Ereignisbus: Module melden, was passiert ist, ohne die Empfänger zu kennen (Master 4.3).
// Modul 005 ergänzt Warteschlange, Prioritäten, Filter und Protokoll.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SLEventHandle.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/UniquePtr.h"

#include "SLEventBus.generated.h"

DECLARE_DELEGATE_TwoParams(FSLEventDelegate, FGameplayTag /*Tag*/, const FInstancedStruct& /*Payload*/);

/**
 * Verteilt Ereignisse sofort und im Game Thread, in der Reihenfolge der Anmeldung.
 * Empfänger gelten nur für genau diesen Tag, nicht für Unter-Tags.
 *
 * An- und Abmelden ist auch während des Sendens erlaubt und wirkt ab dem nächsten Ereignis.
 * Zerstörte Empfänger werden übersprungen und entfernt.
 */
UCLASS()
class SLCORE_API USLEventBus final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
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
	 * Meldet einen Empfänger an. Der Delegate muss an ein UObject gebunden sein (CreateUObject,
	 * CreateWeakLambda), denn der Bus hält Empfänger nur als schwache Referenz.
	 */
	FSLEventHandle Subscribe(FGameplayTag Tag, FSLEventDelegate Delegate);

	/** Meldet ab und setzt die Kennung zurück. Ungültige Kennungen sind erlaubt. */
	void Unsubscribe(FSLEventHandle& Handle);

	/** Zahl der Einträge zu einem Tag, für Tests und Debug-Anzeigen. */
	int32 GetSubscriberCount(FGameplayTag Tag) const;

private:
	struct FSubscriber
	{
		FSLEventDelegate Delegate;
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

	static void RemoveStaleSubscribers(FChannel& Channel);

	/** Eigene Zeiger, damit ein Kanal beim Anmelden anderer Tags nicht im Speicher wandert. */
	TMap<FGameplayTag, TUniquePtr<FChannel>> Channels;

	/** Fortlaufende Nummer des letzten Ereignisses. */
	uint64 EventSerial = 0;
	uint64 LastHandleId = 0;
};
