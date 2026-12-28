#include "Save/SLSaveSubsystem.h"

#include "Algo/Reverse.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/SLSaveable.h"
#include "Interfaces/SLStreaming.h"
#include "Interfaces/SLWorldClock.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "Save/SLSaveArchive.h"
#include "Save/SLSaveMigration.h"
#include "Save/SLSavePreview.h"
#include "Save/SLSaveSettings.h"
#include "SLCoreCsv.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLGameInstanceLookup.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLServices.h"
#include "TimerManager.h"

namespace
{
	/** Länger wartet kein Spielstand auf sein Vorschaubild. */
	constexpr double PreviewTimeoutSec = 0.5;

	/** Länger darf das Öffnen der Karte beim Laden nicht dauern. */
	constexpr double TravelTimeoutSec = 60.0;

	const TCHAR* GetResultText(ESLSaveResult Result)
	{
		switch (Result)
		{
		case ESLSaveResult::Ok: return TEXT("in Ordnung");
		case ESLSaveResult::Restored: return TEXT("aus einer Sicherung geladen");
		case ESLSaveResult::Busy: return TEXT("es laeuft schon ein Vorgang");
		case ESLSaveResult::Locked: return TEXT("gerade gesperrt");
		case ESLSaveResult::NotFound: return TEXT("Platz leer oder unbekannt");
		case ESLSaveResult::Damaged: return TEXT("Datei und Sicherungen defekt");
		case ESLSaveResult::TooOld: return TEXT("Fassung zu alt");
		case ESLSaveResult::TooNew: return TEXT("Fassung zu neu");
		case ESLSaveResult::BadBlock: return TEXT("ein Block ist nicht speicherbar");
		case ESLSaveResult::TooLarge: return TEXT("Datei zu gross");
		case ESLSaveResult::DiskFull: return TEXT("Datentraeger voll");
		case ESLSaveResult::WriteFailed: return TEXT("Schreiben fehlgeschlagen");
		}
		return TEXT("unbekannt");
	}
}

USLSaveSubsystem* USLSaveSubsystem::Get(const UObject* WorldContext)
{
	const UGameInstance* const GameInstance = SLCore::FindGameInstance(WorldContext);
	return GameInstance ? GameInstance->GetSubsystem<USLSaveSubsystem>() : nullptr;
}

void USLSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	USLEventBus* const Bus = Cast<USLEventBus>(Collection.InitializeDependency(USLEventBus::StaticClass()));

	LoadSettings();
	Migration = NewObject<USLSaveMigration>(this);
	Migration->AddProjectSteps();
	UseFolder(FSLSaveStore::GetDefaultFolder());

	if (Bus != nullptr)
	{
		MissionHandle = Bus->Subscribe(SLTags::Event_Mission_StateChanged, FSLEventDelegate::CreateUObject(this, &USLSaveSubsystem::HandleMission));
	}
	ScheduleAutoSave(Settings->AutoSaveIntervalSec);
}

void USLSaveSubsystem::Deinitialize()
{
	FTSTicker::RemoveTicker(Ticker);
	GetGameInstance()->GetTimerManager().ClearTimer(AutoTimer);
	if (USLEventBus* const Bus = GetGameInstance()->GetSubsystem<USLEventBus>())
	{
		Bus->Unsubscribe(MissionHandle);
	}
	if (Stage == EStage::Collect)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Spielende vor dem Schreiben, der alte Spielstand %s bleibt"), *CurrentSlot.GetFileStem());
	}
	// Beide Aufträge benutzen die Migration oder den Ordner. Beim Beenden darf das kurz dauern.
	if (WriteTask.IsValid())
	{
		WriteTask.Wait();
	}
	if (ReadTask.IsValid())
	{
		ReadTask.Wait();
	}
	Stage = EStage::Idle;
	Preview.Reset();
	Entries.Reset();
	Locks.Reset();
	Super::Deinitialize();
}

