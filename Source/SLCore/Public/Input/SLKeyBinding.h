// Eine umbelegbare Tastenzuweisung und die Regeln, wann zwei sich stören.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Input/SLInputTypes.h"
#include "InputCoreTypes.h"

struct SLCORE_API FSLKeyBinding
{
	/** Eindeutig, z. B. OnFoot.Jump.Keyboard */
	FName MappingName;

	/** Für das Menü, z. B. „Bewegen (vor)“. */
	FText DisplayName;

	/** Für das Menü, z. B. „Zu Fuß“. */
	FText DisplayCategory;

	FGameplayTag Action;
	ESLInputContext Context = ESLInputContext::OnFoot;
	int32 Priority = 0;
	bool bBlocksLower = true;
	ESLPressType PressType = ESLPressType::Down;
	FKey DefaultKey;

	ESLInputDevice GetDevice() const;

	/** false z. B. für eine Gamepad-Taste auf einem Tastaturplatz oder einen Stick auf einer einfachen Taste. */
	bool AcceptsKey(const FKey& Key) const;

	/** true, wenn beide Zuweisungen mit diesen Tasten gleichzeitig auslösen würden. */
	bool ConflictsWith(const FSLKeyBinding& Other, const FKey& Key, const FKey& OtherKey) const;

	/** true, wenn beide Tasten dasselbe Bedienelement sind, z. B. linker Stick und seine X-Achse. */
	static bool SharesControl(const FKey& A, const FKey& B);
};
