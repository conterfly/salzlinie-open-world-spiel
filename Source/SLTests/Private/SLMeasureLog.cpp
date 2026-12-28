#include "SLMeasureLog.h"

#include "Misc/AutomationTest.h"

FSLMeasureLog::FSLMeasureLog(FAutomationTestBase& InTest, const TCHAR* Folder, const TCHAR* Name)
	: Test(InTest)
	, File(Folder, Name)
{
}

FSLMeasureLog::~FSLMeasureLog()
{
	// Misslingt das Speichern, macht die Fehlermeldung im Log den Test rot.
	File.Save();
}

void FSLMeasureLog::AddTarget(const FString& What, double Value, const TCHAR* Unit, double Target, double Tolerance01)
{
	AddRange(What, Value, Unit, Target * (1.0 - Tolerance01), Target * (1.0 + Tolerance01));
}

void FSLMeasureLog::AddRange(const FString& What, double Value, const TCHAR* Unit, double Min, double Max)
{
	const bool bOk = File.Add(What, Value, Unit, Min, Max);
	Test.TestTrue(FString::Printf(TEXT("%s: %.3f %s, erlaubt %.3f bis %.3f"), *What, Value, Unit, Min, Max), bOk);
}