void USLSaveSubsystem::LoadSettings()
{
	const USLSaveSettings* Loaded = nullptr;
	if (!SettingsAsset.IsNull() && FPackageName::DoesPackageExist(SettingsAsset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: winziges Asset, wird einmal beim Start gebraucht.
		Loaded = SettingsAsset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLCore, Warning, TEXT("DA_SaveSettings fehlt (%s), es gelten die Standardwerte. Tools/CreateAssets.ps1 legt es an"), *SettingsAsset.ToString());
		Loaded = GetDefault<USLSaveSettings>();
	}
	Settings = Loaded;
}

void USLSaveSubsystem::UseFolder(const FString& Folder)
{
	if (ensureMsgf(!IsBusy(), TEXT("Der Ordner laesst sich nicht waehrend eines Vorgangs wechseln")))
	{
		Store = MakeShared<const FSLSaveStore>(Folder, Settings->BackupCount, static_cast<int64>(Settings->MaxFileMB) * 1024 * 1024);
	}
}

bool USLSaveSubsystem::RegisterSaveable(UObject& Object, const FSLSaveableOptions& Options)
{
	ISLSaveable* const Saveable = Cast<ISLSaveable>(&Object);
	const FName SaveId = Saveable != nullptr ? Saveable->GetSaveId() : NAME_None;
	if (!ensureMsgf(!SaveId.IsNone(), TEXT("%s ist nicht ISLSaveable oder hat keinen SaveId"), *GetNameSafe(&Object)))
	{
		return false;
	}

	Entries.RemoveAll([](const FEntry& Entry) { return !Entry.Object.IsValid(); });
	FEntry* const Existing = Entries.FindByPredicate([SaveId](const FEntry& Entry) { return Entry.SaveId == SaveId; });
	if (!ensureMsgf(Existing == nullptr || Existing->Object.Get() == &Object, TEXT("SaveId %s gehoert schon %s, %s wird nicht gespeichert"),
		*SaveId.ToString(), *GetNameSafe(Existing != nullptr ? Existing->Object.Get() : nullptr), *Object.GetName()))
	{
		return false;
	}
	FEntry& Entry = Existing != nullptr ? *Existing : Entries.AddDefaulted_GetRef();
	Entry.Object = &Object;
	Entry.Saveable = Saveable;
	Entry.SaveId = SaveId;
	Entry.Options = Options;
	return true;
}

void USLSaveSubsystem::UnregisterSaveable(const UObject& Object)
{
	Entries.RemoveAll([&Object](const FEntry& Entry) { return Entry.Object.Get() == &Object; });
}

bool USLSaveSubsystem::IsSlotValid(const FSLSaveSlot& Slot, bool bAllowAny) const
{
	const int32 Count = Slot.Kind == ESLSaveKind::Auto ? Settings->AutoSlotCount : Settings->ManualSlotCount;
	const bool bAny = bAllowAny && Slot.Kind == ESLSaveKind::Auto && Slot.Index == FSLSaveSlot::AnyIndex;
	return bAny || (Slot.Index >= 1 && Slot.Index <= Count);
}

ESLSaveResult USLSaveSubsystem::SaveAsync(const FSLSaveSlot& Slot, FSLSaveFinished OnFinished)
{
	const ESLSaveResult Refusal = !IsSlotValid(Slot, /*bAllowAny*/ true) ? ESLSaveResult::NotFound : IsBusy() ? ESLSaveResult::Busy : IsLocked() ? ESLSaveResult::Locked : ESLSaveResult::Ok;
	if (Refusal != ESLSaveResult::Ok)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Speichern auf %s abgelehnt: %s"), *Slot.GetFileStem(), GetResultText(Refusal));
		ShowMessage(Refusal);
		return Refusal;
	}

	Begin(EStage::Collect, Slot, MoveTemp(OnFinished));
	bSaving = true;
	CollectResult = ESLSaveResult::Ok;
	Pending = GetSortedEntries();
	Algo::Reverse(Pending);

	Data = FSLSaveData();
	FillHeader(Data.Header);
	Preview = FSLSavePreview::Create(GetWorld());
	return ESLSaveResult::Ok;
}

