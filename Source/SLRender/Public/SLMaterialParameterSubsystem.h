// Setzt die Werte in MPC_World und an einzelnen Objekten. Alle Materialien des Spiels lesen sie.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SLMaterialParams.h"
#include "UObject/SoftObjectPtr.h"

#include "SLMaterialParameterSubsystem.generated.h"

class UMaterialParameterCollection;
class UMaterialParameterCollectionInstance;
class UPrimitiveComponent;

/**
 * Läuft im Spiel und im Editor. Ein Material nimmt den größeren Wert: Welt mal Anteil der Instanz oder Objekt.
 * Beispiel: Bei Regen sind alle Straßen nass, ein Auto aus der Waschanlage ist es auch bei Sonne.
 */
UCLASS(Config = Game)
class SLRENDER_API USLMaterialParameterSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Gilt für die ganze Karte, 0 bis 1. Größere und kleinere Werte werden begrenzt. */
	void SetWorldState(ESLSurfaceState State, float Value01);

	/** Zuletzt gesetzter Wert, ohne MPC_World 0. */
	float GetWorldState(ESLSurfaceState State) const;

	/** Dürre der ganzen Karte, 0 = alles grün, 1 = seit Monaten kein Regen. Ohne MPC_World ist sie 0. */
	void SetDrought(float Value01);
	float GetDrought() const;

	/** Uhrzeit in Stunden, auch über 24 hinaus. */
	void SetTimeOfDay(double Hour);

	/** Windgeschwindigkeit in m/s, für Pflanzen, Wasser und Stoffe. Setzt auch, wie weit sich Bäume neigen (FSLWind). */
	void SetWind(const FVector& WindMs);

	/** Wind aus dem letzten SetWind in m/s, davor der Vorgabewert aus MPC_World. Ohne MPC_World 0. */
	FVector GetWindMs() const;

	/** So weit neigt sich die Spitze eines Baums gerade, ohne MPC_World 0. */
	double GetWindTipCm() const;

	/** Uhr der Partikel in Sekunden, siehe FSLFxFlight. */
	void SetFxClock(double Seconds);

	/** Gilt nur für dieses Objekt, 0 bis 1. Bei Instanced Static Meshes für alle Instanzen zusammen. */
	static void SetObjectState(UPrimitiveComponent& Component, ESLSurfaceState State, float Value01);

	/**
	 * Eigene Nässe, 0 bis 1: Regen und Dächer der Karte zählen für dieses Objekt nicht mehr.
	 * Für alles, was sich bewegt. Ein Auto bleibt so auch in der Garage noch eine Weile nass.
	 */
	static void SetOwnWetness(UPrimitiveComponent& Component, float Wet01);

	/** Ab diesem Wert in Custom Primitive Data ist die Nässe eine eigene. Der Rest darüber ist ihr Wert. */
	static constexpr float OwnWetnessBase = 2.0f;

	/** Name in MPC_World. */
	static const TCHAR* GetParameterName(ESLSurfaceState State);

private:
	/** nullptr ohne MPC_World. Die Warnung dazu steht einmal je Karte im Log. */
	UMaterialParameterCollectionInstance* GetInstance() const;

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<UMaterialParameterCollection> CollectionAsset;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialParameterCollection> WorldParams;
};
