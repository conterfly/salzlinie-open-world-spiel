#include "Input/SLKeybindSettings.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedActionKeyMapping.h"
#include "EnhancedInputSubsystems.h"
#include "Input/SLInputTags.h"
#include "Input/SLInputTriggerPress.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "PlayerMappableKeySettings.h"
#include "SLLog.h"

namespace
{
	/** Jede Zuweisung hat ihren eigenen Namen und damit genau einen Platz. */
	constexpr EPlayerMappableKeySlot OnlySlot = EPlayerMappableKeySlot::First;

	ESLPressType GetPressType(const FEnhancedActionKeyMapping& Mapping)
	{
		for (const TObjectPtr<UInputTrigger>& Trigger : Mapping.Triggers)
		{
			if (const USLInputTriggerPress* const Press = Cast<USLInputTriggerPress>(Trigger))
			{
				return Press->PressType;
			}
		}
		return ESLPressType::Down;
	}
}

void USLKeybindSettings::RegisterContexts(const USLInputConfig& Config, TConstArrayView<FSLInputContextEntry> Contexts)
{
	Bindings.Reset();
	for (const FSLInputContextEntry& Entry : Contexts)
	{
		if (Entry.MappingContext == nullptr)
		{
			continue;
		}
		for (const FEnhancedActionKeyMapping& Mapping : Entry.MappingContext->GetMappings())
		{
			const UPlayerMappableKeySettings* const KeySettings = Mapping.GetPlayerMappableKeySettings();
			if (KeySettings == nullptr)
			{
				continue;
			}
			const FName MappingName = Mapping.GetMappingName();
			if (FindBinding(MappingName) != nullptr)
			{
				UE_LOG(LogSLCore, Warning, TEXT("Tastenzuweisung %s gibt es doppelt, nur die erste ist umbelegbar"), *MappingName.ToString());
				continue;
			}

			FSLKeyBinding& Binding = Bindings.AddDefaulted_GetRef();
			Binding.MappingName = MappingName;
			Binding.DisplayName = KeySettings->DisplayName;
			Binding.DisplayCategory = KeySettings->DisplayCategory;
			Binding.Action = Config.FindTag(Mapping.Action);
			Binding.Context = Entry.Context;
			Binding.Priority = Entry.Priority;
			Binding.bBlocksLower = Entry.bBlocksLower;
			Binding.PressType = GetPressType(Mapping);
			Binding.DefaultKey = Mapping.Key;
		}
		RegisterInputMappingContext(Entry.MappingContext);
	}
}

const FSLKeyBinding* USLKeybindSettings::FindBinding(FName MappingName) const
{
	return Bindings.FindByPredicate([MappingName](const FSLKeyBinding& Item) { return Item.MappingName == MappingName; });
}

FKey USLKeybindSettings::GetCurrentKey(FName MappingName) const
{
	if (const UEnhancedPlayerMappableKeyProfile* const Profile = GetActiveKeyProfile())
	{
		if (const FKeyMappingRow* const Row = Profile->FindKeyMappingRow(MappingName))
		{
			for (const FPlayerKeyMapping& Mapping : Row->Mappings)
			{
				if (Mapping.GetSlot() == OnlySlot)
				{
					return Mapping.GetCurrentKey();
				}
			}
		}
	}
	const FSLKeyBinding* const Binding = FindBinding(MappingName);
	return Binding != nullptr ? Binding->DefaultKey : FKey();
}

TArray<FKey> USLKeybindSettings::GetKeysForAction(const FGameplayTag& Action, ESLInputContext Context, ESLInputDevice Device) const
{
	TArray<FKey> Keys;
	for (const FSLKeyBinding& Binding : Bindings)
	{
		if (Binding.Action == Action && Binding.Context == Context && Binding.GetDevice() == Device)
		{
			Keys.Add(GetCurrentKey(Binding.MappingName));
		}
	}
	return Keys;
}

TArray<FName> USLKeybindSettings::FindConflicts(FName MappingName, const FKey& Key) const
{
	TArray<FName> Conflicts;
	const FSLKeyBinding* const Binding = FindBinding(MappingName);
	if (Binding == nullptr)
	{
		return Conflicts;
	}
	for (const FSLKeyBinding& Other : Bindings)
	{
		if (Binding->ConflictsWith(Other, Key, GetCurrentKey(Other.MappingName)))
		{
			Conflicts.Add(Other.MappingName);
		}
	}
	return Conflicts;
}

