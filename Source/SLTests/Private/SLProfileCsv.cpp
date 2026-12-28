#include "SLProfileCsv.h"

bool FSLProfileCsv::ReadGpuMs(const TArray<FString>& Lines, const TCHAR* Part, double& OutMeanMs)
{
	return ReadMean(Lines, [Part](const FString& Name) { return Name.StartsWith(TEXT("GPU/")) && Name.Contains(Part); }, OutMeanMs);
}

bool FSLProfileCsv::ReadColumn(const TArray<FString>& Lines, const TCHAR* Name, double& OutMean)
{
	return ReadMean(Lines, [Name](const FString& Column) { return Column == Name; }, OutMean);
}

bool FSLProfileCsv::ReadMean(const TArray<FString>& Lines, TFunctionRef<bool(const FString&)> IsWanted, double& OutMean)
{
	OutMean = 0.0;

	// Der Profiler schreibt die Kopfzeile am Ende noch einmal. Nur diese kennt alle Spalten.
	const TCHAR* const HeaderStart = TEXT("EVENTS");
	const int32 HeaderLine = Lines.FindLastByPredicate([HeaderStart](const FString& Line) { return Line.StartsWith(HeaderStart); });
	if (HeaderLine == INDEX_NONE)
	{
		return false;
	}
	TArray<FString> Names;
	Lines[HeaderLine].ParseIntoArray(Names, TEXT(","), /*InCullEmpty*/ false);
	TArray<int32> Columns;
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		if (IsWanted(Names[Index]))
		{
			Columns.Add(Index);
		}
	}

	int32 FrameCount = 0;
	double Sum = 0.0;
	for (int32 Line = 0; Line < HeaderLine; ++Line)
	{
		if (Lines[Line].IsEmpty() || Lines[Line].StartsWith(HeaderStart))
		{
			continue;
		}
		TArray<FString> Values;
		Lines[Line].ParseIntoArray(Values, TEXT(","), /*InCullEmpty*/ false);
		for (const int32 Column : Columns)
		{
			// Frühe Zeilen sind kürzer, weil es die Spalte dort noch nicht gab.
			Sum += Values.IsValidIndex(Column) ? FCString::Atod(*Values[Column]) : 0.0;
		}
		++FrameCount;
	}
	if (Columns.IsEmpty() || FrameCount == 0)
	{
		return false;
	}
	OutMean = Sum / FrameCount;
	return true;
}
