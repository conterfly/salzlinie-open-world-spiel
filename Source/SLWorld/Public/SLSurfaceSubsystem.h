// Untergrund für Reifen, Schritte und Klang, Anbieter von ISLSurfaceQuery.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "UObject/SoftObjectPtr.h"

#include "SLSurfaceSubsystem.generated.h"

class UPhysicalMaterial;
class USLSurfaceTable;
struct FHitResult;

/**
 * Sucht mit einem Strahl nach unten den Boden, liest sein Physical Material und schlägt die Werte in DA_SurfaceTable nach.
 * Ergebnisse gelten je Zelle eine kurze Zeit weiter, damit 400 Abfragen je Frame ins Budget passen.
 * Nur im Game Thread benutzen.
 */
UCLASS(Config = Game)
class SLWORLD_API USLSurfaceSubsystem final : public UWorldSubsystem, public ISLSurfaceQuery
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Ohne Boden in Reichweite die Null-Oberfläche: leerer Typ, Reibwert 1,0. Nässe und Wassertiefe ergänzt Modul 026. */
	virtual FSLSurfaceState QuerySurface(FVector Location) const override;

	/** Boden zwischen zwei Höhen an einer Stelle, ohne Zwischenspeicher. Fahrzeuge, Personen und lose Gegenstände zählen nicht. */
	bool FindGround(const FVector& Location, double UpCm, double DownCm, FHitResult& OutHit) const;

	/** Übernimmt neue Werte und leert den Zwischenspeicher. */
	void ApplyTable(const USLSurfaceTable& NewTable);

	const USLSurfaceTable* GetTable() const { return Table; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FCell
	{
		double ExpiryTimeSec = 0.0;

		/** Stelle in States. */
		int32 StateIndex = 0;
		FVector3f Normal = FVector3f::UpVector;
	};

	void RegisterService();

	/** Strahl ohne Zwischenspeicher. Ergebnis ist eine Stelle in States. */
	int32 TraceState(const FVector& Location, FVector& OutNormal) const;

	FSLSurfaceState MakeState(const FCell& Cell) const;

	void WarnMissingMaterial(const FHitResult& Hit) const;

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLSurfaceTable> TableAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLSurfaceTable> Table;

	/** Fertige Antworten in der Reihenfolge von FSLSurfaceTypes, am Ende die Null-Oberfläche. */
	TArray<FSLSurfaceState> States;

	/**
	 * Zwei Generationen: Nach einer Gültigkeitsdauer wird die neue zur alten, und die alte entfällt im Ganzen.
	 * So wächst der Speicher nicht, und es braucht weder Tick noch Aufräumlauf.
	 */
	mutable TMap<FIntVector, FCell> NewCells;
	mutable TMap<FIntVector, FCell> OldCells;
	mutable double NextSwapTimeSec = 0.0;

	/** Schon gemeldete Meshes, damit jede Warnung nur einmal im Log steht. */
	mutable TSet<FObjectKey> WarnedObjects;
};
