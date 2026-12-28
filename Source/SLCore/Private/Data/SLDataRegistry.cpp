#include "Data/SLDataRegistry.h"

#include "Data/SLAssetManager.h"
#include "Data/SLIdRedirects.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLCoreCsv.h"
#include "SLGameInstanceLookup.h"
#include "SLLog.h"

USLDataRegistry* USLDataRegistry::Get(const UObject* WorldContext)
{
	const UGameInstance* const GameInstance = SLCore::FindGameInstance(WorldContext);
	return GameInstance ? GameInstance->GetSubsystem<USLDataRegistry>() : nullptr;
}

const USLIdRedirects* USLDataRegistry::LoadRedirects()
{
	const TSoftObjectPtr<USLIdRedirects>& Asset = GetDefault<USLDataRegistry>()->RedirectsAsset;
	if (Asset.IsNull() || !FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		UE_LOG(LogSLCore, Warning, TEXT("DA_IdRedirects fehlt (%s), umbenannte IDs werden nicht gefunden"), *Asset.ToString());
		return nullptr;
	}
	// Synchron ist hier richtig: kleine Tabelle, wird vor der ersten Abfrage gebraucht.
	return Asset.LoadSynchronous();
}

void USLDataRegistry::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (const USLIdRedirects* const Redirects = LoadRedirects())
	{
		Index.SetRedirects(Redirects->Redirects);
	}
	// Im Spiel ist die Suche hier fertig. Im Editor kann sie noch laufen, dann kommt der Aufruf später.
	UAssetManager::CallOrRegister_OnCompletedInitialScan(FSimpleMulticastDelegate::FDelegate::CreateUObject(this, &USLDataRegistry::BuildIndex));
}

void USLDataRegistry::Deinitialize()
{
	for (TPair<uint64, FRequest>& Request : Requests)
	{
		if (Request.Value.Streamable.IsValid())
		{
			Request.Value.Streamable->CancelHandle();
		}
	}
	Requests.Empty();
	UseCounts.Empty();
	Loaded.Empty();
	Super::Deinitialize();
}

void USLDataRegistry::BuildIndex()
{
	SL_TIMING_SCOPE(SLCore, DataIndex, Streaming);

	const USLAssetManager* const Manager = USLAssetManager::GetActive();
	if (!ensureMsgf(Manager != nullptr, TEXT("USLAssetManager ist nicht aktiv, siehe AssetManagerClassName in Config/DefaultEngine.ini")))
	{
		return;
	}

	const double StartTime = FPlatformTime::Seconds();
	Index.Reset();
	Manager->VisitDefinitions([this](const FPrimaryAssetId& AssetId, const FSoftObjectPath& Path)
	{
		Index.Add(AssetId, Path);
	});
	UE_LOG(LogSLCore, Log, TEXT("%d Definitionen in %.1f ms indexiert"), Index.Num(), (FPlatformTime::Seconds() - StartTime) * 1000.0);
}

const USLDefinition* USLDataRegistry::FindDefinition(FName Id) const
{
	if (const TObjectPtr<const USLDefinition>* const Found = Loaded.Find(Id))
	{
		return *Found;
	}

	const FName CurrentId = Index.Resolve(Id);
	if (const TObjectPtr<const USLDefinition>* const Found = Loaded.Find(CurrentId))
	{
		return *Found;
	}
	ReportOnce(Id, CurrentId.IsNone() ? TEXT("ist unbekannt") : TEXT("ist nicht geladen"));
	return nullptr;
}

const USLDefinition* USLDataRegistry::LoadNow(FName Id) const
{
	const FSLDefinitionIndex::FEntry* const Entry = Index.Find(Index.Resolve(Id));
	const USLDefinition* const Definition = Entry != nullptr ? Cast<USLDefinition>(Entry->Path.TryLoad()) : nullptr;
	if (Definition == nullptr)
	{
		ReportOnce(Id, Entry != nullptr ? TEXT("ist nicht ladbar") : TEXT("ist unbekannt"));
	}
	return Definition;
}