ESLSaveResult USLSaveSubsystem::LoadAsync(const FSLSaveSlot& Slot, FSLSaveFinished OnFinished)
{
	const ESLSaveResult Refusal = !IsSlotValid(Slot, /*bAllowAny*/ false) ? ESLSaveResult::NotFound : IsBusy() ? ESLSaveResult::Busy : ESLSaveResult::Ok;
	if (Refusal != ESLSaveResult::Ok)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Laden von %s abgelehnt: %s"), *Slot.GetFileStem(), GetResultText(Refusal));
		ShowMessage(Refusal);
		return Refusal;
	}

	Begin(EStage::Read, Slot, MoveTemp(OnFinished));
	bSaving = false;
	// Migration lebt länger als der Auftrag, denn Deinitialize wartet auf ihn.
	ReadTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [KeptStore = Store, Slot, Steps = Migration.Get()]()
	{
		FLoaded Loaded;
		Loaded.Result = KeptStore->Read(Slot, Loaded.Data);
		if (Loaded.Result == ESLSaveResult::Ok || Loaded.Result == ESLSaveResult::Restored)
		{
			const ESLSaveResult Migrated = Steps->Run(Loaded.Data);
			Loaded.Result = Migrated == ESLSaveResult::Ok ? Loaded.Result : Migrated;
		}
		return Loaded;
	}, UE::Tasks::ETaskPriority::BackgroundNormal);
	return ESLSaveResult::Ok;
}

void USLSaveSubsystem::Begin(EStage FirstStage, const FSLSaveSlot& Slot, FSLSaveFinished&& OnFinished)
{
	Stage = FirstStage;
	CurrentSlot = Slot;
	CurrentFinished = MoveTemp(OnFinished);
	BeginSec = FPlatformTime::Seconds();
	StageStartSec = BeginSec;
	StepStartSec = BeginSec;
	LongestStepMs = 0.0;
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &USLSaveSubsystem::HandleTicker));
}

bool USLSaveSubsystem::HandleTicker(float DeltaTime)
{
	Step();
	return IsBusy();
}

void USLSaveSubsystem::Step()
{
	SL_TIMING_SCOPE(SLCore, Save, Gameplay);

	StepStartSec = FPlatformTime::Seconds();
	switch (Stage)
	{
	case EStage::Idle: return;
	case EStage::Collect: StepCollect(); break;
	case EStage::Write: StepWrite(); break;
	case EStage::Read: StepRead(); break;
	case EStage::Travel: StepTravel(); break;
	case EStage::Apply: StepApply(); break;
	case EStage::WaitWorld: StepWaitWorld(); break;
	}
	LongestStepMs = FMath::Max(LongestStepMs, (FPlatformTime::Seconds() - StepStartSec) * 1000.0);
}

void USLSaveSubsystem::StepCollect()
{
	const double StartSec = FPlatformTime::Seconds();
	const double BudgetSec = Settings->CollectBudgetMs / 1000.0;
	while (!Pending.IsEmpty() && FPlatformTime::Seconds() - StartSec < BudgetSec)
	{
		const FEntry Entry = Pending.Pop();
		if (Entry.Object.IsValid() && !WriteBlock(Entry, Data))
		{
			CollectResult = ESLSaveResult::BadBlock;
		}
	}
	if (!Pending.IsEmpty())
	{
		return;
	}
	if (CollectResult != ESLSaveResult::Ok)
	{
		Finish(CollectResult);
		return;
	}

	if (Preview.IsValid())
	{
		if (!Preview->Poll() && FPlatformTime::Seconds() - StageStartSec < PreviewTimeoutSec)
		{
			return;
		}
		Data.Header.Preview = Preview->TakePixels();
		Preview.Reset();
	}

	Stage = EStage::Write;
	WriteTask = UE::Tasks::Launch(UE_SOURCE_LOCATION, [KeptStore = Store, Slot = CurrentSlot, AutoSlotCount = Settings->AutoSlotCount, Content = MoveTemp(Data)]()
	{
		const bool bAny = Slot.Kind == ESLSaveKind::Auto && Slot.Index == FSLSaveSlot::AnyIndex;
		return KeptStore->Write(bAny ? KeptStore->FindOldestAuto(AutoSlotCount) : Slot, Content);
	}, UE::Tasks::ETaskPriority::BackgroundNormal);
	Data = FSLSaveData();
}

