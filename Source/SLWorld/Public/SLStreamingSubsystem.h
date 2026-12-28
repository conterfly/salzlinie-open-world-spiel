// Lädt die große Karte voraus: auf der Fahrstrecke und an Orten, die ein anderes Modul anfordert. Anbieter von ISLStreaming.
//
//   ISLStreaming* const Streaming = USLServices::Find<ISLStreaming>(this);
//   Streaming->RequestPreload(Ziel, 30000.0f);
//   if (Streaming->IsReady(Ziel)) { ... }
//
// Der Umkreis der Figur selbst lädt über den APlayerController der Engine.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLStreaming.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPtr.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"

#include "SLStreamingSubsystem.generated.h"

class USLStreamingPredictor;
class USLStreamingSettings;
class UWorldPartition;
struct FSLStreamingGrid;

/** Zahl der Zellen, ohne Fernmodelle. */
struct FSLCellCount
{
	int32 Total = 0;
	int32 Loaded = 0;

	int32 GetMissing() const { return Total - Loaded; }
};

/** Tick ist nötig, weil die Vorhersage jeden Frame den neuen Ort braucht. Ohne nachladende Karte läuft er nicht. */
UCLASS(Config = Game)
class SLWORLD_API USLStreamingSubsystem final : public UTickableWorldSubsystem, public ISLStreaming, public IWorldPartitionStreamingSourceProvider
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return bIsStreaming; }
	virtual TStatId GetStatId() const override;

	/** Lädt den Ort und hält ihn, solange jemand nach ihm fragt. Raster mit kürzerer Ladeentfernung laden nur bis dorthin. */
	virtual void RequestPreload(FVector Location, float RadiusCm) override;

	/** Fragt nach dem angeforderten Umkreis, sonst nach dem aus DA_StreamingSettings. Ohne Nachladen immer true. */
	virtual bool IsReady(FVector Location) const override;

	virtual bool GetStreamingSources(TArray<FWorldPartitionStreamingSource>& StreamingSources) const override;
	virtual const UObject* GetStreamingSourceOwner() const override { return this; }

	/** Zellen rund um den Ort, je Raster höchstens bis zu dessen Ladeentfernung. */
	FSLCellCount CountCells(const FVector& Location, double RadiusCm) const;

	/** Zellen eines Rasters in der ganzen Karte. */
	FSLCellCount CountCells(FName GridName) const;

	const USLStreamingSettings& GetSettings() const { return *Settings; }
	const USLStreamingPredictor& GetPredictor() const { return *Predictor; }
	const TArray<FVector>& GetPath() const { return Path; }
	int32 GetPreloadCount() const { return Preloads.Num(); }

	/** Nur auf einer Karte mit World Partition und eingeschaltetem Nachladen. */
	bool IsStreaming() const { return bIsStreaming; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FPreload
	{
		FVector Location = FVector::ZeroVector;
		double RadiusCm = 0.0;
		double LastRequestSec = 0.0;

		/** Unterscheidet die Namen der Quellen. */
		int32 Number = 0;
	};

	void LoadSettings();
	void RegisterService();

	/** Anteil der Ladeentfernung, mit dem ein Raster den Umkreis abdeckt. */
	static double GetRangeShare(const FSLStreamingGrid& Grid, double RadiusCm);

	FPreload* FindPreload(const FVector& Location) const;
	const UWorldPartition* GetPartition() const;

	/** Aus DefaultGame.ini. Fehlt das Asset, gelten die Standardwerte der Klasse. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLStreamingSettings> SettingsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLStreamingSettings> Settings;

	UPROPERTY(Transient)
	TObjectPtr<USLStreamingPredictor> Predictor;

	/** Vorhergesagte Orte dieses Bildes. */
	TArray<FVector> Path;

	/** Ort der Figur oder ihres Fahrzeugs. */
	FVector ViewLocation = FVector::ZeroVector;

	/** Eine Frage mit IsReady verlängert die Haltezeit. */
	mutable TArray<FPreload> Preloads;
	int32 NextPreloadNumber = 1;

	bool bIsStreaming = false;
};
