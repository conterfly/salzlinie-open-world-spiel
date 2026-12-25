#include "SLCsvTable.h"

namespace
{
	constexpr TCHAR ByteOrderMark = 0xFEFF;

	/** Steht an Stellen, die sich nicht als UTF-8 lesen ließen. */
	constexpr TCHAR ReplacementCharacter = 0xFFFD;
}

bool FSLCsvTable::Parse(const FString& Text, FString& OutProblem)
{
	Header.Reset();
	Rows.Reset();

	int32 BadIndex = INDEX_NONE;
	if (Text.FindChar(ReplacementCharacter, BadIndex))
	{
		OutProblem = TEXT("Die Datei ist nicht in UTF-8 gespeichert. In Excel den Dateityp CSV UTF-8 waehlen");
		return false;
	}

	Delimiter = FindDelimiter(Text);

	FRow Row;
	Row.Line = 1;
	FString Cell;
	int32 Line = 1;
	int32 QuoteLine = 0;
	bool bInQuotes = false;

	const auto FinishCell = [&Row, &Cell]()
	{
		Row.Cells.Add(Cell.TrimStartAndEnd());
		Cell.Reset();
	};
	const auto FinishRow = [this, &Row, &FinishCell, &Line]()
	{
		FinishCell();
		const bool bIsBlank = !Row.Cells.ContainsByPredicate([](const FString& Item) { return !Item.IsEmpty(); });
		if (!bIsBlank)
		{
			if (Header.IsEmpty())
			{
				Header = MoveTemp(Row.Cells);
			}
			else
			{
				Rows.Add(MoveTemp(Row));
			}
		}
		Row = FRow();
		Row.Line = Line;
	};

	const int32 Length = Text.Len();
	for (int32 Index = 0; Index < Length; ++Index)
	{
		const TCHAR Character = Text[Index];
		if (Character == TEXT('\r') || Character == ByteOrderMark)
		{
			continue;
		}
		const bool bNextIsQuote = Index + 1 < Length && Text[Index + 1] == TEXT('"');
		if (Character == TEXT('\n'))
		{
			++Line;
		}

		if (bInQuotes)
		{
			if (Character != TEXT('"'))
			{
				Cell.AppendChar(Character);
			}
			else if (bNextIsQuote)
			{
				// Zwei Anführungszeichen stehen für eins.
				Cell.AppendChar(Character);
				++Index;
			}
			else
			{
				bInQuotes = false;
			}
		}
		else if (Character == TEXT('"') && Cell.TrimStartAndEnd().IsEmpty())
		{
			Cell.Reset();
			bInQuotes = true;
			QuoteLine = Line;
		}
		else if (Character == Delimiter)
		{
			FinishCell();
		}
		else if (Character == TEXT('\n'))
		{
			FinishRow();
		}
		else
		{
			Cell.AppendChar(Character);
		}
	}
	if (bInQuotes)
	{
		OutProblem = FString::Printf(TEXT("Zeile %d: Das Anfuehrungszeichen wird nicht geschlossen"), QuoteLine);
		return false;
	}
	FinishRow();

	if (Header.IsEmpty())
	{
		OutProblem = TEXT("Die Datei ist leer");
		return false;
	}
	return true;
}

TCHAR FSLCsvTable::FindDelimiter(const FString& Text)
{
	int32 SemicolonCount = 0;
	int32 TabCount = 0;
	int32 CommaCount = 0;
	for (const TCHAR Character : Text)
	{
		if (Character == TEXT('\n'))
		{
			break;
		}
		SemicolonCount += Character == TEXT(';') ? 1 : 0;
		TabCount += Character == TEXT('\t') ? 1 : 0;
		CommaCount += Character == TEXT(',') ? 1 : 0;
	}
	if (SemicolonCount > 0 && SemicolonCount >= TabCount && SemicolonCount >= CommaCount)
	{
		return TEXT(';');
	}
	return TabCount > CommaCount ? TEXT('\t') : TEXT(',');
}
