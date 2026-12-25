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

	FString SetTags(FGameplayTagContainer& Tags, const FString& Cell)
	{
		Tags.Reset();
		TArray<FString> Names;
		Cell.ParseIntoArray(Names, ListDelimiter);
		for (const FString& Name : Names)
		{
			const FGameplayTag Tag = Name.Len() < NAME_SIZE ? FGameplayTag::RequestGameplayTag(FName(*Name.TrimStartAndEnd()), /*ErrorIfNotFound*/ false) : FGameplayTag();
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
