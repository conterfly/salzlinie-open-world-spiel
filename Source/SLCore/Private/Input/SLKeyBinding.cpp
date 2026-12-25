#include "Input/SLKeyBinding.h"

#include "Input/SLInputDefaults.h"

namespace
{
	using FControlList = TArray<FKey, TInlineAllocator<2>>;

	/** Zerlegt eine Taste in die Bedienelemente, die sie belegt. */
	FControlList GetControls(const FKey& Key)
	{
		if (Key == EKeys::Gamepad_Left2D)
		{
			return { EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY };
		}
		if (Key == EKeys::Gamepad_Right2D)
		{
			return { EKeys::Gamepad_RightX, EKeys::Gamepad_RightY };
		}
		if (Key == EKeys::Mouse2D)
		{
			return { EKeys::MouseX, EKeys::MouseY };
		}
		if (Key == EKeys::MouseWheelAxis)
		{
			return { EKeys::MouseScrollUp, EKeys::MouseScrollDown };
		}
		if (Key == EKeys::Gamepad_LeftTriggerAxis)
		{
			return { EKeys::Gamepad_LeftTrigger };
		}
		if (Key == EKeys::Gamepad_RightTriggerAxis)
		{
			return { EKeys::Gamepad_RightTrigger };
		}
		if (Key == EKeys::Gamepad_LeftStick_Left || Key == EKeys::Gamepad_LeftStick_Right)
		{
			return { EKeys::Gamepad_LeftX };
		}
		if (Key == EKeys::Gamepad_LeftStick_Up || Key == EKeys::Gamepad_LeftStick_Down)
		{
			return { EKeys::Gamepad_LeftY };
		}
		if (Key == EKeys::Gamepad_RightStick_Left || Key == EKeys::Gamepad_RightStick_Right)
		{
			return { EKeys::Gamepad_RightX };
		}
		if (Key == EKeys::Gamepad_RightStick_Up || Key == EKeys::Gamepad_RightStick_Down)
		{
			return { EKeys::Gamepad_RightY };
		}
		return { Key };
	}

	bool IsAxis(const FKey& Key)
	{
		return Key.IsAxis1D() || Key.IsAxis2D() || Key.IsAxis3D();
	}
}

ESLInputDevice FSLKeyBinding::GetDevice() const
{
	return DefaultKey.IsGamepadKey() ? ESLInputDevice::Gamepad : ESLInputDevice::KeyboardMouse;
}

bool FSLKeyBinding::AcceptsKey(const FKey& Key) const
{
	if (!Key.IsValid() || Key == EKeys::AnyKey || Key.IsTouch() || Key.IsGesture() || Key.IsGamepadKey() != DefaultKey.IsGamepadKey())
	{
		return false;
	}
	if (DefaultKey.IsAxis2D())
	{
		return Key.IsAxis2D();
	}
	if (FSLInputDefaults::IsStick(DefaultKey))
	{
		// Eine Taste kennt nur eine Richtung, eine Stickachse hat zwei.
		return Key.IsAxis1D() && FSLInputDefaults::IsStick(Key);
	}
	if (DefaultKey.IsAxis1D())
	{
		// Gas und Bremse: Trigger oder eine einfache Taste.
		return !Key.IsAxis2D() && !Key.IsAxis3D() && !FSLInputDefaults::IsStick(Key);
	}
	return !IsAxis(Key);
}

bool FSLKeyBinding::ConflictsWith(const FSLKeyBinding& Other, const FKey& Key, const FKey& OtherKey) const
{
	if (MappingName == Other.MappingName || !SharesControl(Key, OtherKey))
	{
		return false;
	}
	if (Context != Other.Context)
	{
		// Zwei Kontexte bekommen nur dann gleichzeitig Eingaben, wenn der obere den unteren nicht verdeckt.
		const bool bUpperBlocks = Priority == Other.Priority
			? bBlocksLower || Other.bBlocksLower
			: (Priority > Other.Priority ? bBlocksLower : Other.bBlocksLower);
		if (bUpperBlocks)
		{
			return false;
		}
	}
	const bool bTapAndHold = (PressType == ESLPressType::Tap && Other.PressType == ESLPressType::Hold)
		|| (PressType == ESLPressType::Hold && Other.PressType == ESLPressType::Tap);
	return !bTapAndHold;
}

bool FSLKeyBinding::SharesControl(const FKey& A, const FKey& B)
{
	const FControlList ControlsB = GetControls(B);
	return GetControls(A).ContainsByPredicate([&ControlsB](const FKey& Control) { return ControlsB.Contains(Control); });
}
