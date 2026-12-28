#include "Debug/SLDebugMenuModel.h"

#include "Debug/SLDebugRegistry.h"

namespace
{
	const TCHAR* const AllCategories = TEXT("Alle");

	TArray<FString>& GetRecentLines()
	{
		static TArray<FString> Lines;
		return Lines;
	}

	bool ContainsAll(const FString& Text, TConstArrayView<FString> Words)
	{
		for (const FString& Word : Words)
		{
			if (!Text.Contains(Word, ESearchCase::CaseSensitive))
			{
				return false;
			}
		}
		return true;
	}

	/** sl.Time.Set 21.5 wird zu „Time Set 21.5“. */
	FString MakeLabel(const FString& Line)
	{
		FString Name = Line;
		FString Value;
		const bool bHasValue = Line.Split(TEXT(" "), &Name, &Value);
		const FString Label = Name.RightChop(FCString::Strlen(FSLDebugRegistry::Prefix)).Replace(TEXT("."), TEXT(" "));
		return bHasValue ? Label + TEXT(" ") + Value : Label;
	}
}

void FSLDebugMenuModel::SetCommands(const TArray<FSLDebugCommand>& Commands)
{
	const FString OldCategory = Categories.IsValidIndex(CategoryIndex) ? Categories[CategoryIndex] : FString();
	KnownCommands = Commands;
	AllEntries.Reset();
	Categories = { AllCategories };
	for (const FSLDebugCommand& Command : Commands)
	{
		Categories.AddUnique(Command.Category);
		for (const FString& Preset : Command.Presets)
		{
			AllEntries.Add(MakeEntry(Command, Preset));
		}
		// Schalter mit Werten brauchen keine Zeile ohne Wert, sie würde nur den Stand anzeigen.
		if (Command.Presets.IsEmpty() || !Command.bVariable)
		{
			AllEntries.Add(MakeEntry(Command, FString()));
		}
	}
	CategoryIndex = FMath::Max(0, Categories.IndexOfByKey(OldCategory));
	Update();
}

TSharedPtr<FSLDebugEntry> FSLDebugMenuModel::MakeEntry(const FSLDebugCommand& Command, const FString& Value)
{
	const FString Suffix = Value.IsEmpty() ? FString() : TEXT(" ") + Value;
	TSharedPtr<FSLDebugEntry> Entry = MakeShared<FSLDebugEntry>();
	Entry->Line = Command.Name + Suffix;
	Entry->Label = MakeLabel(Command.Name) + Suffix;
	Entry->Category = Command.Category;
	Entry->Help = Command.Help;
	Entry->SearchText = (Entry->Label + TEXT(" ") + Command.Help).ToLower();
	return Entry;
}

void FSLDebugMenuModel::SetSearch(const FString& NewSearch)
{
	Search = NewSearch.TrimStartAndEnd();
	Update();
}

void FSLDebugMenuModel::StepCategory(int32 Direction)
{
	if (!Categories.IsEmpty())
	{
		CategoryIndex = (CategoryIndex + Direction % Categories.Num() + Categories.Num()) % Categories.Num();
		Update();
	}
}

void FSLDebugMenuModel::Update()
{
	Entries.Reset();
	if (Search.StartsWith(FSLDebugRegistry::Prefix, ESearchCase::IgnoreCase))
	{
		TSharedPtr<FSLDebugEntry> Typed = MakeShared<FSLDebugEntry>();
		Typed->Line = Search;
		Typed->Label = Search;
		Typed->Help = TEXT("Fuehrt die Zeile genau so aus");
		Entries.Add(Typed);
	}

	TArray<FString> Words;
	Search.ToLower().ParseIntoArray(Words, TEXT(" "));
	for (FString& Word : Words)
	{
		Word.RemoveFromStart(FSLDebugRegistry::Prefix);
		if (!Word.IsNumeric())
		{
			// Im Menü stehen Leerzeichen statt Punkten.
			Word.ReplaceInline(TEXT("."), TEXT(" "));
		}
	}
	const auto IsShown = [this](const FSLDebugEntry& Entry) { return CategoryIndex <= 0 || Entry.Category == Categories[CategoryIndex]; };

	if (Words.IsEmpty())
	{
		for (const FString& Line : GetRecentLines())
		{
			const TSharedPtr<FSLDebugEntry>* const Known = AllEntries.FindByPredicate([&Line](const TSharedPtr<FSLDebugEntry>& Entry) { return Entry->Line == Line; });
			TSharedPtr<FSLDebugEntry> Recent = Known != nullptr ? MakeShared<FSLDebugEntry>(**Known) : MakeShared<FSLDebugEntry>();
			Recent->Line = Line;
			Recent->Label = TEXT("Zuletzt: ") + MakeLabel(Line);
			if (CategoryIndex <= 0)
			{
				Entries.Add(Recent);
			}
		}
	}
	else
	{
		AddTypedValue(Words);
	}

	TArray<TSharedPtr<FSLDebugEntry>> OnlyInHelp;
	for (const TSharedPtr<FSLDebugEntry>& Entry : AllEntries)
	{
		if (!IsShown(*Entry) || !ContainsAll(Entry->SearchText, Words))
		{
			continue;
		}
		const bool bInLabel = ContainsAll(Entry->SearchText.Left(Entry->Label.Len()), Words);
		(bInLabel ? Entries : OnlyInHelp).Add(Entry);
	}
	Entries.Append(OnlyInHelp);
}

void FSLDebugMenuModel::AddTypedValue(const TArray<FString>& Words)
{
	const FString& Value = Words.Last();
	if (Words.Num() < 2 || !Value.IsNumeric())
	{
		return;
	}
	const TConstArrayView<FString> Rest = MakeArrayView(Words).LeftChop(1);
	const int32 FirstIndex = Entries.Num();
	int32 SetCount = 0;
	for (const FSLDebugCommand& Command : KnownCommands)
	{
		// Fertige Werte hat nur, was auch einen Wert annimmt.
		const bool bTakesValue = Command.bVariable || !Command.Presets.IsEmpty();
		const bool bShown = CategoryIndex <= 0 || Command.Category == Categories[CategoryIndex];
		if (bTakesValue && bShown && !Command.Presets.Contains(Value) && ContainsAll(MakeLabel(Command.Name).ToLower(), Rest))
		{
			// „time 21.5“ meint die Uhrzeit, nicht den Zeitfaktor.
			const bool bSet = Command.Name.EndsWith(TEXT(".Set"));
			Entries.Insert(MakeEntry(Command, Value), bSet ? FirstIndex + SetCount : Entries.Num());
			SetCount += bSet ? 1 : 0;
		}
	}
}

void FSLDebugMenuModel::AddRecent(const FString& Line)
{
	TArray<FString>& Lines = GetRecentLines();
	Lines.Remove(Line);
	Lines.Insert(Line, 0);
	Lines.SetNum(FMath::Min(Lines.Num(), MaxRecentCount));
}

const TArray<FString>& FSLDebugMenuModel::GetRecent()
{
	return GetRecentLines();
}
