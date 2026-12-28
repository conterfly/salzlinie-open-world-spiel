#include "SLBlockTool.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "ScopedTransaction.h"
#include "SLAssetWriter.h"
#include "SLBlockLayout.h"
#include "SLBuilding.h"
#include "SLBuildingAssets.h"
#include "SLBuildingDef.h"
#include "SLLog.h"
#include "SLStreetBlock.h"

namespace
{
	void RunBuild(UWorld* World)
	{
		if (World == nullptr || World->WorldType != EWorldType::Editor)
		{
			UE_LOG(LogSLEditor, Error, TEXT("Nur im Editor und bei beendetem Spieltest moeglich"));
			return;
		}
		const TArray<const USLBuildingDef*> Buildings = USLBlockTool::LoadBuildings();
		FString Problem = TEXT("Assets fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");
		if (Buildings.IsEmpty() || USLBlockTool::Build(*World, USLBlockTool::GetPrototypeCenter(), Buildings, Problem) == nullptr)
		{
			UE_LOG(LogSLEditor, Error, TEXT("Strassenblock nicht angelegt: %s"), *Problem);
			return;
		}
		UE_LOG(LogSLEditor, Display, TEXT("Strassenblock mit %d Gebaeuden in %s angelegt. Jetzt File > Save All"), Buildings.Num(), *World->GetMapName());
	}

	const FAutoConsoleCommandWithWorld BuildCommand(
		TEXT("sl.Block.Build"),
		TEXT("Stellt den Strassenblock mit 12 Gebaeuden in die Mitte der geoeffneten Karte"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunBuild));
}

TArray<const USLBuildingDef*> USLBlockTool::LoadBuildings()
{
	TArray<const USLBuildingDef*> Buildings;
	for (int32 Number = 1; Number <= BuildingCount; ++Number)
	{
		const FString Name = FString::Printf(TEXT("DA_Building_PH_%02d"), Number);
		const USLBuildingDef* const Building = Cast<USLBuildingDef>(FSLAssetWriter::Load(FSLBuildingAssets::GetFolder() / Name, USLBuildingDef::StaticClass()));
		if (Building == nullptr)
		{
			return {};
		}
		Buildings.Add(Building);
	}
	return Buildings;
}

ASLStreetBlock* USLBlockTool::Build(UWorld& World, const FVector& Center, TConstArrayView<const USLBuildingDef*> Buildings, FString& OutProblem)
{
	if (TActorIterator<ASLStreetBlock>(&World))
	{
		OutProblem = TEXT("Die Karte hat schon einen Strassenblock. Zum Ersetzen im Outliner den Ordner Block_M1 loeschen");
		return nullptr;
	}
	return Place(World, Center, Buildings, TEXT("Block_M1"), OutProblem);
}

ASLStreetBlock* USLBlockTool::Place(UWorld& World, const FVector& Center, TConstArrayView<const USLBuildingDef*> Buildings, const FString& Name, FString& OutProblem,
	bool bWithRoad)
{
	TArray<FTransform> Places;
	if (!FSLBlockLayout::PlaceBuildings(Buildings, Places, OutProblem))
	{
		return nullptr;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("SLEditor", "BuildBlock", "Stra\u00DFenblock anlegen"));
	const FName Folder(Name);
	const FTransform Origin(Center);
	ASLStreetBlock* const Street = World.SpawnActorDeferred<ASLStreetBlock>(ASLStreetBlock::StaticClass(), Origin);
	if (Street == nullptr)
	{
		OutProblem = TEXT("Der Editor legt keinen Actor an");
		return nullptr;
	}
	Street->SetWithRoad(bWithRoad);
	Street->FinishSpawning(Origin);
	Street->SetActorLabel(TEXT("Street_") + Name);
	Street->SetFolderPath(Folder);

	for (int32 Index = 0; Index < Buildings.Num(); ++Index)
	{
		const FTransform BuildingPlace = Places[Index] * Origin;
		ASLBuilding* const Building = World.SpawnActorDeferred<ASLBuilding>(ASLBuilding::StaticClass(), BuildingPlace);
		if (Building == nullptr)
		{
			OutProblem = TEXT("Der Editor legt nicht alle Gebaeude an. Mit Strg+Z rueckgaengig machen");
			return nullptr;
		}
		Building->SetBuildingDef(Buildings[Index]);
		Building->FinishSpawning(BuildingPlace);
		// Aus Building.PH_01 wird Building_PH_01.
		Building->SetActorLabel(Buildings[Index]->Id.ToString().Replace(TEXT("."), TEXT("_")));
		Building->SetFolderPath(Folder);
	}
	return Street;
}
