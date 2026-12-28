// Speichern und Laden. Sammelt die Zustände aller ISLSaveable im Game Thread ein, alles Weitere läuft im Hintergrund.

#pragma once

#include "Containers/Ticker.h"
#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Save/SLSaveData.h"
#include "Save/SLSaveStore.h"
#include "Save/SLSaveTypes.h"
#include "SLEventHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tasks/Task.h"
#include "Templates/SharedPointer.h"
#include "UObject/SoftObjectPtr.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "SLSaveSubsystem.generated.h"

class FSLSavePreview;
class ISLSaveable;
class USLSaveMigration;
class USLSaveSettings;
struct FGameplayTag;
struct FInstancedStruct;

DECLARE_DELEGATE_OneParam(FSLSaveFinished, ESLSaveResult /*Result*/);

/** Angaben zu einem Block, die sich zur Laufzeit nicht ändern. */
struct FSLSaveableOptions
{
	/** Fassung, in der das Modul jetzt schreibt. Bei jeder Änderung an WriteSave erhöhen. */
	int32 Version = 1;

	/** Diese Blöcke müssen beim Laden schon verteilt sein. */
	TArray<FName> After;
};

/**
 * Ablauf beim Speichern: Zustände über mehrere Bilder einsammeln, dann packen, prüfen und schreiben im Hintergrund.
 * Ein einzelner Block entsteht immer in einem Bild. Was zusammenpassen muss, gehört deshalb in denselben Block.
 *
 * Beispiel:
 *   USLSaveSubsystem::Get(this)->RegisterSaveable(*this);
 *   USLSaveSubsystem::Get(this)->SaveAsync(FSLSaveSlot::Manual(1));
 *
 * Der Ticker läuft nur während eines Vorgangs. Er muss auch in der Pause weiterlaufen, denn dort speichert das Menü.
 */
UCLASS(Config = Game)
class SLCORE_API USLSaveSubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Ohne laufendes Spiel nullptr. */
	static USLSaveSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Wartet, bis ein begonnener Schreibvorgang fertig ist. */
	virtual void Deinitialize() override;

	// ---- Anmelden ----

	/**
	 * Das Objekt muss ISLSaveable in C++ umsetzen und wird nur schwach gehalten. Erneut anmelden ist erlaubt.
	 * false, wenn sein SaveId fehlt oder schon einem anderen gehört.
	 */
	bool RegisterSaveable(UObject& Object, const FSLSaveableOptions& Options = FSLSaveableOptions());
	void UnregisterSaveable(const UObject& Object);

	// ---- Speichern und Laden ----

	/** Ok heißt: begonnen, OnFinished folgt genau einmal. Sonst steht hier der Grund und OnFinished bleibt aus. */
	ESLSaveResult SaveAsync(const FSLSaveSlot& Slot, FSLSaveFinished OnFinished = FSLSaveFinished());

	/** Wie SaveAsync. Gehört der Stand zu einer anderen Karte, wird sie zuerst geöffnet. */
	ESLSaveResult LoadAsync(const FSLSaveSlot& Slot, FSLSaveFinished OnFinished = FSLSaveFinished());

	/** Speichert so bald wie möglich auf einen automatischen Platz. Wartet Sperren und laufende Vorgänge ab. */
	void RequestAutoSave();

	bool IsBusy() const { return Stage != EStage::Idle; }

	/**
	 * Stand aller angemeldeten Objekte sofort im Arbeitsspeicher, ohne Datei und trotz Sperren. Für Debug-Werkzeuge:
	 * Das Einsammeln verteilt sich nicht auf mehrere Bilder.
	 */
	FSLSaveData Capture();

	/** Setzt einen Stand aus Capture sofort. false auf einer anderen Karte oder während eines Speichervorgangs. */
	bool Apply(const FSLSaveData& Captured);

	// ---- Sperren ----

	/** Endet mit RemoveLock oder wenn Owner zerstört ist. Mehrfach aufrufen ist erlaubt und zählt einmal. */
	void AddLock(ESLSaveLock Reason, const UObject& Owner);
	void RemoveLock(ESLSaveLock Reason, const UObject& Owner);
	bool IsLocked() const;

	// ---- Für Oberfläche, Fehlerbericht und Tests ----

	const USLSaveSettings& GetSettings() const { return *Settings; }
	const FSLSaveStore& GetStore() const { return *Store; }
	USLSaveMigration& GetMigration() const { return *Migration; }

	/** Legt die Dateien ab jetzt in einen anderen Ordner. Nicht während eines Vorgangs. */
	void UseFolder(const FString& Folder);

	/** Längste Rechenzeit im Game Thread innerhalb eines Bildes beim laufenden oder letzten Vorgang. */
	double GetLongestStepMs() const { return LongestStepMs; }

	/** Ein Bild weiter. Ruft sonst der Ticker auf. */
	void Step();

