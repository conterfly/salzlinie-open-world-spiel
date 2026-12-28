#include "SLFunctionalTest.h"

#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interfaces/SLStreaming.h"
#include "Interfaces/SLWeather.h"
#include "SLMeasureFile.h"
#include "SLServices.h"
#include "SLSkyRig.h"
#include "SLTestConditions.h"
#include "SLWorldClockSubsystem.h"

ASLFunctionalTest::ASLFunctionalTest()
{
	// Beim ersten Start entstehen Shader. Das kann dauern und ist kein Fehler.
	PreparationTimeLimit = 1800.0f;
}

void ASLFunctionalTest::AddMeasurement(const FString& What, float Value, const FString& Unit, float Min, float Max)
{
	if (!Measurements.IsValid())
	{
		Measurements = MakeShared<FSLMeasureFile>(UWorld::RemovePIEPrefix(GetWorld()->GetMapName()), GetActorNameOrLabel());
	}
	const bool bOk = Measurements->Add(What, Value, Unit, Min, Max);
	OutOfRangeCount += bOk ? 0 : 1;
	const FString Text = FString::Printf(TEXT("%s: %.3f %s, erlaubt %.3f bis %.3f"), *What, Value, *Unit, Min, Max);
	if (bOk)
	{
		AddInfo(Text);
	}
	else
	{
		AddError(Text);
	}
}

void ASLFunctionalTest::PrepareTest()
{
	Measurements.Reset();
	OutOfRangeCount = 0;
	// Zählt ab dem Beginn des Automation Tests, enthält also auch den Start des Spiels im Editor.
	if (const double LoadSec = FSLTestConditions::GetTestSec(); LoadSec > 0.0)
	{
		AddMeasurement(TEXT("Karte geladen"), static_cast<float>(LoadSec), TEXT("s"), 0.0f, static_cast<float>(MaxMapLoadSec));
	}

	FSLTestConditions::SeedRandom(SeedNumber);
	if (USLWorldClockSubsystem* const Clock = GetWorld()->GetSubsystem<USLWorldClockSubsystem>())
	{
		Clock->AdvanceToHour(StartHour);
	}
	USLServices::Find<ISLWeather>(this)->RequestWeather(Weather, /*TransitionSec*/ 0.0f);
	Super::PrepareTest();
}

bool ASLFunctionalTest::IsReady_Implementation()
{
	return Super::IsReady_Implementation() && !FSLTestConditions::AreAssetsCompiling() && USLServices::Find<ISLStreaming>(this)->IsReady(GetActorLocation());
}

void ASLFunctionalTest::StartTest()
{
	CheckMap();
	Super::StartTest();
	if (bOnlyCheckMap)
	{
		FinishTest(EFunctionalTestResult::Succeeded, FString());
	}
}

void ASLFunctionalTest::FinishTest(EFunctionalTestResult TestResult, const FString& Message)
{
	if (IsRunning() && Measurements.IsValid())
	{
		Measurements->Save();
	}
	if (TestResult == EFunctionalTestResult::Succeeded && OutOfRangeCount > 0)
	{
		Super::FinishTest(EFunctionalTestResult::Failed, FString::Printf(TEXT("%d Messwerte ausserhalb der Grenzen. %s"), OutOfRangeCount, *Message));
		return;
	}
	Super::FinishTest(TestResult, Message);
}

void ASLFunctionalTest::CheckMap()
{
	constexpr double SearchDepthCm = 500.0;
	const FVector From = GetActorLocation() + FVector(0.0, 0.0, 10.0);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLTestFloor), /*bTraceComplex*/ false, this);
	AssertTrue(GetWorld()->LineTraceTestByChannel(From, From - FVector(0.0, 0.0, SearchDepthCm), ECC_Pawn, Params), TEXT("Boden unter dem Test"), this);
	AssertTrue(TActorIterator<ASLSkyRig>(GetWorld()) ? true : false, TEXT("BP_SkyRig in der Karte"), this);
}
