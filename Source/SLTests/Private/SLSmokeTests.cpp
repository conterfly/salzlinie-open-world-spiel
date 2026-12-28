// Rauchtests für Modul 001 (Projekt). Start über Tools/Test.ps1.

#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
#include "Engine/World.h"
#include "FileHelpers.h"
#include "SLMapTool.h"
#include "UObject/Package.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLModulesLoadedTest,
	"SL.Core.001.ModulesLoaded",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLModulesLoadedTest::RunTest(const FString& Parameters)
{
	const TCHAR* const ModuleNames[] =
	{
		TEXT("SLCore"), TEXT("SLWorld"), TEXT("SLRender"), TEXT("SLCharacter"), TEXT("SLVehicle"),
		TEXT("SLAI"), TEXT("SLLaw"), TEXT("SLCombat"), TEXT("SLEconomy"), TEXT("SLStory"),
		TEXT("SLAudio"), TEXT("SLUI"), TEXT("SLTests"), TEXT("SLEditor")
	};

	for (const TCHAR* const ModuleName : ModuleNames)
	{
		TestTrue(
			FString::Printf(TEXT("Modul %s ist geladen"), ModuleName),
			FModuleManager::Get().IsModuleLoaded(FName(ModuleName)));
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLPluginsEnabledTest,
	"SL.Core.001.PluginsEnabled",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLPluginsEnabledTest::RunTest(const FString& Parameters)
{
	// Gleiche Liste wie in Salzlinie.uproject. [PRÜFEN: genaue Namen in 5.9]
	const TCHAR* const PluginNames[] =
	{
		TEXT("GameplayAbilities"), TEXT("EnhancedInput"), TEXT("StateTree"), TEXT("GameplayStateTree"),
		TEXT("SmartObjects"), TEXT("ZoneGraph"), TEXT("MassGameplay"), TEXT("PoseSearch"),
		TEXT("ChaosVehiclesPlugin"), TEXT("MotionWarping"), TEXT("PCG"), TEXT("HairStrands"),
		TEXT("Niagara"), TEXT("Metasound"), TEXT("CommonUI"), TEXT("DataValidation"),
		TEXT("FunctionalTestingEditor"), TEXT("CQTest")
	};

	for (const TCHAR* const PluginName : PluginNames)
	{
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(PluginName);
		if (!Plugin.IsValid())
		{
			AddError(FString::Printf(TEXT("Plugin %s gibt es in dieser Engine nicht"), PluginName));
			continue;
		}

		TestTrue(FString::Printf(TEXT("Plugin %s ist aktiv"), PluginName), Plugin->IsEnabled());
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLRendererConfigTest,
	"SL.Core.001.RendererConfig",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRendererConfigTest::RunTest(const FString& Parameters)
{
	struct FExpectedSetting
	{
		const TCHAR* Feature;
		const TCHAR* CVarName;
		int32 RequiredValue;
	};

	// Alle 6 Renderer-Funktionen aus Modul 001. Fehlt ein CVar-Name in 5.9, meldet der Test ihn.
	const FExpectedSetting Settings[] =
	{
		{ TEXT("Lumen GI"), TEXT("r.DynamicGlobalIlluminationMethod"), 1 },
		{ TEXT("Lumen Reflexionen"), TEXT("r.ReflectionMethod"), 1 },
		{ TEXT("Hardware-Raytracing"), TEXT("r.RayTracing"), 1 },
		{ TEXT("Lumen mit Hardware-Raytracing"), TEXT("r.Lumen.HardwareRayTracing"), 1 },
		{ TEXT("Virtual Shadow Maps"), TEXT("r.Shadow.Virtual.Enable"), 1 },
		{ TEXT("MegaLights"), TEXT("r.MegaLights.EnableForProject"), 1 },
		{ TEXT("Substrate"), TEXT("r.Substrate"), 1 },
		{ TEXT("TSR"), TEXT("r.AntiAliasingMethod"), 4 }
	};

	// In der ini steht je nach Einstellung „True“ oder eine Zahl.
	const auto ParseSetting = [](const FString& Value) -> int32
	{
		if (Value.Equals(TEXT("True"), ESearchCase::IgnoreCase))
		{
			return 1;
		}
		if (Value.Equals(TEXT("False"), ESearchCase::IgnoreCase))
		{
			return 0;
		}
		return FCString::Atoi(*Value);
	};

	for (const FExpectedSetting& Setting : Settings)
	{
		FString ConfigText;
		if (!GConfig->GetString(TEXT("/Script/Engine.RendererSettings"), Setting.CVarName, ConfigText, GEngineIni))
		{
			AddError(FString::Printf(TEXT("%s: %s fehlt in DefaultEngine.ini"), Setting.Feature, Setting.CVarName));
			continue;
		}

		const int32 ConfigValue = ParseSetting(ConfigText);
		TestEqual(FString::Printf(TEXT("%s: ini-Wert von %s"), Setting.Feature, Setting.CVarName), ConfigValue, Setting.RequiredValue);

		const IConsoleVariable* const CVar = IConsoleManager::Get().FindConsoleVariable(Setting.CVarName);
		if (CVar == nullptr)
		{
			AddError(FString::Printf(TEXT("%s: CVar %s gibt es in dieser Engine nicht"), Setting.Feature, Setting.CVarName));
			continue;
		}

		TestEqual(FString::Printf(TEXT("%s: CVar %s entspricht der ini"), Setting.Feature, Setting.CVarName), CVar->GetInt(), ConfigValue);
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLMapLoadsTest,
	"SL.Core.001.MapLoads",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLMapLoadsTest::RunTest(const FString& Parameters)
{
	const FString MapPackage = USLMapTool::MapPackageName;
	constexpr double MaxLoadTimeSec = 10.0;

	if (!FPackageName::DoesPackageExist(MapPackage))
	{
		AddError(TEXT("L_M1 fehlt. Editor schliessen und Tools/CreateMap.ps1 ausfuehren"));
		return false;
	}

	const FString MapFile = FPackageName::LongPackageNameToFilename(MapPackage, FPackageName::GetMapPackageExtension());

	// Fehler im Log während des Ladens zählt das Testsystem selbst als Testfehler.
	const double StartTimeSec = FPlatformTime::Seconds();
	UWorld* const World = UEditorLoadingAndSavingUtils::LoadMap(MapFile);
	const double LoadTimeSec = FPlatformTime::Seconds() - StartTimeSec;

	if (!TestNotNull(TEXT("L_M1 wurde geladen"), World))
	{
		return false;
	}

	TestEqual(TEXT("Geladene Karte"), World->GetOutermost()->GetName(), MapPackage);
	TestTrue(
		FString::Printf(TEXT("Ladezeit %.2f s liegt unter %.0f s"), LoadTimeSec, MaxLoadTimeSec),
		LoadTimeSec < MaxLoadTimeSec);
	AddInfo(FString::Printf(TEXT("Ladezeit L_M1: %.2f s"), LoadTimeSec));

	for (const FString& Problem : USLMapTool::FindProblems(*World))
	{
		AddError(Problem);
	}

	return !HasAnyErrors();
}

#if PLATFORM_WINDOWS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLBuildScriptFailsTest,
	"SL.Core.001.BuildScriptFails",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLBuildScriptFailsTest::RunTest(const FString& Parameters)
{
	const FString ProjectDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
	const FString ScriptFile = FPaths::Combine(ProjectDir, TEXT("Tools"), TEXT("Build.ps1"));
	const FString ProbeProject = FPaths::Combine(ProjectDir, TEXT("Tools"), TEXT("BuildProbe"), TEXT("BuildProbe.uproject"));
	const FString LogFile = FPaths::Combine(ProjectDir, TEXT("Saved"), TEXT("Logs"), TEXT("Build"), TEXT("BuildProbe.log"));

	FString EngineRoot = FPaths::ConvertRelativePathToFull(FPaths::RootDir());
	EngineRoot.RemoveFromEnd(TEXT("/"));

	// Altes Protokoll entfernen, sonst könnte der Test eine frühere Fehlerzeile finden.
	IFileManager::Get().Delete(*LogFile, /*RequireExists*/ false, /*EvenReadOnly*/ true, /*Quiet*/ true);

	const FString Arguments = FString::Printf(
		TEXT("-NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"%s\" -Engine \"%s\" -Project \"%s\" -Target BuildProbe -LogFile \"%s\""),
		*ScriptFile, *EngineRoot, *ProbeProject, *LogFile);

	int32 ExitCode = INDEX_NONE;
	FString StdOut;
	FString StdErr;
	if (!FPlatformProcess::ExecProcess(TEXT("powershell.exe"), *Arguments, &ExitCode, &StdOut, &StdErr))
	{
		AddError(TEXT("powershell.exe konnte nicht gestartet werden"));
		return false;
	}

	TestEqual(TEXT("Exitcode von Build.ps1 bei Syntaxfehler"), ExitCode, 1);

	TArray<FString> LogLines;
	if (!FFileHelper::LoadFileToStringArray(LogLines, *LogFile))
	{
		AddError(FString::Printf(TEXT("Protokoll fehlt: %s"), *LogFile));
		return false;
	}

	// Exitcode 1 allein reicht nicht: Auch ein falscher Engine-Pfad liefert 1. Die Zeile muss aus der Probe stammen.
	const bool bFoundErrorLine = LogLines.ContainsByPredicate([](const FString& Line)
	{
		return Line.Contains(TEXT("BuildProbe.cpp")) && Line.Contains(TEXT("error"));
	});
	TestTrue(FString::Printf(TEXT("Fehlerzeile zu BuildProbe.cpp steht in %s"), *LogFile), bFoundErrorLine);

	return !HasAnyErrors();
}

#endif // PLATFORM_WINDOWS

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
