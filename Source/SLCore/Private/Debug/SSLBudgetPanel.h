// Leistungsanzeige oben links auf dem Bildschirm.

#pragma once

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLBudgetOverlay.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class STextBlock;

class SSLBudgetPanel final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSLBudgetPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Neue Texte. Zwischen zwei Aufrufen zeichnet Slate die gemerkten Zeilen, ohne sie neu aufzubauen. */
	void SetRows(const TArray<FSLBudgetOverlay::FRow>& Rows);

private:
	TSharedPtr<SVerticalBox> Box;
	TArray<TSharedPtr<STextBlock>> Lines;
};

#endif
