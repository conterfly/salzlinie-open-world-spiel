#include "SLTestMapTool.h"

#if WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"
#include "SLFunctionalTest.h"
#include "SLLightAssets.h"
#include "SLLightTool.h"
#include "SLMapTool.h"

namespace
{
	void RunCreateTestMap(const TArray<FString>& Arguments)
	{
		USLMapTool::RunCommand(FSLTestMapTool::MapPackageName, Arguments, [](FString& OutProblem)
		{
			return USLMapTool::CreateNew(FSLTestMapTool::MapPackageName, /*bPartitioned*/ false, &FSLTestMapTool::Fill, OutProblem);
		});
	}

	const FAutoConsoleCommand CreateTestMapCommand(
		TEXT("sl.Map.CreateTest"),
		TEXT("Legt L_Test_Template mit Boden, Licht und Funktionstest an, wenn es sie noch nicht gibt. Quit beendet danach den Editor"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&RunCreateTestMap));

	/** Würfel der Engine mit 1 m Kante, auf 100 x 100 x 1 m gezogen. Die Oberseite liegt bei Höhe 0. */
	bool AddFloor(UWorld& World)
	{
		constexpr double SizeM = 100.0;
		UStaticMesh* const Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		AStaticMeshActor* const Floor = World.SpawnActor<AStaticMeshActor>(FVector(0.0, 0.0, -50.0), FRotator::ZeroRotator);
		if (Cube == nullptr || Floor == nullptr)
		{
			return false;
		}
		Floor->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Floor->SetActorScale3D(FVector(SizeM, SizeM, 1.0));
		Floor->SetActorLabel(TEXT("Boden"));
		return true;
	}
}

bool FSLTestMapTool::Fill(UWorld& World, FString& OutProblem)
{
	UClass* const SkyRigClass = FSLLightAssets::LoadSkyRigClass();
	if (SkyRigClass == nullptr)
	{
		OutProblem = TEXT("BP_SkyRig fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");
		return false;
	}
	if (!USLLightTool::SetUp(World, *SkyRigClass, OutProblem))
	{
		return false;
	}

	// Der Startplatz steht abseits, damit die Figur nicht im Test steht.
	APlayerStart* const Start = World.SpawnActor<APlayerStart>(FVector(-1000.0, 0.0, 103.0), FRotator::ZeroRotator);
	ASLFunctionalTest* const Test = World.SpawnActor<ASLFunctionalTest>();
	if (!AddFloor(World) || Start == nullptr || Test == nullptr)
	{
		OutProblem = TEXT("Der Editor legt keinen Actor an");
		return false;
	}
	Test->SetActorLabel(TEXT("FT_Vorlage"));
	return true;
}

#endif
