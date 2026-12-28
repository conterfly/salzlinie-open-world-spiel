// Prüft eine Karte mit World Partition: zu schwere Zellen, falsche oder fehlende Raster, Verweise über Zellgrenzen und Actors außerhalb der Welt.
//
// Konsolenbefehl im Editor: sl.Partition.Audit
// Liste aller Funde und der schwersten Zellen: Saved/Messwerte/010_World-Partition/Audit_<Karte>.csv

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLPartitionAudit.generated.h"

class AActor;
class USLStreamingSettings;
class UWorld;

UCLASS()
class SLEDITOR_API USLPartitionAudit : public UObject
{
	GENERATED_BODY()

public:
	enum class EFinding : uint8
	{
		HeavyCell,
		WrongGrid,
		NoGrid,
		CrossReference,
		OutsideWorld,
		Count
	};

	/** Angaben zu einem Actor, wie sie auch ohne ihn zu laden in der Karte stehen. */
	struct FActorEntry
	{
		FString Name;
		FGuid Id;
		FBox Bounds = FBox(ForceInit);
		FName Grid;
		bool bIsSpatiallyLoaded = true;

		/** Klasse aus C++, bei Blueprints die Basisklasse. */
		const UClass* Class = nullptr;

		TArray<FGuid> References;

		/** Meshes und Texturen mit ihrer Größe im Speicher. Mehrere Actors einer Zelle teilen sich dieselben. */
		TMap<FName, double> AssetsMB;
	};

	struct FCell
	{
		FName Grid;

		/** X, Y und Ebene. Was größer als eine Zelle ist, liegt eine Ebene höher in einer doppelt so großen. */
		FIntVector Place = FIntVector::ZeroValue;

		int32 ActorCount = 0;
		double SizeMB = 0.0;
	};

	struct FFinding
	{
		EFinding Kind = EFinding::HeavyCell;
		FString Text;
	};

	struct FReport
	{
		int32 ActorCount = 0;

		/** Schwerste zuerst. */
		TArray<FCell> Cells;
		TArray<FFinding> Findings;

		int32 CountFindings(EFinding Kind) const;
	};

	/** Lädt nacheinander alle Actors der Karte. false mit Grund, wenn sie kein World Partition hat. */
	static bool CollectActors(UWorld& World, TArray<FActorEntry>& OutActors, FString& OutProblem);

	/** Die eigentliche Prüfung, ohne Karte. */
	static FReport Check(TConstArrayView<FActorEntry> Actors, const USLStreamingSettings& Settings);

	/** Zelle, in die die Engine einen Actor mit diesem Quader legt. Bis zu einem Viertel der Zellgröße darf er überstehen. */
	static FIntVector FindCell(const FBox& Bounds, int32 CellSizeCm);

	/** Schreibt die Funde ins Log und in eine CSV-Datei. */
	static bool WriteReport(const FReport& Report, const FString& MapName, FString& OutFileName);

private:
	static void CollectAssets(const AActor& Actor, TMap<FName, double>& OutAssetsMB);
	static void CheckActor(const FActorEntry& Actor, const USLStreamingSettings& Settings, TArray<FFinding>& OutFindings);
};
