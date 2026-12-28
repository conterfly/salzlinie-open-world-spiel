#include "Events/SLEventEnvelope.h"

#include "Events/SLEventPayload.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

void FSLEventEnvelope::WatchObjects()
{
	Objects.Reset();
	if (Payload.IsValid())
	{
		SLEventPayload::VisitObjects(*Payload.GetScriptStruct(), Payload.GetMutableMemory(), [this](const FObjectProperty& Property, void* Value)
		{
			Objects.Emplace(Property.GetObjectPropertyValue(Value));
		});
	}
}

void FSLEventEnvelope::DropLostObjects()
{
	if (Objects.IsEmpty())
	{
		return;
	}
	int32 Index = 0;
	SLEventPayload::VisitObjects(*Payload.GetScriptStruct(), Payload.GetMutableMemory(), [this, &Index](const FObjectProperty& Property, void* Value)
	{
		if (Objects.IsValidIndex(Index) && !Objects[Index].IsValid())
		{
			Property.SetObjectPropertyValue(Value, nullptr);
		}
		++Index;
	});
}
