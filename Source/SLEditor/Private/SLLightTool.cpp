#include "SLLightTool.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "ScopedTransaction.h"
#include "SLLightAssets.h"
#include "SLLog.h"
#include "SLPostProcessBase.h"
#include "SLSkyRig.h"

namespace
{
	const TCHAR* const FolderName = TEXT("Light_M1");

	void RunSetUp(UWorld* World)
	{
		if (World == nullptr || World->WorldType != EWorldType::Editor)
		{
			UE_LOG(LogSLEditor, Error, TEXT("Nur im Editor und bei beendetem Spieltest moeglich"));
			return;
		}
		UClass* const SkyRigClass = FSLLightAssets::LoadSkyRigClass();
		FString Problem = TEXT("BP_SkyRig fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");
		if (SkyRigClass == nullptr || !USLLightTool::SetUp(*World, *SkyRigClass, Problem))
		{
			UE_LOG(LogSLEditor, Error, TEXT("Beleuchtung nicht angelegt: %s"), *Problem);
			return;
		}
		UE_LOG(LogSLEditor, Display, TEXT("Beleuchtung steht in %s. Jetzt File > Save All"), *World->GetMapName());
	}

	const FAutoConsoleCommandWithWorld SetUpCommand(
		TEXT("sl.Light.Setup"),
		TEXT("Stellt BP_SkyRig und PostProcessBase in die geoeffnete Karte"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunSetUp));

	bool IsForeignLight(const AActor& Actor)
	{
		UClass* const LightClasses[] =
		{
			UDirectionalLightComponent::StaticClass(), USkyLightComponent::StaticClass(), USkyAtmosphereComponent::StaticClass(),
			UExponentialHeightFogComponent::StaticClass(), UVolumetricCloudComponent::StaticClass()
		};
		for (UClass* const Class : LightClasses)
		{
			if (Actor.FindComponentByClass(Class) != nullptr)
			{
				return true;
			}
		}
		// Die Vorlage „Open World“ hat zusätzlich eine Kugel als Himmel, die unsere Atmosphäre verdecken würde.
		return Actor.GetActorLabel().Contains(TEXT("SkySphere")) || Actor.GetActorLabel().Contains(TEXT("Sky_Sphere"));
	}

	template <typename ActorType>
	bool SpawnOnce(UWorld& World, UClass* Class, const TCHAR* Label)
	{
		if (TActorIterator<ActorType>(&World))
		{
			return true;
		}
		ActorType* const Actor = World.SpawnActor<ActorType>(Class, FVector::ZeroVector, FRotator::ZeroRotator);
		if (Actor == nullptr)
		{
			return false;
		}
		Actor->SetActorLabel(Label);
		Actor->SetFolderPath(FolderName);
		return true;
	}
}

TArray<FString> USLLightTool::FindForeignLights(UWorld& World)
{
	TArray<FString> Names;
	for (TActorIterator<AActor> It(&World); It; ++It)
	{
		if (!It->IsA<ASLSkyRig>() && IsForeignLight(**It))
		{
			Names.Add(It->GetActorLabel());
		}
	}
	return Names;
}

bool USLLightTool::SetUp(UWorld& World, UClass& SkyRigClass, FString& OutProblem)
{
	const TArray<FString> Foreign = FindForeignLights(World);
	if (!Foreign.IsEmpty())
	{
		OutProblem = FString::Printf(TEXT("Zuerst im Outliner loeschen, dann den Befehl wiederholen: %s"), *FString::Join(Foreign, TEXT(", ")));
		return false;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("SLEditor", "SetUpLight", "Beleuchtung anlegen"));
	if (!SpawnOnce<ASLSkyRig>(World, &SkyRigClass, TEXT("BP_SkyRig")) || !SpawnOnce<ASLPostProcessBase>(World, ASLPostProcessBase::StaticClass(), TEXT("PostProcessBase")))
	{
		OutProblem = TEXT("Der Editor legt keinen Actor an");
		return false;
	}
	return true;
}
