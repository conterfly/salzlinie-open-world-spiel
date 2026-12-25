#include "SLCsvValue.h"

#include "GameplayTagContainer.h"
#include "Internationalization/Text.h"
#include "Internationalization/TextKey.h"
#include "Misc/OutputDeviceNull.h"
#include "UObject/TextProperty.h"
#include "UObject/UnrealType.h"

namespace
{
	const TCHAR* const ListDelimiter = TEXT("|");

	FString SetNumber(const FNumericProperty& Field, void* Value, const FString& Cell, bool bDecimalComma)
	{
		FString Number = Cell;
		if (bDecimalComma)
		{
			if (Number.Contains(TEXT(".")))
			{
				// 1.500 kann 1500 oder 1,5 heißen. Nicht raten.
				return FString::Printf(TEXT("%s enthaelt einen Punkt. Hier gilt das Dezimalkomma, ohne Tausenderpunkte"), *Cell);
			}
			Number.ReplaceInline(TEXT(","), TEXT("."));
		}
		if (!Number.IsNumeric())
		{
			return FString::Printf(TEXT("%s ist keine Zahl"), *Cell);
		}

		const double Expected = FCString::Atod(*Number);
		if (Field.IsFloatingPoint())
		{
			Field.SetFloatingPointPropertyValue(Value, Expected);
			return FString();
		}
		if (FMath::Abs(Expected) > 9.0e15 || Expected != FMath::RoundToDouble(Expected))
		{
			return FString::Printf(TEXT("%s ist keine ganze Zahl"), *Cell);
		}
		const int64 Integer = static_cast<int64>(Expected);
		Field.SetIntPropertyValue(Value, Integer);
		return Field.GetSignedIntPropertyValue(Value) == Integer ? FString() : FString::Printf(TEXT("%s passt nicht in das Feld"), *Cell);
	}

	/** Ungültiger Tag, wenn es den Namen nicht gibt. */
	FGameplayTag FindTag(const FString& Name)
	{
		// Zu lange Namen würden FName abstürzen lassen.
		return Name.Len() < NAME_SIZE ? FGameplayTag::RequestGameplayTag(FName(*Name), /*ErrorIfNotFound*/ false) : FGameplayTag();
	}

	FString SetTag(FGameplayTag& Tag, const FString& Cell)
	{
		Tag = FindTag(Cell);
		return Tag.IsValid() ? FString() : FString::Printf(TEXT("Den Tag %s gibt es nicht"), *Cell);
	}

	/** Schreibweise wie in Bildprogrammen: #RRGGBB */
	FString SetColor(FLinearColor& Color, const FString& Cell)
	{
		const FString Hex = Cell.StartsWith(TEXT("#")) ? Cell.RightChop(1) : FString();
		bool bIsHex = Hex.Len() == 6;
		for (const TCHAR Character : Hex)
		{
			bIsHex &= FChar::IsHexDigit(Character);
		}
		if (!bIsHex)
		{
			return FString::Printf(TEXT("%s ist keine Farbe. Schreibweise: #RRGGBB, z. B. #8C8577"), *Cell);
		}
		Color = FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
		return FString();
	}

	FString SetTags(FGameplayTagContainer& Tags, const FString& Cell)
	{
		Tags.Reset();
		TArray<FString> Names;
		Cell.ParseIntoArray(Names, ListDelimiter);
		for (const FString& Name : Names)
		{
			const FGameplayTag Tag = FindTag(Name.TrimStartAndEnd());
			if (!Tag.IsValid())
			{
				return FString::Printf(TEXT("Den Tag %s gibt es nicht"), *Name);
			}
			Tags.AddTag(Tag);
		}
		return FString();
	}

	FString SetList(const FArrayProperty& Field, void* Value, const FString& Cell, const FString& TextKey, bool bDecimalComma)
	{
		TArray<FString> Items;
		Cell.ParseIntoArray(Items, ListDelimiter);
		FScriptArrayHelper List(&Field, Value);
		List.EmptyAndAddValues(Items.Num());
		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			const FString Problem = FSLCsvValue::Set(*Field.Inner, List.GetRawPtr(Index), Items[Index].TrimStartAndEnd(), FString::Printf(TEXT("%s.%d"), *TextKey, Index), bDecimalComma);
			if (!Problem.IsEmpty())
			{
				return Problem;
			}
		}
		return FString();
	}
}

FString FSLCsvValue::Set(const FProperty& Field, void* Value, const FString& Cell, const FString& TextKey, bool bDecimalComma)
{
	if (const FTextProperty* const Text = CastField<FTextProperty>(&Field))
	{
		Text->SetPropertyValue(Value, FText::ChangeKey(FTextKey(TEXT("SLDefinition")), FTextKey(TextKey), FText::FromString(Cell)));
		return FString();
	}
	if (const FStrProperty* const String = CastField<FStrProperty>(&Field))
	{
		String->SetPropertyValue(Value, Cell);
		return FString();
	}
	if (const FNameProperty* const Name = CastField<FNameProperty>(&Field))
	{
		if (Cell.Len() >= NAME_SIZE)
		{
			return FString::Printf(TEXT("Der Text hat %d Zeichen und ist zu lang"), Cell.Len());
		}
		Name->SetPropertyValue(Value, FName(*Cell));
		return FString();
	}
	const FNumericProperty* const Number = CastField<FNumericProperty>(&Field);
	if (Number != nullptr && !Number->IsEnum())
	{
		return SetNumber(*Number, Value, Cell, bDecimalComma);
	}
	const FStructProperty* const Struct = CastField<FStructProperty>(&Field);
	if (Struct != nullptr && Struct->Struct == FGameplayTagContainer::StaticStruct())
	{
		return SetTags(*static_cast<FGameplayTagContainer*>(Value), Cell);
	}
	if (Struct != nullptr && Struct->Struct == FGameplayTag::StaticStruct())
	{
		return SetTag(*static_cast<FGameplayTag*>(Value), Cell);
	}
	if (Struct != nullptr && Struct->Struct == TBaseStructure<FLinearColor>::Get())
	{
		return SetColor(*static_cast<FLinearColor*>(Value), Cell);
	}
	if (const FArrayProperty* const Array = CastField<FArrayProperty>(&Field))
	{
		return SetList(*Array, Value, Cell, TextKey, bDecimalComma);
	}

	// Alles andere (Schalter, Aufzählungen, Asset-Verweise) liest die Engine im gleichen Format wie beim Kopieren im Editor.
	FOutputDeviceNull Silent;
	const TCHAR* const Rest = Field.ImportText_Direct(*Cell, Value, nullptr, PPF_None, &Silent);
	if (Rest == nullptr || !FString(Rest).TrimStartAndEnd().IsEmpty())
	{
		return FString::Printf(TEXT("%s ist kein gueltiger Wert"), *Cell);
	}
	return FString();
}
