// Rechnet Licht, Tank, Anzeigen und Teile aller Autos: nahe in jedem Bild, ferne reihum. Speichert ihren Zustand.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSaveable.h"
#include "Misc/Guid.h"
#include "SLCar.h"
#include "Subsystems/WorldSubsystem.h"
#include "SLCarSubsystem.generated.h"

/** Tick ist nötig, weil Räder, Nadeln und Klappen sich in jedem Bild bewegen. Ein gemeinsamer Tick ist billiger als einer je Auto. */
UCLASS()
class SLVEHICLE_API USLCarSubsystem final : public UTickableWorldSubsystem, public ISLSaveable
{
	GENERATED_BODY()

public:
	/** Bis hier rechnet jedes Auto in jedem Bild mit. */
	static constexpr double NearM = 80.0;

	/** Dahinter kommt ein Auto in jedem achten Bild an die Reihe. */
	static constexpr int32 FarInterval = 8;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }

	virtual FName GetSaveId() const override { return TEXT("Cars"); }
	virtual void WriteSave(FArchive& Ar) override;
	virtual void ReadSave(FArchive& Ar, int32 Version) override;

	void AddCar(ASLCar& Car);
	void RemoveCar(ASLCar& Car);
	int32 GetCarCount() const { return Cars.Num(); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FEntry
	{
		TWeakObjectPtr<ASLCar> Car;
		/** Zeit seit dem letzten Schritt. */
		double WaitedSec = 0.0;
	};

	/** Übergibt den geladenen Zustand an Autos, die es inzwischen gibt. */
	void ApplyLoaded();

	TArray<FEntry> Cars;

	/** Geladen, aber noch keinem Auto übergeben. Autos und dieser Block kommen in beliebiger Reihenfolge aus dem Spielstand. */
	TMap<FGuid, FSLCarSave> Loaded;

	uint32 FrameCount = 0;
};