void USLSaveSubsystem::FillHeader(FSLSaveHeader& OutHeader) const
{
	const ISLWorldClock* const Clock = USLServices::Find<ISLWorldClock>(this);
	OutHeader.Version = Migration->GetCurrentVersion();
	OutHeader.Time = FDateTime::UtcNow();
	OutHeader.Map = GetMapName();
	OutHeader.GameDay = Clock->GetGameDay();
	OutHeader.GameHour = Clock->GetGameHour();
}

bool USLSaveSubsystem::WriteBlock(const FEntry& Entry, FSLSaveData& OutData) const
{
	const double StartSec = FPlatformTime::Seconds();
	FSLSaveBlock& Block = OutData.Blocks.AddDefaulted_GetRef();
	Block.SaveId = Entry.SaveId;
	Block.Version = Entry.Options.Version;
	FSLSaveWriter Writer(Block.Bytes, Entry.SaveId);
	Entry.Saveable->WriteSave(Writer);

	const double UsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
	if (UsedMs > Settings->CollectBudgetMs)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Block %s braucht %.2f ms zum Einsammeln, vorgesehen sind %.2f ms"), *Entry.SaveId.ToString(), UsedMs, Settings->CollectBudgetMs);
	}
	return !Writer.IsError();
}

void USLSaveSubsystem::StepWrite()
{
	if (WriteTask.IsCompleted())
	{
		const ESLSaveResult Result = WriteTask.GetResult();
		WriteTask = {};
		Finish(Result);
	}
}

void USLSaveSubsystem::StepRead()
{
	if (!ReadTask.IsCompleted())
	{
		return;
	}
	FLoaded Loaded = MoveTemp(ReadTask.GetResult());
	ReadTask = {};
	Data = MoveTemp(Loaded.Data);
	CollectResult = Loaded.Result;
	if (Loaded.Result != ESLSaveResult::Ok && Loaded.Result != ESLSaveResult::Restored)
	{
		Finish(Loaded.Result);
		return;
	}

	const FString& Map = Data.Header.Map;
	if (Map.IsEmpty() || Map == GetMapName())
	{
		Stage = EStage::Apply;
		StepApply();
		return;
	}
	if (!FPackageName::DoesPackageExist(Map))
	{
		UE_LOG(LogSLCore, Error, TEXT("Die Karte %s aus dem Spielstand gibt es nicht mehr"), *Map);
		Finish(ESLSaveResult::NotFound);
		return;
	}
	Stage = EStage::Travel;
	StageStartSec = FPlatformTime::Seconds();
	OldWorld = GetWorld();
	UGameplayStatics::OpenLevel(this, FName(*Map));
}

void USLSaveSubsystem::StepTravel()
{
	const UWorld* const World = GetWorld();
	if (World != nullptr && World != OldWorld.Get() && World->HasBegunPlay() && HasPlayer())
	{
		Stage = EStage::Apply;
		StepApply();
	}
	else if (FPlatformTime::Seconds() - StageStartSec > TravelTimeoutSec)
	{
		UE_LOG(LogSLCore, Error, TEXT("Die Karte %s hat sich nicht geoeffnet"), *Data.Header.Map);
		Finish(ESLSaveResult::NotFound);
	}
}

