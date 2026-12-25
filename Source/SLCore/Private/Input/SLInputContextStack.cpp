#include "Input/SLInputContextStack.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "SLLog.h"

void USLInputContextStack::AttachTo(UEnhancedInputLocalPlayerSubsystem* NewSubsystem)
{
	if (UEnhancedInputLocalPlayerSubsystem* const Old = Subsystem.Get())
	{
		for (const FSLInputContextEntry& Entry : Applied)
		{
			Old->RemoveMappingContext(Entry.MappingContext);
		}
	}
	Applied.Reset();
	Subsystem = NewSubsystem;
	Apply();
}

bool USLInputContextStack::Push(const FSLInputContextEntry& Entry)
{
	if (!ensureMsgf(Entry.MappingContext != nullptr, TEXT("Eingabekontext %d hat keinen Input Mapping Context"), static_cast<int32>(Entry.Context)))
	{
		return false;
	}
	const bool bDuplicate = Entries.ContainsByPredicate([&Entry](const FSLInputContextEntry& Item)
	{
		return Item.Context == Entry.Context || Item.MappingContext == Entry.MappingContext;
	});
	if (bDuplicate)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Eingabekontext %s liegt schon auf dem Stapel"), *GetNameSafe(Entry.MappingContext));
		return false;
	}

	int32 Index = Entries.Num();
	while (Index > 0 && Entries[Index - 1].Priority > Entry.Priority)
	{
		--Index;
	}
	Entries.Insert(Entry, Index);
	Apply();
	return true;
}

bool USLInputContextStack::Pop(ESLInputContext Context)
{
	const int32 Index = Entries.IndexOfByPredicate([Context](const FSLInputContextEntry& Item) { return Item.Context == Context; });
	if (Index == INDEX_NONE)
	{
		return false;
	}
	Entries.RemoveAt(Index);
	Apply();
	return true;
}

bool USLInputContextStack::Contains(ESLInputContext Context) const
{
	return Entries.ContainsByPredicate([Context](const FSLInputContextEntry& Item) { return Item.Context == Context; });
}

bool USLInputContextStack::IsActive(ESLInputContext Context) const
{
	const int32 Index = Entries.IndexOfByPredicate([Context](const FSLInputContextEntry& Item) { return Item.Context == Context; });
	return Index != INDEX_NONE && Index >= GetFirstActiveIndex();
}

int32 USLInputContextStack::GetFirstActiveIndex() const
{
	for (int32 Index = Entries.Num() - 1; Index > 0; --Index)
	{
		if (Entries[Index].bBlocksLower)
		{
			return Index;
		}
	}
	return 0;
}

void USLInputContextStack::Apply()
{
	TArray<FSLInputContextEntry> Wanted;
	for (int32 Index = GetFirstActiveIndex(); Index < Entries.Num(); ++Index)
	{
		Wanted.Add(Entries[Index]);
	}

	// Gleicher Kontext am gleichen Platz kann stehen bleiben.
	const auto IsSame = [](const TArray<FSLInputContextEntry>& List, int32 Index, const FSLInputContextEntry& Entry)
	{
		return List.IsValidIndex(Index) && List[Index].MappingContext == Entry.MappingContext;
	};
	bool bChanged = false;
	bool bBaseChanged = false;
	for (int32 Index = 0; Index < FMath::Max(Applied.Num(), Wanted.Num()); ++Index)
	{
		const FSLInputContextEntry* const Old = Applied.IsValidIndex(Index) ? &Applied[Index] : nullptr;
		const FSLInputContextEntry* const New = Wanted.IsValidIndex(Index) ? &Wanted[Index] : nullptr;
		if (Old != nullptr && New != nullptr && Old->MappingContext == New->MappingContext)
		{
			continue;
		}
		bChanged = true;
		bBaseChanged |= (Old != nullptr && Old->bBlocksLower) || (New != nullptr && New->bBlocksLower);
	}
	if (!bChanged)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* const Target = Subsystem.Get())
	{
		FModifyContextOptions Options;
		// Beim Wechsel des Grundkontexts muss eine gedrückte Taste erst losgelassen werden. Sonst würde Esc das Menü
		// schließen und sofort wieder öffnen. Beim Zielen dagegen soll die Figur weiterlaufen.
		Options.bIgnoreAllPressedKeysUntilRelease = bBaseChanged;
		// Nicht sofort umbauen: Der Aufruf kommt oft mitten aus einem Eingabe-Ereignis.
		Options.bForceImmediately = false;

		for (int32 Index = 0; Index < Applied.Num(); ++Index)
		{
			if (!IsSame(Wanted, Index, Applied[Index]))
			{
				Target->RemoveMappingContext(Applied[Index].MappingContext, Options);
			}
		}
		for (int32 Index = 0; Index < Wanted.Num(); ++Index)
		{
			if (!IsSame(Applied, Index, Wanted[Index]))
			{
				Target->AddMappingContext(Wanted[Index].MappingContext, Index, Options);
			}
		}
	}
	Applied = MoveTemp(Wanted);
	OnChanged.Broadcast(bBaseChanged);
}
