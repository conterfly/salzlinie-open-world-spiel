#include "SLPartitionAudit.h"

#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "LandscapeProxy.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "SLLog.h"
#include "SLPartitionAssets.h"
#include "SLPartitionSetup.h"
#include "SLStreamingSettings.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionActorDescInstance.h"
#include "WorldPartition/WorldPartitionHelpers.h"

namespace
{
	constexpr double BytesPerMB = 1024.0 * 1024.0;

	/** So viele Zellen stehen höchstens in der Datei. */
	constexpr int32 MaxCellRowCount = 50;

	const TCHAR* GetFindingText(USLPartitionAudit::EFinding Kind)
	{
		switch (Kind)
		{
		case USLPartitionAudit::EFinding::HeavyCell: return TEXT("Zelle zu schwer");
		case USLPartitionAudit::EFinding::WrongGrid: return TEXT("Falsches Raster");
		case USLPartitionAudit::EFinding::NoGrid: return TEXT("Kein Raster");
		case USLPartitionAudit::EFinding::CrossReference: return TEXT("Verweis in andere Zelle");
		case USLPartitionAudit::EFinding::OutsideWorld: return TEXT("Ausserhalb der Welt");
		default: return TEXT("Unbekannt");
		}
	}

	struct FCellKey
	{
		FName Grid;
		FIntVector Place;

		friend bool operator==(const FCellKey& A, const FCellKey& B) { return A.Grid == B.Grid && A.Place == B.Place; }
		friend uint32 GetTypeHash(const FCellKey& Key) { return HashCombine(GetTypeHash(Key.Grid), GetTypeHash(Key.Place)); }
	};

	/** false für Actors, die immer geladen sind. Ohne eigenen Eintrag gilt das erste Raster. */
	bool FindKey(const USLPartitionAudit::FActorEntry& Actor, const USLStreamingSettings& Settings, FCellKey& OutKey)
	{
		const FSLStreamingGrid* const Grid = Actor.Grid.IsNone() ? &Settings.Grids[0] : Settings.FindGrid(Actor.Grid);
		if (!Actor.bIsSpatiallyLoaded || Grid == nullptr || !Actor.Bounds.IsValid)
		{
			return false;
		}
		OutKey.Grid = Grid->Name;
		OutKey.Place = USLPartitionAudit::FindCell(Actor.Bounds, Grid->CellSizeCm);
		return true;
	}

	void RunAudit(UWorld* World)
	{
		const USLStreamingSettings* const Settings = FSLPartitionAssets::LoadSettings();
		TArray<USLPartitionAudit::FActorEntry> Actors;
		FString Problem = TEXT("DA_StreamingSettings fehlt");
		if (World == nullptr || Settings == nullptr || !USLPartitionAudit::CollectActors(*World, Actors, Problem))
		{
			UE_LOG(LogSLEditor, Error, TEXT("Karte nicht geprueft: %s"), *Problem);
			return;
		}
		for (const FString& Text : FSLPartitionSetup::FindProblems(*World, *Settings))
		{
			UE_LOG(LogSLEditor, Warning, TEXT("%s"), *Text);
		}
		FString FileName;
		USLPartitionAudit::WriteReport(USLPartitionAudit::Check(Actors, *Settings), FPackageName::GetShortName(World->GetOutermost()->GetName()), FileName);
	}

	const FAutoConsoleCommandWithWorld PartitionAuditCommand(
		TEXT("sl.Partition.Audit"),
		TEXT("Prueft Zellen, Raster und Verweise der geoeffneten Karte"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunAudit));
}

int32 USLPartitionAudit::FReport::CountFindings(EFinding Kind) const
{
	int32 Count = 0;
	for (const FFinding& Finding : Findings)
	{
		Count += Finding.Kind == Kind ? 1 : 0;
	}
	return Count;
}

FIntVector USLPartitionAudit::FindCell(const FBox& Bounds, int32 CellSizeCm)
{
	// Die Raster sehen die Karte von oben, Höhen zählen nicht.
	const FVector2D Center(Bounds.GetCenter());
	const FVector2D HalfSize(Bounds.GetExtent());
	const int32 Level = FMath::CeilToInt32(FMath::Log2(FMath::Max(1.0, 2.0 * HalfSize.GetMax() / CellSizeCm)));
	const auto FindAt = [&Center, CellSizeCm](int32 AtLevel)
	{
		const double SizeCm = static_cast<double>(CellSizeCm) * (1 << AtLevel);
		return FIntVector(FMath::FloorToInt32(Center.X / SizeCm), FMath::FloorToInt32(Center.Y / SizeCm), AtLevel);
	};
	if (Level > 0)
	{
		const FIntVector Lower = FindAt(Level - 1);
		const double SizeCm = static_cast<double>(CellSizeCm) * (1 << (Level - 1));
		const FVector2D FromMiddle = (Center - FVector2D(Lower.X + 0.5, Lower.Y + 0.5) * SizeCm).GetAbs();
		if ((FromMiddle + HalfSize).GetMax() - SizeCm / 2.0 < CellSizeCm / 4.0)
		{
			return Lower;
		}
	}
	return FindAt(Level);
}