void USLSaveSubsystem::StepApply()
{
	ReadAllBlocks(Data);
	if (IsWorldReady())
	{
		Finish(CollectResult);
		return;
	}
	// Noch im selben Bild anhalten, sonst fällt die Figur durch den fehlenden Boden.
	bPausedByLoad = !UGameplayStatics::IsGamePaused(this) && UGameplayStatics::SetGamePaused(this, true);
	Stage = EStage::WaitWorld;
	StageStartSec = FPlatformTime::Seconds();
	OldWorld = GetWorld();
}

void USLSaveSubsystem::StepWaitWorld()
{
	const bool bSameWorld = GetWorld() == OldWorld.Get();
	const bool bTooLate = FPlatformTime::Seconds() - StageStartSec > Settings->MaxWorldWaitSec;
	if (bSameWorld && !bTooLate && !IsWorldReady())
	{
		return;
	}
	UE_CLOG(bTooLate, LogSLCore, Warning, TEXT("Die Umgebung der Figur ist nach %.0f s noch nicht ganz geladen"), Settings->MaxWorldWaitSec);
	if (bPausedByLoad && bSameWorld)
	{
		UGameplayStatics::SetGamePaused(this, false);
	}
	bPausedByLoad = false;
	Finish(CollectResult);
}

FSLSaveData USLSaveSubsystem::Capture()
{
	FSLSaveData Captured;
	FillHeader(Captured.Header);
	for (const FEntry& Entry : GetSortedEntries())
	{
		if (!WriteBlock(Entry, Captured))
		{
			Captured.Blocks.Pop();
		}
	}
	return Captured;
}

bool USLSaveSubsystem::Apply(const FSLSaveData& Captured)
{
	if (IsBusy() || Captured.Header.Map != GetMapName())
	{
		UE_LOG(LogSLCore, Warning, TEXT("Der Stand gehoert zu Karte %s oder es laeuft gerade ein Speichervorgang"), *Captured.Header.Map);
		return false;
	}
	ReadAllBlocks(Captured);
	return true;
}

void USLSaveSubsystem::ReadAllBlocks(const FSLSaveData& Source)
{
	// Alles in einem Bild. So sieht kein System eine Welt, die halb alt und halb neu ist.
	const TArray<FEntry> Sorted = GetSortedEntries();
	for (const FEntry& Entry : Sorted)
	{
		const FSLSaveBlock* const Block = Source.FindBlock(Entry.SaveId);
		if (Block == nullptr)
		{
			UE_LOG(LogSLCore, Display, TEXT("Der Spielstand kennt %s noch nicht, es bleibt wie es ist"), *Entry.SaveId.ToString());
		}
		else if (Entry.Object.IsValid())
		{
			ReadBlock(Entry, *Block);
		}
	}
	for (const FSLSaveBlock& Block : Source.Blocks)
	{
		if (!Sorted.ContainsByPredicate([&Block](const FEntry& Entry) { return Entry.SaveId == Block.SaveId; }))
		{
			UE_LOG(LogSLCore, Warning, TEXT("Block %s gehoert zu keinem Modul und wird uebersprungen"), *Block.SaveId.ToString());
		}
	}
}

void USLSaveSubsystem::ReadBlock(const FEntry& Entry, const FSLSaveBlock& Block) const
{
	if (Block.Version > Entry.Options.Version)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Block %s hat Fassung %d, bekannt ist nur %d. Er wird uebersprungen"), *Block.SaveId.ToString(), Block.Version, Entry.Options.Version);
		return;
	}
	FSLSaveReader Reader(Block.Bytes, Block.SaveId);
	Entry.Saveable->ReadSave(Reader, Block.Version);
	if (Reader.IsError() || Reader.Tell() != Reader.TotalSize())
	{
		UE_LOG(LogSLCore, Error, TEXT("Block %s: %lld von %lld Byte gelesen. WriteSave und ReadSave passen nicht zusammen"), *Block.SaveId.ToString(), Reader.Tell(), Reader.TotalSize());
	}
}

