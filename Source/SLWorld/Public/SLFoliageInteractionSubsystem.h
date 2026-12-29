// Figuren und Autos drücken das Gras rund um die Kamera nieder und schieben Zweige zur Seite.
// Schreibt die Spuren in RT_GrassTracks und alles andere in MPC_World.
//
// Andere Module müssen nichts anmelden: Alles mit Kollision vom Typ Pawn oder Vehicle bewegt die Pflanzen.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLPlantTouch.h"
#include "SLPlantMotion.h"
#include "SLTrackMap.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPtr.h"

#include "SLFoliageInteractionSubsystem.generated.h"

class USLVegetationSettings;

/** Tick ist nötig, weil sich das Gras jeden Frame mit den Figuren und der Kamera mitbewegt. */
UCLASS(Config = Game)
class SLWORLD_API USLFoliageInteractionSubsystem final : public UTickableWorldSubsystem, public ISLPlantTouch
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** DA_VegetationSettings. Fehlt es, gelten mit Warnung im Log die Standardwerte der Klasse. */
	static const USLVegetationSettings& LoadSettings();

	const USLVegetationSettings& GetSettings() const;

	virtual float GetThicket01(const UPrimitiveComponent& Plant, int32 BodyIndex, const FVector& Place) const override;
	virtual void Bump(const UPrimitiveComponent& Plant, int32 BodyIndex, const FVector& Velocity, double MassKg) override;

	/** Drückt das Gras an einer Stelle nieder, z. B. für einen gestürzten Baum. */
	void Press(const FVector& Location, double RadiusCm);

	/** Ein Schritt mit der Kamera an dieser Stelle. Tick ruft das mit dem Blick des Spielers auf. */
	void Update(const FVector& ViewLocation);

	/** 1 = Gras liegt, 0 = steht. Außerhalb des Quadrats um die Kamera immer 0. */
	double GetBend01(const FVector& Location) const;

	const FSLPlantMotion& GetMotion() const { return Motion; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Schickt nur die geänderten Teile zur Grafikkarte. */
	void Upload();

	void RegisterService();

	double GetNowSec() const;

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLVegetationSettings> SettingsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLVegetationSettings> Settings;

	TUniquePtr<FSLTrackMap> Tracks;
	FSLPlantMotion Motion;

	/** Zeit der Welt beim letzten Update. */
	double LastSec = 0.0;
};
