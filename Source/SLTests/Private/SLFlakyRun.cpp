#include "SLFlakyRun.h"

#if WITH_SL_DEBUG && WITH_DEV_AUTOMATION_TESTS

#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "SLLog.h"
#include "SLMeasureFile.h"

namespace
{
	/** Gehört hierher, damit der Lauf ohne Besitzer weiterlebt. Nach dem letzten Test leer. */
	TSharedPtr<FSLFlakyRun> ActiveRun;

	void RunRepeat(const TArray<FString>& Arguments)
	{
		const FString Filter = Arguments.IsValidIndex(0) ? Arguments[0] : TEXT("SL.");
		const int32 RunCount = Arguments.IsValidIndex(1) ? FCString::Atoi(*Arguments[1]) : FSLFlakyDetector::DefaultRunCount;
		FSLFlakyRun::Start(Filter, FMath::Clamp(RunCount, 1, 1000), Arguments.Contains(TEXT("Quit")));
	}

	const FAutoConsoleCommand RepeatCommand(
		TEXT("sl.Test.Repeat"),
		TEXT("Startet jeden Test mit diesem Namensanfang mehrmals und meldet wackelnde Tests. Beispiel: sl.Test.Repeat SL.Core 50"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&RunRepeat));
}

bool FSLFlakyRun::Start(const FString& Filter, int32 InRunCount, bool bInQuit)
{
	FAutomationTestFramework& Framework = FAutomationTestFramework::Get();
	if (ActiveRun.IsValid() || GIsAutomationTesting)
	{
		UE_LOG(LogSLTests, Error, TEXT("Es laufen schon Tests, bitte warten"));
		return false;
	}

	const TSharedRef<FSLFlakyRun> NewRun = MakeShared<FSLFlakyRun>();
	NewRun->RunCount = InRunCount;
	NewRun->bQuit = bInQuit;
	Framework.SetRequestedTestFilter(EAutomationTestFlags::ProductFilter);
	TArray<FAutomationTestInfo> Tests;
	Framework.GetValidTestNames(Tests);
	for (const FAutomationTestInfo& Test : Tests)
	{
		if (Test.GetDisplayName().StartsWith(Filter))
		{
			FEntry& Entry = NewRun->Entries.AddDefaulted_GetRef();
			Entry.DisplayName = Test.GetDisplayName();
			Entry.TestName = Test.GetTestName();
			Entry.FullPath = Test.GetFullTestPath();
		}
	}
	UE_LOG(LogSLTests, Display, TEXT("%d Tests ab %s, je %d Laeufe"), NewRun->Entries.Num(), *Filter, InRunCount);
	if (NewRun->Entries.IsEmpty() && !bInQuit)
	{
		return false;
	}
	ActiveRun = NewRun;
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(NewRun, &FSLFlakyRun::HandleTicker));
	return true;
}

bool FSLFlakyRun::HandleTicker(float DeltaSec)
{
	FAutomationTestFramework& Framework = FAutomationTestFramework::Get();
	if (bTestRunning)
	{
		if (Framework.ExecuteLatentCommands())
		{
			FinishTest();
		}
		return true;
	}
	if (EntryIndex < Entries.Num())
	{
		const FEntry& Entry = Entries[EntryIndex];
		Framework.StartTestByName(Entry.TestName, /*InRoleIndex*/ 0, Entry.FullPath);
		bTestRunning = GIsAutomationTesting;
		if (!bTestRunning)
		{
			AddRun(/*bGood*/ false, TEXT("Der Editor startet den Test nicht"));
		}
		return true;
	}

	SaveResult();
	const bool bQuitNow = bQuit;
	// Löscht dieses Objekt, danach nichts mehr davon benutzen.
	ActiveRun.Reset();
	if (bQuitNow)
	{
		FPlatformMisc::RequestExitWithStatus(/*Force*/ false, 0, TEXT("sl.Test.Repeat"));
	}
	return false;
}

void FSLFlakyRun::FinishTest()
{
	FAutomationTestExecutionInfo Info;
	const bool bGood = FAutomationTestFramework::Get().StopTest(Info);
	bTestRunning = false;

	FString Message;
	for (const FAutomationExecutionEntry& Line : Info.GetEntries())
	{
		if (Line.Event.Type == EAutomationEventType::Error)
		{
			Message = Line.Event.Message;
			break;
		}
	}
	AddRun(bGood, Message);
}

void FSLFlakyRun::AddRun(bool bGood, const FString& Message)
{
	FEntry& Entry = Entries[EntryIndex];
	Entry.Detector.AddRun(bGood, Message);
	if (Entry.Detector.GetRunCount() >= RunCount)
	{
		UE_LOG(LogSLTests, Display, TEXT("%s: %s, %d von %d Laeufen rot"),
			*Entry.DisplayName, Entry.Detector.GetVerdictName(), Entry.Detector.GetFailureCount(), RunCount);
		++EntryIndex;
	}
}

void FSLFlakyRun::SaveResult() const
{
	TArray<FString> Lines = { TEXT("Test;Laeufe;Fehler;Urteil;Meldung") };
	for (const FEntry& Entry : Entries)
	{
		// Semikolon und Zeilenumbruch trennen Spalten und Zeilen.
		const FString Message = Entry.Detector.GetMessage().Replace(TEXT(";"), TEXT(",")).Replace(LINE_TERMINATOR, TEXT(" ")).Replace(TEXT("\n"), TEXT(" "));
		Lines.Add(FString::Printf(TEXT("%s;%d;%d;%s;%s"), *Entry.DisplayName, Entry.Detector.GetRunCount(), Entry.Detector.GetFailureCount(),
			Entry.Detector.GetVerdictName(), *Message));
	}
	const FString FileName = FSLMeasureFile::GetFolder(TEXT("008_Automatische-Tests")) / TEXT("Wiederholungen.csv");
	if (FFileHelper::SaveStringArrayToFile(Lines, *FileName, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogSLTests, Display, TEXT("Wiederholungen fertig: %s"), *FileName);
	}
	else
	{
		UE_LOG(LogSLTests, Error, TEXT("Nicht gespeichert: %s"), *FileName);
	}
}

#endif
