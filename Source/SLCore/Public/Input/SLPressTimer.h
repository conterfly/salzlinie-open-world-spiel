// Unterscheidet Tippen und Halten einer Taste.

#pragma once

#include "CoreMinimal.h"
#include "Input/SLInputTypes.h"

/** Einmal je Frame mit dem Tastenzustand füttern. Zeiten in echten Sekunden, damit Zeitlupe und Pause nicht stören. */
class SLCORE_API FSLPressTimer
{
public:
	/** true, solange die Aktion ausgelöst ist: beim Tippen einen Frame lang, beim Halten bis zum Loslassen. */
	bool Update(bool bIsDown, double Now, ESLPressType PressType, float HoldTime);

	/** Verwirft einen Druck, der bis zu diesem Zeitpunkt begann. Er löst bis zum Loslassen nichts mehr aus. */
	void CancelPressBefore(double Time);

private:
	double PressedAt = 0.0;
	bool bWasDown = false;
	bool bCancelled = false;
};