void USLKeybindSettings::MapPlayerKey(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& FailureReason)
{
	if (const FSLKeyBinding* const Binding = FindBinding(InArgs.MappingName))
	{
		if (!Binding->AcceptsKey(InArgs.NewKey))
		{
			FailureReason.AddTag(SLInputTags::Failure_WrongKey);
			return;
		}
		const TArray<FName> Conflicts = FindConflicts(InArgs.MappingName, InArgs.NewKey);
		if (Conflicts.Num() > 0)
		{
			FailureReason.AddTag(SLInputTags::Failure_Conflict);
			OnKeyConflict.Broadcast(InArgs.MappingName, Conflicts);
			return;
		}
	}
	Super::MapPlayerKey(InArgs, FailureReason);
}

ESLRebindResult USLKeybindSettings::Rebind(FName MappingName, const FKey& NewKey)
{
	if (FindBinding(MappingName) == nullptr)
	{
		return ESLRebindResult::UnknownMapping;
	}

	FMapPlayerKeyArgs Args;
	Args.MappingName = MappingName;
	Args.Slot = OnlySlot;
	Args.NewKey = NewKey;
	FGameplayTagContainer Reasons;
	MapPlayerKey(Args, Reasons);

	if (Reasons.HasTagExact(SLInputTags::Failure_WrongKey))
	{
		return ESLRebindResult::WrongKey;
	}
	if (Reasons.HasTagExact(SLInputTags::Failure_Conflict))
	{
		return ESLRebindResult::Conflict;
	}
	if (!Reasons.IsEmpty() || GetCurrentKey(MappingName) != NewKey)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Umbelegen von %s auf %s abgelehnt: %s"), *MappingName.ToString(), *NewKey.ToString(), *Reasons.ToString());
		return ESLRebindResult::Failed;
	}
	RefreshMappings();
	return ESLRebindResult::Success;
}

ESLRebindResult USLKeybindSettings::ResetBinding(FName MappingName)
{
	const FSLKeyBinding* const Binding = FindBinding(MappingName);
	return Binding != nullptr ? Rebind(MappingName, Binding->DefaultKey) : ESLRebindResult::UnknownMapping;
}

void USLKeybindSettings::ResetAllBindings()
{
	// Ohne Konfliktprüfung: Unterwegs sind Doppelbelegungen möglich, am Ende gilt wieder der Standard.
	for (const FSLKeyBinding& Binding : Bindings)
	{
		FMapPlayerKeyArgs Args;
		Args.MappingName = Binding.MappingName;
		Args.Slot = OnlySlot;
		FGameplayTagContainer Reasons;
		ResetAllPlayerKeysInRow(Args, Reasons);
		if (!Reasons.IsEmpty())
		{
			UE_LOG(LogSLCore, Warning, TEXT("Zuruecksetzen von %s abgelehnt: %s"), *Binding.MappingName.ToString(), *Reasons.ToString());
		}
	}
	RefreshMappings();
}

void USLKeybindSettings::SaveChanges()
{
	ApplySettings();
	AsyncSaveSettings();
}

void USLKeybindSettings::SetTuning(const FSLInputTuning& NewTuning)
{
	CustomTuning = NewTuning.GetClamped();
	bHasCustomTuning = true;
}

void USLKeybindSettings::SetDefaultTuning(const FSLInputTuning& NewTuning)
{
	DefaultTuning = NewTuning.GetClamped();
	// Werte aus einem alten oder beschädigten Spielstand
	CustomTuning = CustomTuning.GetClamped();
}

void USLKeybindSettings::ResetTuning()
{
	bHasCustomTuning = false;
}

void USLKeybindSettings::RefreshMappings() const
{
	UEnhancedInputLocalPlayerSubsystem* const Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Subsystem != nullptr)
	{
		FModifyContextOptions Options;
		// Die Taste, die gerade zugewiesen wurde, ist meist noch gedrückt.
		Options.bIgnoreAllPressedKeysUntilRelease = true;
		Options.bForceImmediately = false;
		Subsystem->RequestRebuildControlMappings(Options);
	}
}
