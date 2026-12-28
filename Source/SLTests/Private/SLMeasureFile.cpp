#include "SLMeasureFile.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SLLog.h"

FSLMeasureFile::FSLMeasureFile(const FString& Folder, const FString& Name)
	: FileName(GetFolder(Folder) / Name + TEXT(".csv"))
{
	Lines.Add(TEXT("Messwert;Wert;Einheit;Von;Bis;Ergebnis"));
}

FString FSLMeasureFile::GetFolder(const FString& Folder)
{
	return FPaths::ProjectSavedDir() / TEXT("Messwerte") / Folder;
}

bool FSLMeasureFile::Add(const FString& What, double Value, const FString& Unit, double Min, double Max)
{
	const bool bOk = Value >= Min && Value <= Max;
	const TCHAR* const Verdict = bOk ? TEXT("ok") : TEXT("daneben");
	Lines.Add(FString::Join(TArray<FString>{ What, ToCsvNumber(Value), Unit, ToCsvNumber(Min), ToCsvNumber(Max), Verdict }, TEXT(";")));
	return bOk;
}

bool FSLMeasureFile::Save() const
{
	if (!FFileHelper::SaveStringArrayToFile(Lines, *FileName, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogSLTests, Error, TEXT("Messwerte nicht gespeichert: %s"), *FileName);
		return false;
	}
	UE_LOG(LogSLTests, Display, TEXT("Messwerte: %s"), *FileName);
	return true;
}

FString FSLMeasureFile::ToCsvNumber(double Value)
{
	return FString::Printf(TEXT("%.3f"), Value).Replace(TEXT("."), TEXT(","));
}
