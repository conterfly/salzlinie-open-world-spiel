// Konsolenbefehle zum Speichern:
//
//   sl.Save.Slot 1   auf Platz 1 bis 10 speichern, a speichert auf den ältesten automatischen Platz
//   sl.Load.Slot 1   Platz 1 bis 10 laden, a1 bis a3 sind die automatischen Plätze
//   sl.Save.List     alle belegten Plätze ins Log

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Save/SLSaveSettings.h"
#include "Save/SLSaveSubsystem.h"
#include "SLLog.h"

namespace
{
	/** nullptr mit Hinweis im Log, wenn kein Spiel läuft. */
	USLSaveSubsystem* FindSaveSystem(const UWorld* World)
	{
		USLSaveSubsystem* const System = USLSaveSubsystem::Get(World);
		if (System == nullptr)
		{
			UE_LOG(LogSLCore, Error, TEXT("Kein laufendes Spiel. Zuerst Play druecken"));
		}
		return System;
	}

	/** „3“ ist Platz 3, „a2“ der zweite automatische Platz, „a“ irgendein automatischer. */
	FSLSaveSlot ParseSlot(const TArray<FString>& Args)
	{
		const FString Text = Args.IsEmpty() ? FString() : Args[0].ToLower();
		return Text.StartsWith(TEXT("a")) ? FSLSaveSlot::Auto(FCString::Atoi(*Text.RightChop(1))) : FSLSaveSlot::Manual(FCString::Atoi(*Text));
	}

	void SaveSlot(const TArray<FString>& Args, UWorld* World)
	{
		if (USLSaveSubsystem* const System = FindSaveSystem(World))
		{
			System->SaveAsync(ParseSlot(Args));
		}
	}

	void LoadSlot(const TArray<FString>& Args, UWorld* World)
	{
		if (USLSaveSubsystem* const System = FindSaveSystem(World))
		{
			System->LoadAsync(ParseSlot(Args));
		}
	}

	void PrintSlot(const FSLSaveStore& Store, const FSLSaveSlot& Slot)
	{
		FSLSaveHeader Header;
		if (Store.ReadHeader(Slot, Header))
		{
			UE_LOG(LogSLCore, Display, TEXT("%s: %s UTC, Spieltag %d, %.2f Uhr, %s, Fassung %d"),
				*Slot.GetFileStem(), *Header.Time.ToString(), Header.GameDay, Header.GameHour, *Header.Map, Header.Version);
		}
	}

	void ListSlots(UWorld* World)
	{
		const USLSaveSubsystem* const System = FindSaveSystem(World);
		if (System == nullptr)
		{
			return;
		}
		for (int32 Index = 1; Index <= System->GetSettings().ManualSlotCount; ++Index)
		{
			PrintSlot(System->GetStore(), FSLSaveSlot::Manual(Index));
		}
		for (int32 Index = 1; Index <= System->GetSettings().AutoSlotCount; ++Index)
		{
			PrintSlot(System->GetStore(), FSLSaveSlot::Auto(Index));
		}
	}

	const FSLDebugPresets SavePresets(TEXT("sl.Save.Slot"), { TEXT("1"), TEXT("2"), TEXT("3"), TEXT("a") });
	const FSLDebugPresets LoadPresets(TEXT("sl.Load.Slot"), { TEXT("1"), TEXT("2"), TEXT("3"), TEXT("a1"), TEXT("a2"), TEXT("a3") });

	const FAutoConsoleCommandWithWorldAndArgs SaveSlotCommand(
		TEXT("sl.Save.Slot"),
		TEXT("Speichert auf einen Platz, z. B. sl.Save.Slot 1. Mit a auf den aeltesten automatischen Platz"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SaveSlot));

	const FAutoConsoleCommandWithWorldAndArgs LoadSlotCommand(
		TEXT("sl.Load.Slot"),
		TEXT("Laedt einen Platz, z. B. sl.Load.Slot 1 oder sl.Load.Slot a2 fuer den zweiten automatischen"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&LoadSlot));

	const FAutoConsoleCommandWithWorld ListSlotsCommand(
		TEXT("sl.Save.List"),
		TEXT("Schreibt alle belegten Speicherplaetze mit Zeit und Karte ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&ListSlots));
}

#endif
