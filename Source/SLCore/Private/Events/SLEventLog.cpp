#include "Events/SLEventLog.h"

#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SLLog.h"
#include "UObject/Class.h"
#include "UObject/PropertyPortFlags.h"

namespace
{
	const TCHAR* GetPriorityName(ESLEventPriority Priority)
	{
		switch (Priority)
		{
		case ESLEventPriority::Immediate: return TEXT("Immediate");
		case ESLEventPriority::Normal: return TEXT("Normal");
		case ESLEventPriority::Low: return TEXT("Low");
		default: return TEXT("?");
		}
	}

	FString ToCsvNumber(double Value, int32 DigitCount)
	{
		return FString::Printf(TEXT("%.*f"), DigitCount, Value).Replace(TEXT("."), TEXT(","));
	}
}

void FSLEventLog::Reset(int32 InCapacity)
{
	Entries.Empty();
	Capacity = FMath::Max(0, InCapacity);
	Oldest = 0;
	// Gleich in voller Größe, sonst wandert der ganze Ring beim Wachsen mitten im Spiel.
	Entries.Reserve(Capacity);
}

FSLEventEnvelope& FSLEventLog::AddSlot()
{
	check(IsEnabled());
	if (Entries.Num() < Capacity)
	{
		return Entries.AddDefaulted_GetRef();
	}
	FSLEventEnvelope& Slot = Entries[Oldest];
	Slot = FSLEventEnvelope();
	Oldest = (Oldest + 1) % Capacity;
	return Slot;
}

void FSLEventLog::Visit(TFunctionRef<void(FSLEventEnvelope&)> Visitor)
{
	for (int32 Index = 0; Index < Entries.Num(); ++Index)
	{
		Visitor(Entries[(Oldest + Index) % Entries.Num()]);
	}
}

FString FSLEventLog::GetPayloadText(FSLEventEnvelope& Event)
{
	FString Text;
	if (Event.Payload.IsValid())
	{
		// ExportText liest die Namen der Objekte, zerstörte müssen vorher weg.
		Event.DropLostObjects();
		Event.Payload.GetScriptStruct()->ExportText(Text, Event.Payload.GetMemory(), nullptr, nullptr, PPF_None, nullptr);
		Text.ReplaceInline(TEXT("\r"), TEXT(" "));
		Text.ReplaceInline(TEXT("\n"), TEXT(" "));
	}
	return Text.Left(MaxTextCount);
}

TArray<FString> FSLEventLog::MakeCsvLines()
{
	TArray<FString> Lines;
	Lines.Reserve(Entries.Num() + 1);
	Lines.Add(TEXT("TimeSec;Tag;Priority;MergedCount;ChainIndex;XCm;YCm;ZCm;Payload"));
	Visit([&Lines](FSLEventEnvelope& Event)
	{
		FString Line = ToCsvNumber(Event.SentSec, 4) + TEXT(";") + Event.Tag.ToString() + TEXT(";") + GetPriorityName(Event.Priority);
		Line += FString::Printf(TEXT(";%d;%d;"), Event.MergedCount, Event.ChainIndex);
		if (Event.Location.IsSet())
		{
			Line += ToCsvNumber(Event.Location->X, 1) + TEXT(";") + ToCsvNumber(Event.Location->Y, 1) + TEXT(";") + ToCsvNumber(Event.Location->Z, 1);
		}
		else
		{
			Line += TEXT(";;");
		}
		Line += TEXT(";\"") + GetPayloadText(Event).Replace(TEXT("\""), TEXT("\"\"")) + TEXT("\"");
		Lines.Add(MoveTemp(Line));
	});
	return Lines;
}

FString FSLEventLog::ExportCsv(const FString& Folder)
{
	const TArray<FString> Lines = MakeCsvLines();
	const FString File = Folder / FString::Printf(TEXT("Events_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	if (!FFileHelper::SaveStringArrayToFile(Lines, *File, FFileHelper::EEncodingOptions::ForceUTF8))
	{
		UE_LOG(LogSLCore, Error, TEXT("Ereignisprotokoll nicht geschrieben: %s"), *File);
		return FString();
	}
	UE_LOG(LogSLCore, Display, TEXT("Ereignisprotokoll mit %d Zeilen: %s"), Entries.Num(), *FPaths::ConvertRelativePathToFull(File));
	return File;
}
