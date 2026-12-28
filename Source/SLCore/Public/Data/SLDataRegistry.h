// Zugriff auf alle Definitionen über ihre ID.

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDataHandle.h"
#include "Data/SLDefinition.h"
#include "Data/SLDefinitionIndex.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/SoftObjectPtr.h"

#include "SLDataRegistry.generated.h"

class USLIdRedirects;
struct FStreamableHandle;

/** bAllLoaded ist false, wenn mindestens eine ID unbekannt oder ihr Asset nicht ladbar war. */
DECLARE_DELEGATE_OneParam(FSLDataLoaded, bool /*bAllLoaded*/);

/**
 * Ablauf: LoadAsync mit den IDs, im Rückruf Find, am Ende Release.
 * Nur Game Thread. Alte IDs aus DA_IdRedirects funktionieren überall.
 */
UCLASS(Config = Game)
class SLCORE_API USLDataRegistry final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** nullptr, wenn der Kontext zu keinem laufenden Spiel gehört. */
	static USLDataRegistry* Get(const UObject* WorldContext);

	/** Tabelle aus DefaultGame.ini. nullptr mit Warnung, wenn das Asset fehlt. */
	static const USLIdRedirects* LoadRedirects();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Geladene Definition. nullptr mit Warnung, wenn sie unbekannt, nicht geladen oder von anderer Klasse ist. */
	template <typename DefinitionType>
	const DefinitionType* Find(FName Id) const
	{
		const USLDefinition* const Definition = FindDefinition(Id);
		const DefinitionType* const Typed = Cast<DefinitionType>(Definition);
		if (Definition != nullptr && Typed == nullptr)
		{
			ReportOnce(Id, TEXT("hat eine andere Klasse als erwartet"));
		}
		return Typed;
	}

	/**
	 * Lädt eine einzelne Definition sofort und hält dafür das Spiel an. Nur beim Laden eines Spielstands und in Werkzeugen benutzen.
	 * Niemand hält sie danach fest. nullptr mit Warnung bei unbekannter ID.
	 */
	const USLDefinition* LoadNow(FName Id) const;

	/** OnLoaded kommt genau einmal, bei leerer Liste oder schon geladenen Assets eventuell noch vor der Rückkehr. */
	FSLDataHandle LoadAsync(TConstArrayView<FName> Ids, FSLDataLoaded OnLoaded = FSLDataLoaded());

	/** Gibt die Definitionen frei, wenn sie sonst niemand mehr hält. Bricht eine laufende Anfrage ohne Rückruf ab. */
	void Release(FSLDataHandle& Handle);

	/** true für aktuelle und umbenannte IDs, auch wenn das Asset nicht geladen ist. */
	bool Contains(FName Id) const { return !Index.Resolve(Id).IsNone(); }

	bool IsLoaded(FName Id) const { return Loaded.Contains(Index.Resolve(Id)); }

	/** Aktuelle ID, NAME_None bei unbekannter ID. */
	FName Resolve(FName Id) const { return Index.Resolve(Id); }

	/** Alle IDs einer Klasse, z. B. für Listen in der Oberfläche. */
	TArray<FName> GetIds(const UClass& DefinitionClass) const;

	/** Für Definitionen, die der Asset Manager nicht findet, z. B. in Tests. */
	bool AddDefinition(const FPrimaryAssetId& AssetId, const FSoftObjectPath& Path) { return Index.Add(AssetId, Path); }

private:
	struct FRequest
	{
		TSet<FName> Ids;
		FSLDataLoaded OnLoaded;
		TSharedPtr<FStreamableHandle> Streamable;
		bool bAllKnown = true;
		bool bFinished = false;
	};

	void BuildIndex();
	const USLDefinition* FindDefinition(FName Id) const;
	void FinishRequest(uint64 RequestId);

	/** Je ID nur eine Warnung, damit ein fehlendes Asset das Log nicht flutet. */
	void ReportOnce(FName Id, const TCHAR* Problem) const;

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLIdRedirects> RedirectsAsset;

	/** Schützt die Definitionen vor der Speicherbereinigung. */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<const USLDefinition>> Loaded;

	FSLDefinitionIndex Index;
	TMap<uint64, FRequest> Requests;

	/** Wie viele Anfragen eine Definition halten. */
	TMap<FName, int32> UseCounts;

	mutable TSet<FName> ReportedIds;
	uint64 LastRequestId = 0;
};
