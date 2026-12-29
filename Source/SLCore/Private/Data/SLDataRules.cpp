#include "Data/SLDataRules.h"

#if WITH_EDITOR

#include "GameplayTagContainer.h"
#include "UObject/Class.h"
#include "UObject/EnumProperty.h"
#include "UObject/Package.h"
#include "UObject/TextProperty.h"
#include "UObject/UnrealType.h"

namespace
{
	/** Erlaubte Endungen für Zahlen. Neue Einheiten hier ergänzen. */
	const TCHAR* const UnitSuffixes[] =
	{
		// Masse, Länge, Fläche, Volumen
		TEXT("Kg"), TEXT("G"), TEXT("Km"), TEXT("M"), TEXT("Cm"), TEXT("Mm"), TEXT("Km2"), TEXT("M2"), TEXT("M3"), TEXT("L"), TEXT("Ml"),
		// Zeit, Tempo, Datenmenge
		TEXT("Ms"), TEXT("Sec"), TEXT("Min"), TEXT("Hour"), TEXT("Hours"), TEXT("Day"), TEXT("Days"), TEXT("Kmh"), TEXT("Mps"), TEXT("Rpm"), TEXT("Hz"), TEXT("MB"),
		// Kraft, Leistung, Licht, Klang, Wetter
		TEXT("N"), TEXT("Nm"), TEXT("Kpa"), TEXT("W"), TEXT("Kw"), TEXT("Lx"), TEXT("Lm"), TEXT("Ev100"), TEXT("Cd"), TEXT("Kelvin"), TEXT("Db"), TEXT("Deg"), TEXT("C"), TEXT("MmH"),
		// Ohne Einheit
		TEXT("01"), TEXT("Pct"), TEXT("Cents"), TEXT("Count"), TEXT("Number"), TEXT("Index"), TEXT("Level"), TEXT("Priority"), TEXT("Factor"), TEXT("Exponent")
	};

	bool HasUnit(const FString& Name)
	{
		for (const TCHAR* const Suffix : UnitSuffixes)
		{
			// Groß und klein unterscheiden: LengthM hat eine Einheit, Item nicht.
			if (Name.EndsWith(Suffix, ESearchCase::CaseSensitive))
			{
				return true;
			}
		}
		return false;
	}

	bool IsEmptyValue(const FProperty& Property, const void* Value)
	{
		if (const FNameProperty* const Name = CastField<FNameProperty>(&Property))
		{
			return Name->GetPropertyValue(Value).IsNone();
		}
		if (const FStrProperty* const String = CastField<FStrProperty>(&Property))
		{
			return String->GetPropertyValue(Value).IsEmpty();
		}
		if (const FTextProperty* const Text = CastField<FTextProperty>(&Property))
		{
			return Text->GetPropertyValue(Value).IsEmptyOrWhitespace();
		}
		if (const FSoftObjectProperty* const Soft = CastField<FSoftObjectProperty>(&Property))
		{
			// Vor FObjectPropertyBase prüfen: Ein nicht geladener Verweis ist nicht leer.
			return Soft->GetPropertyValue(Value).IsNull();
		}
		if (const FObjectPropertyBase* const Object = CastField<FObjectPropertyBase>(&Property))
		{
			return Object->GetObjectPropertyValue(Value) == nullptr;
		}
		if (const FArrayProperty* const Array = CastField<FArrayProperty>(&Property))
		{
			return FScriptArrayHelper(Array, Value).Num() == 0;
		}
		if (const FSetProperty* const Set = CastField<FSetProperty>(&Property))
		{
			return FScriptSetHelper(Set, Value).Num() == 0;
		}
		if (const FMapProperty* const Map = CastField<FMapProperty>(&Property))
		{
			return FScriptMapHelper(Map, Value).Num() == 0;
		}
		if (const FStructProperty* const Struct = CastField<FStructProperty>(&Property))
		{
			if (Struct->Struct == FGameplayTag::StaticStruct())
			{
				return !static_cast<const FGameplayTag*>(Value)->IsValid();
			}
			if (Struct->Struct == FGameplayTagContainer::StaticStruct())
			{
				return static_cast<const FGameplayTagContainer*>(Value)->IsEmpty();
			}
		}
		// Zahlen, Schalter und Aufzählungen haben immer einen Wert.
		return false;
	}

	void CheckNumber(const FNumericProperty& Number, const FSLFieldView& Field, TArray<FString>& OutProblems)
	{
		const FString& MinText = Field.Declaration.GetMetaData(TEXT("ClampMin"));
		const FString& MaxText = Field.Declaration.GetMetaData(TEXT("ClampMax"));
		if (!MinText.IsNumeric() || !MaxText.IsNumeric())
		{
			OutProblems.Add(FString::Printf(TEXT("%s: In der C++-Klasse fehlen die Grenzen ClampMin und ClampMax"), *Field.Path));
		}
		else
		{
			const double Value = Number.IsFloatingPoint()
				? Number.GetFloatingPointPropertyValue(Field.Value)
				: static_cast<double>(Number.GetSignedIntPropertyValue(Field.Value));

			// Auf float runden, sonst liegt ein float-Wert von 0,4 knapp über der Grenze 0,4. NaN fällt hier ebenfalls durch.
			const double Min = FCString::Atod(*MinText);
			const double Max = FCString::Atod(*MaxText);
			const bool bInside = (Value >= Min || static_cast<float>(Value) == static_cast<float>(Min))
				&& (Value <= Max || static_cast<float>(Value) == static_cast<float>(Max));
			if (!bInside)
			{
				OutProblems.Add(FString::Printf(TEXT("%s: %s liegt nicht zwischen %s und %s"), *Field.Path, *FString::SanitizeFloat(Value), *MinText, *MaxText));
			}
		}

		if (!HasUnit(Field.Declaration.GetName()))
		{
			OutProblems.Add(FString::Printf(TEXT("%s: Im Namen fehlt die Einheit, z. B. MassKg oder StackCount"), *Field.Path));
		}
	}

