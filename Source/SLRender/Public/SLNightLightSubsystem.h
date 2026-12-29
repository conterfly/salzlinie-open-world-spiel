// Nachtlicht einer Karte: schaltet Laternen, Fenster und Schilder nach Tageslicht und Uhrzeit und kennt das Stromnetz.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLNightLights.h"
#include "Interfaces/SLSaveable.h"
#include "SLNightLight.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPtr.h"

#include "SLNightLightSubsystem.generated.h"

class ASLPowerGrid;
class ASLSkyRig;
class USLHeadlightComponent;
class USLNightLightSettings;

/**
 * Der Zustand liegt hier, nicht in den Lampen: Eine Zelle, die gerade geladen wurde, zeigt sofort das Richtige.
 *
 * Tick ist nötig, weil Lampen hochfahren, flackern und bei Stromausfall in Bruchteilen einer Sekunde ausgehen. Er fragt nur Lichter,
 * bei denen gerade etwas ansteht.
 */
UCLASS(Config = Game)
class SLRENDER_API USLNightLightSubsystem final : public UTickableWorldSubsystem, public ISLNightLights, public ISLSaveable
{
	GENERATED_BODY()

public:
	/** DA_NightLightSettings. Fehlt es, gelten mit Warnung im Log die Standardwerte der Klasse. */
	static const USLNightLightSettings& LoadSettings();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }

	virtual bool IsDark() const override { return World.bDark; }
	virtual double GetDaylightLx(const FVector& Place, const AActor* Ignored) const override;
	virtual FName GetPowerGroup(const FVector& Place) const override;
	virtual bool HasPower(const FVector& Place) const override;
	virtual bool SetPower(FName Group, bool bOn) override;
	virtual double GetLampLx(const FVector& Place, const FVector& Normal) const override;
	virtual void AddHouse(AActor& House) override;
	virtual void SetHeadlights(AActor& Vehicle, ESLHeadlights Mode) override;
	virtual ESLHeadlights GetHeadlights(const AActor& Vehicle) const override;

	virtual FName GetSaveId() const override { return TEXT("NightLight"); }
	virtual void WriteSave(FArchive& Ar) override;
	virtual void ReadSave(FArchive& Ar, int32 Version) override;

	void AddLight(ISLNightLight& Light);
	void RemoveLight(const ISLNightLight& Light);

	/** Das Stromnetz der Karte. nullptr meldet es ab, dann hängt alles an einem einzigen Viertel. */
	void SetGrid(ASLPowerGrid* InGrid);
	ASLPowerGrid* GetGrid() const { return Grid.Get(); }

	/** Ein Schritt bei diesem Tageslicht und dieser Zeit in Spielstunden seit Tag 0. Tick liest beides aus Himmel und Weltuhr. */
	void Update(double DaylightLx, double TotalHours, double DeltaTime);

	/** Namen aller Viertel. */
	TArray<FName> GetGroupNames() const;

	/** false auch für ein unbekanntes Viertel. */
	bool IsGroupPowered(FName Group) const;

	/** Zahl der angemeldeten Lichter eines Viertels. */
	int32 GetLightCount(FName Group) const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FLight
	{
		ISLNightLight* Light = nullptr;
		int32 Group = 0;

		/** Zeitpunkt der nächsten Frage auf der eigenen Uhr. */
		double AskAtSec = 0.0;
	};

	struct FGroup
	{
		FName Name;
		bool bPowered = true;
		double ChangedAtSec = -FSLLightWorld::LongAgoSec;
	};

	void RegisterServices();

	int32 FindGroup(const FVector& Place) const;
	FGroup* FindGroupByName(FName Name);

	/** Stand der Welt aus Sicht eines Viertels. */
	FSLLightWorld MakeWorld(const FGroup& Group) const;

	/** Alle Lichter eines Viertels neu fragen, INDEX_NONE für alle. */
	void AskAgain(int32 Group);

	void ShowFarLights();

	double ReadDaylightLx();

	/** Teil des Himmels, den man von hier sieht: 1 im Freien, 0 tief im Tunnel. */
	double GetOpenSky01(const FVector& Place, const AActor* Ignored) const;

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLNightLightSettings> SettingsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLNightLightSettings> Settings;

	TWeakObjectPtr<ASLPowerGrid> Grid;
	TWeakObjectPtr<const ASLSkyRig> SkyRig;

	TArray<FLight> Lights;
	TArray<FGroup> Groups;

	TArray<TWeakObjectPtr<USLHeadlightComponent>> Headlights;

	/** Eigene Uhr in Sekunden. Steht in der Pause. */
	double NowSec = 0.0;
	double DarkAtSec = -FSLLightWorld::LongAgoSec;

	/** Gemeinsamer Teil für alle Viertel. */
	FSLLightWorld World;

	/** Unter 0, solange die Uhr noch nicht gelesen wurde. */
	double LastTotalHours = -1.0;

	double DaylightLx = 0.0;
	double DaylightWaitSec = 0.0;
};
