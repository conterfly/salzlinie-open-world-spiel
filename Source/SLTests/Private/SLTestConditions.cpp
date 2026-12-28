#include "SLTestConditions.h"

#include "AssetCompilingManager.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"

namespace
{
	/** Beginn des laufenden Tests, 0 ohne Test. */
	double TestStartSec = 0.0;

	bool IsOwnTest(const FAutomationTestBase* Test)
	{
		if (Test == nullptr)
		{
			return false;
		}
		// Unter dem zweiten Namen laufen die Funktionstests in den Karten des Projekts.
		const FString Name = Test->GetBeautifiedTestName();
		return Name.StartsWith(TEXT("SL.")) || Name.StartsWith(TEXT("Project.Functional Tests"));
	}

	/** Karte des laufenden Spiels, sonst die im Editor geöffnete. */
	FString FindMapName()
	{
		FString Name;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			const UWorld* const World = Context.World();
			const bool bGame = Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE;
			if (World != nullptr && (bGame || (Context.WorldType == EWorldType::Editor && Name.IsEmpty())))
			{
				Name = UWorld::RemovePIEPrefix(World->GetMapName());
			}
		}
		return Name;
	}
}

void FSLTestConditions::SeedRandom(int32 Seed)
{
	FMath::RandInit(Seed);
	FMath::SRandInit(Seed);
}

double FSLTestConditions::GetTestSec()
{
	return TestStartSec > 0.0 ? FPlatformTime::Seconds() - TestStartSec : 0.0;
}

bool FSLTestConditions::AreAssetsCompiling()
{
	return FAssetCompilingManager::Get().GetNumRemainingAssets() > 0;
}

void FSLTestConditions::Register()
{
	FAutomationTestFramework& Framework = FAutomationTestFramework::Get();
	StartHandle = Framework.OnTestStartEvent.AddRaw(this, &FSLTestConditions::HandleTestStart);
	EndHandle = Framework.OnTestEndEvent.AddRaw(this, &FSLTestConditions::HandleTestEnd);
}

void FSLTestConditions::Unregister()
{
	FAutomationTestFramework& Framework = FAutomationTestFramework::Get();
	Framework.OnTestStartEvent.Remove(StartHandle);
	Framework.OnTestEndEvent.Remove(EndHandle);
}

void FSLTestConditions::HandleTestStart(FAutomationTestBase* Test)
{
	TestStartSec = FPlatformTime::Seconds();
	if (!IsOwnTest(Test))
	{
		return;
	}
	SeedRandom();
	if (GIsEditor)
	{
		// Im Spiel laufen die Leistungsmessungen, die brauchen die echte Bildzeit.
		bFixedFrames = true;
		bOldFixedFrames = FApp::UseFixedTimeStep();
		OldFrameSec = FApp::GetFixedDeltaTime();
		FApp::SetFixedDeltaTime(FrameSec);
		FApp::SetUseFixedTimeStep(true);
	}
}

void FSLTestConditions::HandleTestEnd(FAutomationTestBase* Test)
{
	TestStartSec = 0.0;
	if (bFixedFrames)
	{
		bFixedFrames = false;
		FApp::SetUseFixedTimeStep(bOldFixedFrames);
		FApp::SetFixedDeltaTime(OldFrameSec);
	}
	if (IsOwnTest(Test))
	{
		Test->AddInfo(FString::Printf(TEXT("Karte: %s"), *FindMapName()));
	}
}
