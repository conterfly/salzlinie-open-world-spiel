// Zeilen der Leistungsanzeige: Bildzeit, CPU je Budgetkategorie aus Master 5, GPU und Speicher. Ohne Oberfläche, die baut SSLBudgetPanel.

#pragma once

#include "CoreMinimal.h"
#include "Perf/SLPerfCategory.h"

class USLPerfBudgets;

class SLCORE_API FSLBudgetOverlay
{
public:
	struct FRow
	{
		FString Text;

		/** Über dem Budget, die Zeile wird rot. */
		bool bOver = false;
	};

	/** Viermal je Sekunde. Öfter kann niemand mitlesen, und die Anzeige selbst soll nichts kosten. */
	static constexpr double UpdateSec = 0.25;

	explicit FSLBudgetOverlay(const USLPerfBudgets& InBudgets);

	/** Einmal je Bild. true, wenn es neue Zeilen gibt. */
	bool Update(double NowSec, uint64 FrameNumber);

	const TArray<FRow>& GetRows() const { return Rows; }

private:
	void AddRow(const FString& Name, double Value, double Budget, int32 DigitCount, const TCHAR* Unit);

	const USLPerfBudgets& Budgets;
	TArray<FRow> Rows;
	double LastSec = -1.0;
	uint64 LastFrame = 0;
};
