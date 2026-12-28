#include "Debug/SLDebugInputProcessor.h"

#if WITH_SL_DEBUG

#include "InputCoreTypes.h"

FSLDebugInputProcessor::FSLDebugInputProcessor(TFunction<void()> InOnToggle)
	: OnToggle(MoveTemp(InOnToggle))
{
}

void FSLDebugInputProcessor::Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor)
{
	// Die Schnittstelle verlangt die Funktion. Es gibt nichts zu tun, die Tasten kommen als Ereignisse.
}

bool FSLDebugInputProcessor::HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::F1)
	{
		if (!InKeyEvent.IsRepeat())
		{
			OnToggle();
		}
		return true;
	}

	bViewDown |= Key == EKeys::Gamepad_Special_Left;
	bMenuDown |= Key == EKeys::Gamepad_Special_Right;
	const bool bCombination = Key == EKeys::Gamepad_Special_Left || Key == EKeys::Gamepad_Special_Right;
	if (bCombination && bViewDown && bMenuDown && !InKeyEvent.IsRepeat())
	{
		OnToggle();
		return true;
	}
	return false;
}

bool FSLDebugInputProcessor::HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
	bViewDown &= InKeyEvent.GetKey() != EKeys::Gamepad_Special_Left;
	bMenuDown &= InKeyEvent.GetKey() != EKeys::Gamepad_Special_Right;
	return false;
}

#endif