FSLDataHandle USLDataRegistry::LoadAsync(TConstArrayView<FName> Ids, FSLDataLoaded OnLoaded)
{
	FSLDataHandle Handle;
	Handle.Id = ++LastRequestId;

	TArray<FSoftObjectPath> Paths;
	FRequest& Request = Requests.Add(Handle.Id);
	Request.OnLoaded = MoveTemp(OnLoaded);
	for (const FName Id : Ids)
	{
		const FName CurrentId = Index.Resolve(Id);
		const FSLDefinitionIndex::FEntry* const Entry = Index.Find(CurrentId);
		if (Entry == nullptr)
		{
			ReportOnce(Id, TEXT("ist unbekannt"));
			Request.bAllKnown = false;
			continue;
		}

		bool bAlreadyRequested = false;
		Request.Ids.Add(CurrentId, &bAlreadyRequested);
		if (!bAlreadyRequested)
		{
			++UseCounts.FindOrAdd(CurrentId);
			Paths.Add(Entry->Path);
		}
	}

	TSharedPtr<FStreamableHandle> Streamable;
	if (!Paths.IsEmpty())
	{
		Streamable = UAssetManager::GetStreamableManager().RequestAsyncLoad(
			MoveTemp(Paths), FStreamableDelegate::CreateUObject(this, &USLDataRegistry::FinishRequest, Handle.Id));
	}
	if (!Streamable.IsValid())
	{
		// Nichts zu laden oder nicht gestartet: Der Rückruf kommt trotzdem.
		FinishRequest(Handle.Id);
	}
	else if (FRequest* const Pending = Requests.Find(Handle.Id))
	{
		// Neu suchen, denn der Rückruf kann schon gelaufen sein und Requests verändert haben.
		Pending->Streamable = MoveTemp(Streamable);
	}
	return Handle;
}

void USLDataRegistry::FinishRequest(uint64 RequestId)
{
	FRequest* const Request = Requests.Find(RequestId);
	if (Request == nullptr || Request->bFinished)
	{
		return;
	}
	Request->bFinished = true;

	bool bAllLoaded = Request->bAllKnown;
	for (const FName Id : Request->Ids)
	{
		const FSLDefinitionIndex::FEntry* const Entry = Index.Find(Id);
		const USLDefinition* const Definition = Entry != nullptr ? Cast<USLDefinition>(Entry->Path.ResolveObject()) : nullptr;
		if (Definition == nullptr)
		{
			ReportOnce(Id, TEXT("ist nicht ladbar"));
			bAllLoaded = false;
			continue;
		}
		Loaded.Add(Id, Definition);
	}

	// Erst herauslösen: Der Rückruf darf Release und LoadAsync aufrufen.
	const FSLDataLoaded OnLoaded = MoveTemp(Request->OnLoaded);
	OnLoaded.ExecuteIfBound(bAllLoaded);
}

void USLDataRegistry::Release(FSLDataHandle& Handle)
{
	FRequest Request;
	if (Requests.RemoveAndCopyValue(Handle.Id, Request))
	{
		if (Request.Streamable.IsValid())
		{
			// Ist das Laden schon fertig, gibt CancelHandle nur frei.
			Request.Streamable->CancelHandle();
		}
		for (const FName Id : Request.Ids)
		{
			int32& UseCount = UseCounts.FindChecked(Id);
			if (--UseCount == 0)
			{
				UseCounts.Remove(Id);
				Loaded.Remove(Id);
			}
		}
	}
	Handle = FSLDataHandle();
}

TArray<FName> USLDataRegistry::GetIds(const UClass& DefinitionClass) const
{
	return Index.GetIds(FPrimaryAssetType(DefinitionClass.GetFName()));
}

void USLDataRegistry::ReportOnce(FName Id, const TCHAR* Problem) const
{
	bool bAlreadyReported = false;
	ReportedIds.Add(Id, &bAlreadyReported);
	if (!bAlreadyReported)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Definition %s %s"), *Id.ToString(), Problem);
	}
}
