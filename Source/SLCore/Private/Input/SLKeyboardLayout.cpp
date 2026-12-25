#include "Input/SLKeyboardLayout.h"

#include "EnhancedActionKeyMapping.h"
#include "InputMappingContext.h"
#include "UObject/Package.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <winuser.h>
#include "Windows/HideWindowsPlatformTypes.h"

namespace
{
	struct FLetterPosition
	{
		FKey Key;
		uint32 ScanCode;
	};

	/** Positionscodes der Buchstaben (Scancode-Satz 1), Zeile für Zeile. */
	const TArray<FLetterPosition>& GetLetterPositions()
	{
		static const TArray<FLetterPosition> Positions = {
			{ EKeys::Q, 0x10 }, { EKeys::W, 0x11 }, { EKeys::E, 0x12 }, { EKeys::R, 0x13 }, { EKeys::T, 0x14 },
			{ EKeys::Y, 0x15 }, { EKeys::U, 0x16 }, { EKeys::I, 0x17 }, { EKeys::O, 0x18 }, { EKeys::P, 0x19 },
			{ EKeys::A, 0x1E }, { EKeys::S, 0x1F }, { EKeys::D, 0x20 }, { EKeys::F, 0x21 }, { EKeys::G, 0x22 },
			{ EKeys::H, 0x23 }, { EKeys::J, 0x24 }, { EKeys::K, 0x25 }, { EKeys::L, 0x26 },
			{ EKeys::Z, 0x2C }, { EKeys::X, 0x2D }, { EKeys::C, 0x2E }, { EKeys::V, 0x2F }, { EKeys::B, 0x30 },
			{ EKeys::N, 0x31 }, { EKeys::M, 0x32 },
		};
		return Positions;
	}
}
#endif

FKey FSLKeyboardLayout::ToActiveLayout(const FKey& UsKey)
{
#if PLATFORM_WINDOWS
	for (const FLetterPosition& Position : GetLetterPositions())
	{
		if (Position.Key == UsKey)
		{
			const HKL Layout = ::GetKeyboardLayout(0);
			const uint32 VirtualKey = ::MapVirtualKeyExW(Position.ScanCode, MAPVK_VSC_TO_VK_EX, Layout);
			const uint32 Character = ::MapVirtualKeyExW(VirtualKey, MAPVK_VK_TO_CHAR, Layout);
			const FKey LayoutKey = FInputKeyManager::Get().GetKeyFromCodes(VirtualKey, Character);
			return LayoutKey.IsValid() ? LayoutKey : UsKey;
		}
	}
#endif
	return UsKey;
}

UInputMappingContext* FSLKeyboardLayout::LocalizeContext(UInputMappingContext* Context, UObject* Outer)
{
	if (Context == nullptr)
	{
		return nullptr;
	}
	const bool bFits = !Context->GetMappings().ContainsByPredicate([](const FEnhancedActionKeyMapping& Mapping) { return ToActiveLayout(Mapping.Key) != Mapping.Key; });
	if (bFits)
	{
		return Context;
	}

	// Das Asset selbst bleibt unverändert, es gilt für alle Layouts.
	UInputMappingContext* const Localized = DuplicateObject<UInputMappingContext>(Context, Outer != nullptr ? Outer : GetTransientPackage());
	for (int32 Index = 0; Index < Localized->GetMappings().Num(); ++Index)
	{
		FEnhancedActionKeyMapping& Mapping = Localized->GetMapping(Index);
		Mapping.Key = ToActiveLayout(Mapping.Key);
	}
	return Localized;
}
