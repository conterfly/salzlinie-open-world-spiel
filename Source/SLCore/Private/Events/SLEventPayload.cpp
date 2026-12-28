#include "Events/SLEventPayload.h"

#include "UObject/Class.h"
#include "UObject/UnrealType.h"

void SLEventPayload::VisitObjects(const UStruct& Struct, void* Memory, TFunctionRef<void(const FObjectProperty&, void*)> Visitor)
{
	// RefLink enthält nur Felder mit Verweisen. Die meisten Payloads haben keine.
	for (const FProperty* Property = Struct.RefLink; Property != nullptr; Property = Property->NextRef)
	{
		for (int32 Index = 0; Index < Property->ArrayDim; ++Index)
		{
			void* const Value = Property->ContainerPtrToValuePtr<void>(Memory, Index);
			if (const FObjectProperty* const Object = CastField<FObjectProperty>(Property))
			{
				Visitor(*Object, Value);
			}
			else if (const FStructProperty* const Inner = CastField<FStructProperty>(Property))
			{
				VisitObjects(*Inner->Struct, Value, Visitor);
			}
			else if (const FArrayProperty* const Array = CastField<FArrayProperty>(Property))
			{
				FScriptArrayHelper Helper(Array, Value);
				const FObjectProperty* const Element = CastField<FObjectProperty>(Array->Inner);
				const FStructProperty* const ElementStruct = CastField<FStructProperty>(Array->Inner);
				for (int32 Item = 0; Item < Helper.Num(); ++Item)
				{
					if (Element != nullptr)
					{
						Visitor(*Element, Helper.GetRawPtr(Item));
					}
					else if (ElementStruct != nullptr)
					{
						VisitObjects(*ElementStruct->Struct, Helper.GetRawPtr(Item), Visitor);
					}
				}
			}
		}
	}
}

const FStructProperty* SLEventPayload::FindLocationField(const UStruct& Struct)
{
	const FStructProperty* const Field = FindFProperty<FStructProperty>(&Struct, TEXT("Location"));
	return Field != nullptr && Field->Struct == TBaseStructure<FVector>::Get() ? Field : nullptr;
}

TOptional<UObject*> SLEventPayload::GetObject(const FInstancedStruct& Payload, FName Field)
{
	const FObjectProperty* const Property = Payload.IsValid() ? FindFProperty<FObjectProperty>(Payload.GetScriptStruct(), Field) : nullptr;
	return Property != nullptr ? TOptional<UObject*>(Property->GetObjectPropertyValue_InContainer(Payload.GetMemory())) : TOptional<UObject*>();
}

TOptional<double> SLEventPayload::GetNumber(const FInstancedStruct& Payload, FName Field)
{
	const FNumericProperty* const Property = Payload.IsValid() ? FindFProperty<FNumericProperty>(Payload.GetScriptStruct(), Field) : nullptr;
	if (Property == nullptr)
	{
		return {};
	}
	const void* const Value = Property->ContainerPtrToValuePtr<void>(Payload.GetMemory());
	return Property->IsFloatingPoint() ? Property->GetFloatingPointPropertyValue(Value) : static_cast<double>(Property->GetSignedIntPropertyValue(Value));
}
