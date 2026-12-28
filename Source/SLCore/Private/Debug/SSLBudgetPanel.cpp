#include "Debug/SSLBudgetPanel.h"

#if WITH_SL_DEBUG

#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SInvalidationPanel.h"
#include "Widgets/Text/STextBlock.h"

void SSLBudgetPanel::Construct(const FArguments& InArgs)
{
	// Klicks gehen durch die Anzeige hindurch ins Spiel.
	SetVisibility(EVisibility::HitTestInvisible);
	ChildSlot
	.HAlign(HAlign_Left)
	.VAlign(VAlign_Top)
	.Padding(FMargin(16.0f, 48.0f))
	[
		SNew(SInvalidationPanel)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
			.BorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f))
			.Padding(FMargin(8.0f))
			[
				SAssignNew(Box, SVerticalBox)
			]
		]
	];
}

void SSLBudgetPanel::SetRows(const TArray<FSLBudgetOverlay::FRow>& Rows)
{
	while (Lines.Num() < Rows.Num())
	{
		TSharedPtr<STextBlock> Line;
		Box->AddSlot()
		.AutoHeight()
		[
			SAssignNew(Line, STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 10))
		];
		Lines.Add(Line);
	}
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const bool bUsed = Rows.IsValidIndex(Index);
		Lines[Index]->SetText(bUsed ? FText::FromString(Rows[Index].Text) : FText::GetEmpty());
		Lines[Index]->SetColorAndOpacity(bUsed && Rows[Index].bOver ? FLinearColor(1.0f, 0.25f, 0.2f) : FLinearColor::White);
	}
}

#endif
