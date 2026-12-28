#include "Debug/SLDebugPresets.h"

namespace
{
	/** In einer Funktion, weil die ersten Einträge schon vor dem Start des Moduls entstehen. */
	TArray<const FSLDebugPresets*>& GetAllPresets()
	{
		static TArray<const FSLDebugPresets*> All;
		return All;
	}
}

FSLDebugPresets::FSLDebugPresets(const TCHAR* InCommand, std::initializer_list<const TCHAR*> InValues)
	: Command(InCommand)
{
	for (const TCHAR* const Value : InValues)
	{
		Values.Add(Value);
	}
	GetAllPresets().Add(this);
}

FSLDebugPresets::FSLDebugPresets(const TCHAR* InCommand, FReadValues InReadValues)
	: Command(InCommand)
	, ReadValues(InReadValues)
{
	GetAllPresets().Add(this);
}

FSLDebugPresets::~FSLDebugPresets()
{
	GetAllPresets().Remove(this);
}

TArray<FString> FSLDebugPresets::Find(const FString& Command, const UWorld* World)
{
	for (const FSLDebugPresets* const Presets : GetAllPresets())
	{
		if (Presets->Command.Equals(Command, ESearchCase::IgnoreCase))
		{
			return Presets->ReadValues != nullptr ? Presets->ReadValues(World) : Presets->Values;
		}
	}
	return {};
}