	void VisitStruct(const UStruct& Struct, const void* Container, const FString& Prefix, TFunctionRef<void(const FSLFieldView&)> Visitor);

	void VisitValue(const FProperty& Property, const FProperty& Declaration, const void* Value, const FString& Path, TFunctionRef<void(const FSLFieldView&)> Visitor)
	{
		Visitor(FSLFieldView{ Property, Declaration, Value, Path });

		if (const FStructProperty* const Struct = CastField<FStructProperty>(&Property))
		{
			// Engine-Structs wie FVector haben keine eigenen Grenzen.
			if (FSLDataRules::IsProjectType(Struct->Struct))
			{
				VisitStruct(*Struct->Struct, Value, Path + TEXT("."), Visitor);
			}
		}
		else if (const FArrayProperty* const Array = CastField<FArrayProperty>(&Property))
		{
			FScriptArrayHelper Helper(Array, Value);
			for (int32 Index = 0; Index < Helper.Num(); ++Index)
			{
				VisitValue(*Array->Inner, Declaration, Helper.GetRawPtr(Index), FString::Printf(TEXT("%s[%d]"), *Path, Index), Visitor);
			}
		}
		else if (const FSetProperty* const Set = CastField<FSetProperty>(&Property))
		{
			FScriptSetHelper Helper(Set, Value);
			for (int32 Index = 0; Index < Helper.GetMaxIndex(); ++Index)
			{
				if (Helper.IsValidIndex(Index))
				{
					VisitValue(*Set->ElementProp, Declaration, Helper.GetElementPtr(Index), FString::Printf(TEXT("%s[%d]"), *Path, Index), Visitor);
				}
			}
		}
		else if (const FMapProperty* const Map = CastField<FMapProperty>(&Property))
		{
			FScriptMapHelper Helper(Map, Value);
			for (int32 Index = 0; Index < Helper.GetMaxIndex(); ++Index)
			{
				if (Helper.IsValidIndex(Index))
				{
					VisitValue(*Map->KeyProp, Declaration, Helper.GetKeyPtr(Index), FString::Printf(TEXT("%s[%d].Key"), *Path, Index), Visitor);
					VisitValue(*Map->ValueProp, Declaration, Helper.GetValuePtr(Index), FString::Printf(TEXT("%s[%d].Value"), *Path, Index), Visitor);
				}
			}
		}
	}

	void VisitStruct(const UStruct& Struct, const void* Container, const FString& Prefix, TFunctionRef<void(const FSLFieldView&)> Visitor)
	{
		for (TFieldIterator<FProperty> It(&Struct); It; ++It)
		{
			const FProperty& Property = **It;
			if (!Property.HasAnyPropertyFlags(CPF_Edit) || !FSLDataRules::IsProjectType(Property.GetOwnerStruct()))
			{
				continue;
			}
			for (int32 Index = 0; Index < Property.ArrayDim; ++Index)
			{
				VisitValue(Property, Property, Property.ContainerPtrToValuePtr<void>(Container, Index), Prefix + Property.GetName(), Visitor);
			}
		}
	}
}

TArray<FString> FSLDataRules::FindProblems(const UObject& Object)
{
	TArray<FString> Problems;
	VisitFields(Object, [&Problems](const FSLFieldView& Field)
	{
		if (Field.Declaration.HasMetaData(TEXT("SLRequired")) && IsEmptyValue(Field.Property, Field.Value))
		{
			Problems.Add(FString::Printf(TEXT("%s: Pflichtfeld ist leer"), *Field.Path));
		}

		const FNumericProperty* const Number = CastField<FNumericProperty>(&Field.Property);
		if (Number != nullptr && !Number->IsEnum())
		{
			CheckNumber(*Number, Field, Problems);
		}
	});
	return Problems;
}

void FSLDataRules::VisitFields(const UObject& Object, TFunctionRef<void(const FSLFieldView&)> Visitor)
{
	VisitStruct(*Object.GetClass(), &Object, FString(), Visitor);
}

bool FSLDataRules::IsProjectType(const UStruct* Struct)
{
	// Groß und klein unterscheiden, sonst zählt auch /Script/Slate dazu.
	return Struct != nullptr && Struct->GetOutermost()->GetName().StartsWith(TEXT("/Script/SL"), ESearchCase::CaseSensitive);
}

#endif
