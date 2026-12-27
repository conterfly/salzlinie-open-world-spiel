#include "SLMeasureLog.h"

#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SLLog.h"

namespace
{
	/** Komma wie in allen CSV-Dateien des Projekts. */
	FString ToCsvNumber(double Value)
	{
		return FString::Printf(TEXT("%.3f"), Value).Replace(TEXT("."), TEXT(","));
	}
}

FSLMeasureLog::FSLMeasureLog(FAutomationTestBase& InTest, const TCHAR* Folder, const TCHAR* Name)
	: Test(InTest)
	, FileName(FPaths::ProjectSavedDir() / TEXT("Messwerte") / Folder / FString(Name) + TEXT(".csv"))
{
	Lines.Add(TEXT("Messwert;Wert;Einheit;Von;Bis;Ergebnis"));
}

FSLMeasureLog::~FSLMeasureLog()
{
	if (FFileHelper::SaveStringArrayToFile(Lines, *FileName, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogSLTests, Display, TEXT("Messwerte: %s"), *FileName);
	}
	else
	{
		Test.AddError(FString::Printf(TEXT("Messwerte nicht gespeichert: %s"), *FileName));
	}
}

void FSLMeasureLog::AddTarget(const FString& What, double Value, const TCHAR* Unit, double Target, double Tolerance01)
{
	AddRange(What, Value, Unit, Target * (1.0 - Tolerance01), Target * (1.0 + Tolerance01));
}

void FSLMeasureLog::AddRange(const FString& What, double Value, const TCHAR* Unit, double Min, double Max)
{
	const bool bOk = Value >= Min && Value <= Max;
	Lines.Add(FString::Join(TArray<FString>{ What, ToCsvNumber(Value), Unit, ToCsvNumber(Min), ToCsvNumber(Max), bOk ? TEXT("ok") : TEXT("daneben") }, TEXT(";")));
	Test.TestTrue(FString::Printf(TEXT("%s: %.3f %s, erlaubt %.3f bis %.3f"), *What, Value, Unit, Min, Max), bOk);
}
