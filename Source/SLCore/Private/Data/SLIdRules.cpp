#include "Data/SLIdRules.h"

namespace
{
	/** Bewusst nur ASCII: Umlaute in IDs machen Dateinamen, Speicherstände und CSV-Dateien anfällig. */
	bool IsIdText(const FString& Text)
	{
		for (const TCHAR Character : Text)
		{
			const bool bLetter = (Character >= TEXT('A') && Character <= TEXT('Z')) || (Character >= TEXT('a') && Character <= TEXT('z'));
			const bool bDigit = Character >= TEXT('0') && Character <= TEXT('9');
			if (!bLetter && !bDigit && Character != TEXT('_'))
			{
				return false;
			}
		}
		return !Text.IsEmpty();
	}
}

FString FSLIdRules::FindProblem(FName Id)
{
	if (Id.IsNone())
	{
		return TEXT("Die ID fehlt");
	}

	const FString Text = Id.ToString();
	if (Text.Len() > MaxLength)
	{
		return FString::Printf(TEXT("ID %s hat %d Zeichen, erlaubt sind %d"), *Text, Text.Len(), MaxLength);
	}

	FString Domain;
	FString Name;
	if (!Text.Split(TEXT("."), &Domain, &Name) || !IsIdText(Domain) || !IsIdText(Name))
	{
		return FString::Printf(TEXT("ID %s hat nicht das Format Bereich.Name (nur A-Z, 0-9 und _)"), *Text);
	}
	return FString();
}

bool FSLIdRules::HasDomain(FName Id, const FString& Domain)
{
	return Id.ToString().StartsWith(Domain + TEXT("."), ESearchCase::CaseSensitive);
}

FString FSLIdRules::MakeAssetName(FName Id)
{
	return TEXT("DA_") + Id.ToString().Replace(TEXT("."), TEXT("_"));
}