private:
	enum class EStage : uint8
	{
		Idle,
		Collect,
		Write,
		Read,

		/** Andere Karte öffnet sich. */
		Travel,
		Apply,

		/** Der Stand ist gesetzt, die Umgebung der Figur lädt noch. Das Spiel steht so lange still. */
		WaitWorld
	};

	struct FEntry
	{
		TWeakObjectPtr<UObject> Object;
		ISLSaveable* Saveable = nullptr;
		FName SaveId;
		FSLSaveableOptions Options;
	};

	struct FLock
	{
		ESLSaveLock Reason = ESLSaveLock::Cinematic;
		TWeakObjectPtr<const UObject> Owner;
		double StartSec = 0.0;
		bool bWarned = false;
	};

	struct FLoaded
	{
		ESLSaveResult Result = ESLSaveResult::NotFound;
		FSLSaveData Data;
	};

	void LoadSettings();
	bool IsSlotValid(const FSLSaveSlot& Slot, bool bAllowAny) const;

	void Begin(EStage FirstStage, const FSLSaveSlot& Slot, FSLSaveFinished&& OnFinished);
	void Finish(ESLSaveResult Result);
	bool HandleTicker(float DeltaTime);

	void StepCollect();
	void StepWrite();
	void StepRead();
	void StepTravel();
	void StepApply();
	void StepWaitWorld();

	/** Zeit, Karte und Spieluhr. */
	void FillHeader(FSLSaveHeader& OutHeader) const;

	/** false, wenn der Block nicht in den Spielstand darf. */
	bool WriteBlock(const FEntry& Entry, FSLSaveData& OutData) const;
	void ReadBlock(const FEntry& Entry, const FSLSaveBlock& Block) const;
	void ReadAllBlocks(const FSLSaveData& Source);

	/** Lebende Einträge. Wer andere Blöcke braucht, steht hinter ihnen. */
	TArray<FEntry> GetSortedEntries();

	/** Leer, wenn die Karte nicht auf dem Datenträger liegt, z. B. in Tests. */
	FString GetMapName() const;
	bool HasPlayer() const;

	/** Ist der Umkreis der Figur geladen? Fordert ihn sonst an. */
	bool IsWorldReady() const;

	void ScheduleAutoSave(double DelaySec);
	void HandleMission(FGameplayTag Tag, const FInstancedStruct& Payload);
	void ShowMessage(ESLSaveResult Result) const;

	/** Aus DefaultGame.ini. Fehlt das Asset, gelten die Standardwerte der Klasse. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLSaveSettings> SettingsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLSaveSettings> Settings;

	UPROPERTY(Transient)
	TObjectPtr<USLSaveMigration> Migration;

	/** Geteilt mit dem laufenden Hintergrundauftrag. */
	TSharedPtr<const FSLSaveStore> Store;

	TArray<FEntry> Entries;
	mutable TArray<FLock> Locks;

	// ---- Laufender Vorgang ----

	EStage Stage = EStage::Idle;
	FSLSaveSlot CurrentSlot;
	FSLSaveFinished CurrentFinished;
	bool bSaving = false;

	/** Noch einzusammelnde Einträge, der nächste steht am Ende. */
	TArray<FEntry> Pending;
	FSLSaveData Data;

	/** Ist etwas schiefgegangen, endet das Einsammeln damit. */
	ESLSaveResult CollectResult = ESLSaveResult::Ok;

	TSharedPtr<FSLSavePreview> Preview;
	TWeakObjectPtr<const UObject> OldWorld;

	/** Das Spiel steht nur wegen WaitWorld still. */
	bool bPausedByLoad = false;
	double BeginSec = 0.0;
	double StageStartSec = 0.0;
	double StepStartSec = 0.0;
	double LongestStepMs = 0.0;

	UE::Tasks::TTask<ESLSaveResult> WriteTask;
	UE::Tasks::TTask<FLoaded> ReadTask;
	FTSTicker::FDelegateHandle Ticker;

	// ---- Automatik ----

	FTimerHandle AutoTimer;
	double LastSaveSec = 0.0;
	FSLEventHandle MissionHandle;
};