bool USLPartitionAudit::CollectActors(UWorld& World, TArray<FActorEntry>& OutActors, FString& OutProblem)
{
	UWorldPartition* const Partition = World.GetWorldPartition();
	if (Partition == nullptr || World.WorldType != EWorldType::Editor)
	{
		OutProblem = TEXT("Nur im Editor und nur mit World Partition moeglich");
		return false;
	}
	FWorldPartitionHelpers::ForEachActorWithLoading(Partition, [&OutActors](const FWorldPartitionActorDescInstance* Instance)
	{
		const AActor* const Actor = Instance->GetActor();
		FActorEntry& Entry = OutActors.AddDefaulted_GetRef();
		Entry.Name = Instance->GetActorLabelOrName().ToString();
		Entry.Id = Instance->GetGuid();
		Entry.Bounds = Instance->GetRuntimeBounds();
		Entry.Grid = Instance->GetRuntimeGrid();
		Entry.bIsSpatiallyLoaded = Instance->GetIsSpatiallyLoaded();
		Entry.Class = Instance->GetActorNativeClass();
		Entry.References = Instance->GetReferences();
		if (Actor != nullptr)
		{
			CollectAssets(*Actor, Entry.AssetsMB);
		}
		return true;
	});
	return true;
}

void USLPartitionAudit::CollectAssets(const AActor& Actor, TMap<FName, double>& OutAssetsMB)
{
	const auto Add = [&OutAssetsMB](UObject* Asset)
	{
		if (Asset != nullptr && !OutAssetsMB.Contains(FName(Asset->GetPathName())))
		{
			OutAssetsMB.Add(FName(Asset->GetPathName()), Asset->GetResourceSizeBytes(EResourceSizeMode::EstimatedTotal) / BytesPerMB);
		}
	};

	double OwnMB = 0.0;
	Actor.ForEachComponent<UPrimitiveComponent>(/*bIncludeFromChildActors*/ false, [&OwnMB, &Add](UPrimitiveComponent* Component)
	{
		OwnMB += Component->GetResourceSizeBytes(EResourceSizeMode::Exclusive) / BytesPerMB;
		if (const UStaticMeshComponent* const MeshComponent = Cast<UStaticMeshComponent>(Component))
		{
			Add(MeshComponent->GetStaticMesh());
		}
		TArray<UMaterialInterface*> Materials;
		Component->GetUsedMaterials(Materials);
		for (UMaterialInterface* const Material : Materials)
		{
			TArray<UTexture*> Textures;
			if (Material != nullptr)
			{
				Material->GetUsedTextures(Textures);
			}
			for (UTexture* const Texture : Textures)
			{
				Add(Texture);
			}
		}
	});
	// Eigener Speicher des Actors, z. B. die Liste seiner Instanzen.
	OutAssetsMB.Add(FName(Actor.GetPathName()), OwnMB);
}

void USLPartitionAudit::CheckActor(const FActorEntry& Actor, const USLStreamingSettings& Settings, TArray<FFinding>& OutFindings)
{
	const auto Add = [&OutFindings](EFinding Kind, FString&& Text)
	{
		FFinding& Finding = OutFindings.AddDefaulted_GetRef();
		Finding.Kind = Kind;
		Finding.Text = MoveTemp(Text);
	};

	if (Actor.Bounds.IsValid)
	{
		const double HalfLengthCm = Settings.WorldLengthKm * 100000.0 / 2.0;
		const double HalfWidthCm = Settings.WorldWidthKm * 100000.0 / 2.0;
		const FVector Center = Actor.Bounds.GetCenter();
		if (FMath::Abs(Center.X) > HalfLengthCm || FMath::Abs(Center.Y) > HalfWidthCm)
		{
			Add(EFinding::OutsideWorld, FString::Printf(TEXT("%s bei X %.0f m, Y %.0f m"), *Actor.Name, Center.X / 100.0, Center.Y / 100.0));
		}
	}
	// Das Gelände verteilt seine Teile selbst und braucht keinen Eintrag.
	if (!Actor.bIsSpatiallyLoaded || (Actor.Class != nullptr && Actor.Class->IsChildOf<ALandscapeProxy>()))
	{
		return;
	}

	const double SizeCm = FSLPartitionSetup::GetSizeCm(Actor.Bounds);
	if (Actor.Grid.IsNone())
	{
		Add(EFinding::NoGrid, FString::Printf(TEXT("%s, %.1f m gross, passend waere %s"), *Actor.Name, SizeCm / 100.0, *Settings.FindGridForSize(SizeCm).Name.ToString()));
		return;
	}
	const FSLStreamingGrid* const Grid = Settings.FindGrid(Actor.Grid);
	if (Grid == nullptr)
	{
		Add(EFinding::WrongGrid, FString::Printf(TEXT("%s: Raster %s gibt es nicht"), *Actor.Name, *Actor.Grid.ToString()));
	}
	else if (SizeCm > Grid->MaxActorSizeCm)
	{
		Add(EFinding::WrongGrid, FString::Printf(TEXT("%s ist %.1f m gross, in %s sind %.1f m erlaubt"),
			*Actor.Name, SizeCm / 100.0, *Grid->Name.ToString(), Grid->MaxActorSizeCm / 100.0));
	}
}

