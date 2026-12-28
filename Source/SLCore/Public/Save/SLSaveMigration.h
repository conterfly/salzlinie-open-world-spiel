// Hebt alte Spielstände Schritt für Schritt auf die aktuelle Fassung.

#pragma once

#include "CoreMinimal.h"
#include "Save/SLSaveTypes.h"
#include "Templates/Function.h"
#include "UObject/Object.h"

#include "SLSaveMigration.generated.h"

struct FSLSaveData;

/**
 * Kette von Fassung n zu n+1. Die aktuelle Fassung ist die erste plus die Zahl der Schritte.
 *
 * Neue Fassung anlegen: in AddProjectSteps einen Schritt anhängen und einen Test dazu schreiben.
 * Schritte laufen im Hintergrund und dürfen nur die übergebenen Daten ändern, keine UObjects anfassen.
 */
UCLASS()
class SLCORE_API USLSaveMigration final : public UObject
{
	GENERATED_BODY()

public:
	/** Ändert die Daten von Fassung n zu n+1. false, wenn die Daten nicht dazu passen. */
	using FStep = TFunction<bool(FSLSaveData& /*Data*/)>;

	static constexpr int32 FirstVersion = 1;

	/** So viele Fassungen zurück bleiben lesbar. */
	static constexpr int32 MaxAge = 5;

	/** Alle Schritte dieses Projekts. */
	void AddProjectSteps();

	void AddStep(FStep Step) { Steps.Add(MoveTemp(Step)); }

	int32 GetCurrentVersion() const { return FirstVersion + Steps.Num(); }

	/** Ok, TooOld, TooNew oder Damaged. Danach steht die aktuelle Fassung im Kopf. */
	ESLSaveResult Run(FSLSaveData& Data) const;

private:
	/** Schritt i führt von Fassung FirstVersion + i zur nächsten. */
	TArray<FStep> Steps;
};