void USLSaveSubsystem::Finish(ESLSaveResult Result)
{
	const bool bOk = Result == ESLSaveResult::Ok || Result == ESLSaveResult::Restored;
	const double EndSec = FPlatformTime::Seconds();
	const double UsedSec = EndSec - BeginSec;
	LongestStepMs = FMath::Max(LongestStepMs, (EndSec - StepStartSec) * 1000.0);
	if (bOk)
	{
		UE_LOG(LogSLCore, Display, TEXT("%s %s: %s, %.2f s, laengster Halt %.2f ms"),
			bSaving ? TEXT("Speichern") : TEXT("Laden"), *CurrentSlot.GetFileStem(), GetResultText(Result), UsedSec, LongestStepMs);
	}
	else
	{
		UE_LOG(LogSLCore, Warning, TEXT("%s %s fehlgeschlagen: %s"), bSaving ? TEXT("Speichern") : TEXT("Laden"), *CurrentSlot.GetFileStem(), GetResultText(Result));
	}

	Stage = EStage::Idle;
	Data = FSLSaveData();
	Pending.Reset();
	Preview.Reset();
	if (bSaving)
	{
		if (bOk)
		{
			LastSaveSec = FPlatformTime::Seconds();
		}
		if (USLEventBus* const Bus = USLEventBus::Get(this))
		{
			FSLSavePayload Payload;
			Payload.bSuccess = bOk;
			Bus->BroadcastStruct(SLTags::Event_Save_Completed, Payload);
		}
	}
	ScheduleAutoSave(Settings->AutoSaveIntervalSec);
	if (Result != ESLSaveResult::Ok)
	{
		ShowMessage(Result);
	}

	// Zuletzt, denn der Empfänger darf gleich den nächsten Vorgang beginnen.
	const FSLSaveFinished Finished = MoveTemp(CurrentFinished);
	Finished.ExecuteIfBound(Result);
}

TArray<USLSaveSubsystem::FEntry> USLSaveSubsystem::GetSortedEntries()
{
	Entries.RemoveAll([](const FEntry& Entry) { return !Entry.Object.IsValid(); });
	TArray<FEntry> Rest = Entries;
	TArray<FEntry> Sorted;
	while (!Rest.IsEmpty())
	{
		// Der erste, der auf keinen anderen aus dem Rest wartet. So bleibt sonst die Reihenfolge der Anmeldung.
		int32 Next = Rest.IndexOfByPredicate([&Rest](const FEntry& Entry)
		{
			return !Rest.ContainsByPredicate([&Entry](const FEntry& Other) { return Other.SaveId != Entry.SaveId && Entry.Options.After.Contains(Other.SaveId); });
		});
		if (Next == INDEX_NONE)
		{
			UE_LOG(LogSLCore, Error, TEXT("%s wartet im Kreis auf andere Bloecke"), *Rest[0].SaveId.ToString());
			Next = 0;
		}
		Sorted.Add(Rest[Next]);
		Rest.RemoveAt(Next);
	}
	return Sorted;
}

FString USLSaveSubsystem::GetMapName() const
{
	const UWorld* const World = GetWorld();
	const FString Name = World != nullptr ? UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) : FString();
	return !Name.IsEmpty() && FPackageName::DoesPackageExist(Name) ? Name : FString();
}

bool USLSaveSubsystem::HasPlayer() const
{
	const UWorld* const World = GetWorld();
	const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	return Player != nullptr && Player->GetPawn() != nullptr;
}

bool USLSaveSubsystem::IsWorldReady() const
{
	if (!HasPlayer())
	{
		return true;
	}
	const FVector Location = GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation();
	ISLStreaming* const Streaming = USLServices::Find<ISLStreaming>(this);
	Streaming->RequestPreload(Location, Settings->WorldRadiusM * 100.0f);
	return Streaming->IsReady(Location);
}