USLPartitionAudit::FReport USLPartitionAudit::Check(TConstArrayView<FActorEntry> Actors, const USLStreamingSettings& Settings)
{
	FReport Report;
	Report.ActorCount = Actors.Num();
	if (!ensureMsgf(!Settings.Grids.IsEmpty(), TEXT("DA_StreamingSettings hat keine Raster")))
	{
		return Report;
	}

	TMap<FGuid, const FActorEntry*> ActorsById;
	TMap<FCellKey, TMap<FName, double>> AssetsByCell;
	TMap<FCellKey, int32> CountsByCell;
	for (const FActorEntry& Actor : Actors)
	{
		ActorsById.Add(Actor.Id, &Actor);
		CheckActor(Actor, Settings, Report.Findings);
		FCellKey Key;
		if (FindKey(Actor, Settings, Key))
		{
			AssetsByCell.FindOrAdd(Key).Append(Actor.AssetsMB);
			++CountsByCell.FindOrAdd(Key);
		}
	}

	for (const FActorEntry& Actor : Actors)
	{
		FCellKey Key;
		if (!FindKey(Actor, Settings, Key))
		{
			continue;
		}
		for (const FGuid& Id : Actor.References)
		{
			const FActorEntry* const* const Other = ActorsById.Find(Id);
			FCellKey OtherKey;
			if (Other != nullptr && FindKey(**Other, Settings, OtherKey) && !(OtherKey == Key))
			{
				FFinding& Finding = Report.Findings.AddDefaulted_GetRef();
				Finding.Kind = EFinding::CrossReference;
				Finding.Text = FString::Printf(TEXT("%s verweist fest auf %s, beide Zellen laden gemeinsam"), *Actor.Name, *(*Other)->Name);
			}
		}
	}

	for (const TPair<FCellKey, TMap<FName, double>>& Pair : AssetsByCell)
	{
		FCell& Cell = Report.Cells.AddDefaulted_GetRef();
		Cell.Grid = Pair.Key.Grid;
		Cell.Place = Pair.Key.Place;
		Cell.ActorCount = CountsByCell[Pair.Key];
		for (const TPair<FName, double>& Asset : Pair.Value)
		{
			Cell.SizeMB += Asset.Value;
		}
		if (Cell.SizeMB > Settings.MaxCellMB)
		{
			FFinding& Finding = Report.Findings.AddDefaulted_GetRef();
			Finding.Kind = EFinding::HeavyCell;
			Finding.Text = FString::Printf(TEXT("%s %s: %.1f MB, erlaubt %d MB"), *Cell.Grid.ToString(), *Cell.Place.ToString(), Cell.SizeMB, Settings.MaxCellMB);
		}
	}
	Report.Cells.Sort([](const FCell& A, const FCell& B) { return A.SizeMB > B.SizeMB; });
	return Report;
}

bool USLPartitionAudit::WriteReport(const FReport& Report, const FString& MapName, FString& OutFileName)
{
	TArray<FString> Lines;
	Lines.Add(TEXT("Art;Beschreibung"));
	for (const FFinding& Finding : Report.Findings)
	{
		Lines.Add(FString::Printf(TEXT("%s;%s"), GetFindingText(Finding.Kind), *Finding.Text.Replace(TEXT(";"), TEXT(","))));
	}
	Lines.Add(FString());
	Lines.Add(TEXT("Raster;X;Y;Ebene;Actors;MB"));
	for (int32 Index = 0; Index < FMath::Min(Report.Cells.Num(), MaxCellRowCount); ++Index)
	{
		const FCell& Cell = Report.Cells[Index];
		const FString Size = FString::Printf(TEXT("%.1f"), Cell.SizeMB).Replace(TEXT("."), TEXT(","));
		Lines.Add(FString::Printf(TEXT("%s;%d;%d;%d;%d;%s"), *Cell.Grid.ToString(), Cell.Place.X, Cell.Place.Y, Cell.Place.Z, Cell.ActorCount, *Size));
	}

	for (int32 Index = 0; Index < static_cast<int32>(EFinding::Count); ++Index)
	{
		const EFinding Kind = static_cast<EFinding>(Index);
		UE_LOG(LogSLEditor, Display, TEXT("%s: %d"), GetFindingText(Kind), Report.CountFindings(Kind));
	}
	OutFileName = FPaths::ProjectSavedDir() / TEXT("Messwerte/010_World-Partition") / FString::Printf(TEXT("Audit_%s.csv"), *MapName);
	if (!FFileHelper::SaveStringArrayToFile(Lines, *OutFileName, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s ist nicht schreibbar"), *OutFileName);
		return false;
	}
	UE_LOG(LogSLEditor, Display, TEXT("%s: %d Actors in %d Zellen geprueft, Liste in %s"), *MapName, Report.ActorCount, Report.Cells.Num(), *OutFileName);
	return true;
}
