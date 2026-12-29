// Spielt alle Partikel-Effekte einer Karte: Vorrat, Reichweite, Budget, Reifen, Schritte und Böen.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLEffects.h"
#include "SLEventHandle.h"
#include "SLFxBudget.h"
#include "SLFxBurst.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "UObject/SoftObjectPtr.h"

#include "SLFxSubsystem.generated.h"

class UMaterialParameterCollectionInstance;
class UNiagaraComponent;
class UPointLightComponent;
class USLFxBurstComponent;
class USLFxDef;
class USLFxSettings;
class USLRainSplashComponent;
struct FInstancedStruct;
struct FSLFxPart;

/**
 * Tick ist nötig: Er stellt die Uhr der Teilchen, räumt fertige Effekte weg und hält das Budget. In der Pause steht alles.
 */
UCLASS(Config = Game)
class SLRENDER_API USLFxSubsystem final : public UTickableWorldSubsystem, public ISLEffects
{
	GENERATED_BODY()

public:
	/** DA_FxSettings. Fehlt es, gelten mit Warnung im Log die Standardwerte der Klasse, und es gibt keine Effekte. */
	static const USLFxSettings& LoadSettings();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }

	virtual bool Play(const FGameplayTag& Effect, const FVector& Place, const FVector& Normal, float Strength01 = 1.0f, const FVector& MoveMs = FVector::ZeroVector) override;
	virtual bool PlayImpact(const FVector& Place, const FVector& Normal, float Strength01 = 1.0f) override;
	virtual int32 Start(const FGameplayTag& Effect, const FVector& Place, const FVector& Normal, float Strength01 = 1.0f) override;
	virtual void Stop(int32 EffectId) override;
	virtual void AddTireMotion(const FSLTireMotion& Motion, const FSLSurfaceState& Ground) override;
	virtual void AddStep(const FSLFootprint& Print, const FSLSurfaceState& Ground) override;

	/** Ein Schritt mit diesem Blick. Tick ruft das mit der Kamera des Spielers auf. */
	void Update(const FSLFxView& InView, double DeltaTime);

	/** Effekt, der zu diesem Untergrund gehört, z. B. SL.Fx.Impact.Sand. Unbekannter Boden gibt Beton. */
	static FGameplayTag GetImpactEffect(const FGameplayTag& Surface);

	/** nullptr, wenn der Tag nicht im Katalog steht. */
	const USLFxDef* FindDef(const FGameplayTag& Effect) const;

	/** Laufende Effekte, wartende nicht mitgezählt. */
	int32 GetActiveCount() const;
	int32 GetActiveCount(const FGameplayTag& Effect) const;

	/** So viele Bauteile wurden seit dem Start der Karte wirklich angelegt. */
	int32 GetCreatedCount() const { return AllBursts.Num(); }

	const USLFxBudget& GetBudget() const { return *Budget; }
	const USLFxSettings& GetSettings() const { return *Settings; }

	/** Sichtbare Bauteile, für Tests und die Anzeige. */
	TArray<const USLFxBurstComponent*> GetShown() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Ein gespielter Effekt. */
	struct FEffect
	{
		int32 Id = 0;
		const USLFxDef* Def = nullptr;
		FVector Place = FVector::ZeroVector;

		/** Dorthin fliegen die Teilchen im Mittel. */
		FVector Axis = FVector::UpVector;

		/** Boden darunter, wenn der Aufrufer ihn kennt. Sonst folgt er aus Axis oder wird gesucht. */
		TOptional<FVector> GroundNormal;
		FVector MoveMs = FVector::ZeroVector;
		float Strength01 = 1.0f;
		bool bLoops = false;

		/** false: wartet außer Reichweite oder musste dem Budget weichen. Nur bei laufenden Effekten. */
		bool bShown = false;
		double BornSec = 0.0;

		/** Ab hier ist nichts mehr zu sehen. */
		double EndSec = 0.0;

		/** Vorher zeigt ihn das Budget nicht wieder. */
		double RetrySec = 0.0;
		TArray<USLFxBurstComponent*, TInlineAllocator<4>> Bursts;
		TWeakObjectPtr<UNiagaraComponent> Niagara;
	};

	void RegisterServices();

	/** Legt den Effekt an. Liefert seine Nummer, 0 wenn nichts entsteht. */
	int32 Add(const FGameplayTag& Tag, FEffect&& Effect);

	/** Baut die Teile auf. false, wenn bei dieser Drosselung kein Teilchen übrig bleibt. */
	bool Show(FEffect& Effect);
	void Hide(FEffect& Effect);

	FSLFxBurst MakeBurst(const FEffect& Effect, const FSLFxPart& Part, int32 PartIndex, int32 Count, const FLinearColor& GroundColor);

	/** Boden unter der Quelle: bei einer Wand wird nach unten gesucht. */
	void FindGround(const FEffect& Effect, FVector& OutNormal, double& OutHeightCm) const;

	/** Farbe des Staubs auf diesem Untergrund. */
	FLinearColor GetGroundColor(const FVector& Place) const;

	AActor* GetStage();
	USLFxBurstComponent* TakeBurst();
	void ShowLights();
	void ShowSplashes();
	void ApplyBudget(double DeltaTime);
	void WriteClock() const;

	/** Bei Wind treiben Laub und Staub in der Nähe über den Boden. */
	void BlowGusts(double DeltaTime);

	void HandleWeatherChanged(FGameplayTag Tag, const FInstancedStruct& Payload);

	double GetClock() const { return FMath::Fmod(NowSec, FSLFxFlight::ClockWrapSec); }

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLFxSettings> SettingsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLFxSettings> Settings;

	UPROPERTY(Transient)
	TObjectPtr<USLFxBudget> Budget;

	/** Trägt alle Bauteile. Entsteht mit dem ersten Effekt. */
	UPROPERTY(Transient)
	TObjectPtr<AActor> Stage;

	/** Alle je angelegten Bauteile, damit sie niemand wegräumt. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USLFxBurstComponent>> AllBursts;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Lights;

	UPROPERTY(Transient)
	TObjectPtr<USLRainSplashComponent> Splashes;

	TMap<FGameplayTag, const USLFxDef*> Defs;
	TArray<FEffect> Effects;

	/** Bauteile, die gerade nichts zeigen. */
	TArray<USLFxBurstComponent*> FreeBursts;

	/** Je Rad die Zeit der nächsten Wolke. */
	TMap<TPair<FObjectKey, int32>, double> Wheels;

	FSLFxView View;
	FVector WindMs = FVector::ZeroVector;
	double RainMmH = 0.0;

	/** Eigene Uhr in Sekunden Weltzeit. */
	double NowSec = 0.0;
	double GustWaitSec = 0.0;
	int32 LastId = 0;
	FRandomStream Random = FRandomStream(28);

	FSLEventHandle WeatherHandle;
};