void USLSaveSubsystem::AddLock(ESLSaveLock Reason, const UObject& Owner)
{
	const bool bKnown = Locks.ContainsByPredicate([Reason, &Owner](const FLock& Lock) { return Lock.Reason == Reason && Lock.Owner.Get() == &Owner; });
	if (!bKnown)
	{
		FLock& Lock = Locks.AddDefaulted_GetRef();
		Lock.Reason = Reason;
		Lock.Owner = &Owner;
		Lock.StartSec = FPlatformTime::Seconds();
	}
}

void USLSaveSubsystem::RemoveLock(ESLSaveLock Reason, const UObject& Owner)
{
	Locks.RemoveAll([Reason, &Owner](const FLock& Lock) { return Lock.Reason == Reason && Lock.Owner.Get() == &Owner; });
}

bool USLSaveSubsystem::IsLocked() const
{
	Locks.RemoveAll([](const FLock& Lock) { return !Lock.Owner.IsValid(); });
	for (FLock& Lock : Locks)
	{
		if (!Lock.bWarned && FPlatformTime::Seconds() - Lock.StartSec > Settings->LockWarnSec)
		{
			Lock.bWarned = true;
			UE_LOG(LogSLCore, Warning, TEXT("%s sperrt das Speichern seit ueber %.0f s (Grund %s)"), *GetNameSafe(Lock.Owner.Get()),
				Settings->LockWarnSec, *UEnum::GetValueAsString(Lock.Reason));
		}
	}
	return !Locks.IsEmpty();
}

void USLSaveSubsystem::ScheduleAutoSave(double DelaySec)
{
	// Timer der Spielinstanz stehen in der Pause still und überleben einen Kartenwechsel.
	GetGameInstance()->GetTimerManager().SetTimer(AutoTimer, FTimerDelegate::CreateUObject(this, &USLSaveSubsystem::RequestAutoSave), static_cast<float>(DelaySec), /*bLoop*/ false);
}

void USLSaveSubsystem::RequestAutoSave()
{
	const double GapSec = LastSaveSec > 0.0 ? Settings->MinAutoGapSec - (FPlatformTime::Seconds() - LastSaveSec) : 0.0;
	if (IsBusy() || IsLocked() || !HasPlayer())
	{
		ScheduleAutoSave(Settings->LockRetrySec);
	}
	else if (GapSec > 0.0)
	{
		ScheduleAutoSave(GapSec);
	}
	else
	{
		SaveAsync(FSLSaveSlot::Auto());
	}
}

void USLSaveSubsystem::HandleMission(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	const FSLMissionPayload* const Mission = Payload.GetPtr<const FSLMissionPayload>();
	if (Mission != nullptr && Mission->State == ESLMissionState::Succeeded)
	{
		RequestAutoSave();
	}
}

void USLSaveSubsystem::ShowMessage(ESLSaveResult Result) const
{
	FText Text;
	switch (Result)
	{
	case ESLSaveResult::Ok:
	case ESLSaveResult::Busy:
		return;
	case ESLSaveResult::Locked:
		Text = NSLOCTEXT("SLSave", "Locked", "Speichern geht gerade nicht");
		break;
	case ESLSaveResult::Restored:
		Text = NSLOCTEXT("SLSave", "Restored", "Spielstand war defekt, eine Sicherung ist geladen");
		break;
	case ESLSaveResult::DiskFull:
		Text = NSLOCTEXT("SLSave", "DiskFull", "Festplatte voll. Der alte Spielstand bleibt");
		break;
	case ESLSaveResult::NotFound:
		Text = NSLOCTEXT("SLSave", "NotFound", "Kein Spielstand auf diesem Platz");
		break;
	default:
		Text = bSaving ? NSLOCTEXT("SLSave", "SaveFailed", "Speichern fehlgeschlagen. Der alte Spielstand bleibt") : NSLOCTEXT("SLSave", "LoadFailed", "Dieser Spielstand ist nicht lesbar");
		break;
	}
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		FSLMessagePayload Payload;
		Payload.Text = Text;
		Bus->BroadcastStruct(SLTags::Event_UI_Message, Payload);
	}
}
