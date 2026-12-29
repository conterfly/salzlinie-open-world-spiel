// Nasse Welt: rechnet Nässe, Pfützen und Bodenwasser aus dem Wetter und gibt sie an Materialien, Haftung und Pflanzen weiter.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Interfaces/SLGroundTracks.h"
#include "Interfaces/SLSaveable.h"
#include "SLEventHandle.h"
#include "SLPuddleMap.h"
#include "SLRoofMap.h"
#include "SLTrackMap.h"
#include "SLWaterBalance.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPtr.h"

#include "SLWetnessSubsystem.generated.h"

class ASLSkyRig;
class USLPuddleMask;
class USLWetnessSettings;
class USLWetSurfaceQuery;
struct FInstancedStruct;

/**
 * Drei Karten wandern mit der Kamera: Dächer, Senken und Reifenspuren. Material und Haftung lesen dieselben Werte,
 * deshalb rutscht ein Auto genau dort, wo man Wasser sieht.
 *
 * Tick ist nötig, weil Regen, Trocknen und die Karten in jedem Bild ein Stück weitergehen.
 */
UCLASS(Config = Game)
class SLRENDER_API USLWetnessSubsystem final : public UTickableWorldSubsystem, public ISLGroundTracks, public ISLSaveable
{
	GENERATED_BODY()

public:
	/** DA_WetnessSettings. Fehlt es, gelten mit Warnung im Log die Standardwerte der Klasse. */
	static const USLWetnessSettings& LoadSettings();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }

	virtual void AddTire(const FVector& From, const FVector& To, float WidthCm, float Slip01) override;
	virtual void AddFootprint(const FVector& Place, const FVector& Forward, float LengthCm, bool bLeft) override;

	virtual FName GetSaveId() const override { return TEXT("Wetness"); }
	virtual void WriteSave(FArchive& Ar) override;
	virtual void ReadSave(FArchive& Ar, int32 Version) override;

	/** Ein Schritt mit der Kamera an dieser Stelle. Tick ruft das mit dem Blick des Spielers auf. */
	void Update(const FVector& ViewLocation, double DeltaTime);

	/** Misst alle Dächer rund um die Kamera sofort. Für Tests und nach Umbauten. */
	void TraceAllRoofs();

	/** Eine Kachel wurde geladen oder entladen. */
	void AddPuddles(const USLPuddleMask& Mask);
	void RemovePuddles(const USLPuddleMask& Mask);

	/** false, solange alles trocken ist. Dann kostet die Nässe fast nichts. */
	bool IsAnythingWet() const { return Balance->GetWet01() > 0.0 || Balance->GetFill01() > 0.0; }

	/** Nässe einer Fläche, 0 bis 1. Unter Dach und hinter Reifen weniger. */
	double GetWet01At(const FVector& Location, const FVector& Normal) const;

	/** Tiefe des Wassers, 0 bis 3 cm. */
	double GetDepthCmAt(const FVector& Location) const;

	const USLWetnessSettings& GetSettings() const { return *Settings; }
	const FSLWaterBalance& GetBalance() const { return *Balance; }

	/** Setzt Nässe und Pfützen, z. B. für Debug-Befehle. Danach rechnet das Wetter von hier weiter. */
	void SetWater(double Wet01, double Fill01) { Balance->SetWater(Wet01, Fill01); }

	/** Setzt die Dürre samt passendem Bodenwasser. */
	void SetDrought(double Drought01);

	const FSLRoofMap& GetRoofs() const { return Roofs; }
	const FSLPuddleMap& GetPuddles() const { return Puddles; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Eine Figur oder ein Auto trägt seine eigene Nässe mit, auch unter ein Dach. */
	struct FMover
	{
		TWeakObjectPtr<AActor> Actor;
		double Wet01 = 0.0;
		double ShownWet01 = -1.0;
	};

	void RegisterServices();

	/** Lässt Zeit vergehen. Springt die Uhr vor, trocknet oder regnet es in der Zwischenzeit weiter. */
	void AdvanceWater(double DeltaTime);

	FSLDryingAir ReadAir();

	void AdvanceMovers(const FVector& ViewLocation, double Seconds);

	/** Schreibt die Werte in MPC_World und die Karten in ihre Texturen. */
	void WriteMaterials();

	void HandleWeatherChanged(FGameplayTag Tag, const FInstancedStruct& Payload);

	/** Punkte im Abstand von 1 m rund um die Kamera, siehe sl.Wetness.Debug. */
	void DrawField() const;

	double GetNowSec() const;

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLWetnessSettings> SettingsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLWetnessSettings> Settings;

	UPROPERTY(Transient)
	TObjectPtr<USLWetSurfaceQuery> Query;

	TWeakObjectPtr<const ASLSkyRig> SkyRig;

	TUniquePtr<FSLWaterBalance> Balance;
	TUniquePtr<FSLTrackMap> Tires;
	FSLRoofMap Roofs;
	FSLPuddleMap Puddles;
	TArray<FMover> Movers;

	/** Letzter Blick des Spielers. Ohne Spieler, z. B. im Ladebild, bleiben die Karten stehen. */
	FVector LastView = FVector::ZeroVector;

	/** Licht und Wärme ändern sich langsam, einmal je Sekunde messen genügt. */
	FSLDryingAir Air;
	double AirLeftSec = 0.0;
	double MoverWaitSec = 0.0;

	/** Unter 0, solange die Uhr noch nicht gelesen wurde. */
	double LastTotalHours = -1.0;
	double LastRainMm = 0.0;

	FSLEventHandle WeatherHandle;
};
