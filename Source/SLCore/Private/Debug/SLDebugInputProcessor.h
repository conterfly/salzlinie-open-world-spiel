// Fängt F1 und die Gamepad-Kombination ab, bevor Spiel, Konsole und Editor sie sehen.
// Im Editor schaltet F1 sonst auf die Drahtgitter-Ansicht um.

#pragma once

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Framework/Application/IInputProcessor.h"
#include "Templates/Function.h"

class FSLDebugInputProcessor final : public IInputProcessor
{
public:
	explicit FSLDebugInputProcessor(TFunction<void()> InOnToggle);

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override;
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
	virtual const TCHAR* GetDebugName() const override { return TEXT("SLDebugMenu"); }

private:
	TFunction<void()> OnToggle;

	/** Ansicht- und Menütaste gehalten. Zusammen öffnen sie das Debug-Menü. */
	bool bViewDown = false;
	bool bMenuDown = false;
};

#endif
