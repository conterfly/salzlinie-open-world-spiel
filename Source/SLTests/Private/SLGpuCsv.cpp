#include "SLGpuCsv.h"

bool FSLGpuCsv::ReadMeanMs(const TArray<FString>& Lines, const TCHAR* Part, double& OutMeanMs)
{
	OutMeanMs = 0.0;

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
		if (Names[Index].StartsWith(TEXT("GPU/")) && Names[Index].Contains(Part))
		{
			Columns.Add(Index);
		}
	}

	int32 FrameCount = 0;
	double SumMs = 0.0;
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
			SumMs += Values.IsValidIndex(Column) ? FCString::Atod(*Values[Column]) : 0.0;
		}
		++FrameCount;
	}
	if (Columns.IsEmpty() || FrameCount == 0)
	{
		return false;
	}
	OutMeanMs = SumMs / FrameCount;
	return true;
}
