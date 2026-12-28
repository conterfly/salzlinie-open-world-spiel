#include "Debug/SSLDebugMenu.h"

#if WITH_SL_DEBUG

#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "SLDebugMenu"

namespace
{
	constexpr float MenuWidth = 720.0f;
	constexpr float ListHeight = 420.0f;

	/** So viele Zeilen der Ausgabe passen unter die Liste. */
	constexpr int32 MaxOutputCount = 8;
}

void SSLDebugMenu::Construct(const FArguments& InArgs, const TArray<FSLDebugCommand>& Commands)
{
	OnRun = InArgs._OnRun;
	OnReport = InArgs._OnReport;
	OnClose = InArgs._OnClose;
	Model.SetCommands(Commands);

	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBox)
		.WidthOverride(MenuWidth)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox"))
			.BorderBackgroundColor(FLinearColor(0.01f, 0.012f, 0.016f, 0.95f))
			.Padding(FMargin(16.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SAssignNew(SearchBox, SSearchBox)
					.HintText(LOCTEXT("SearchHint", "Suchen, z. B. weather rain oder time 21.5"))
					.OnTextChanged(this, &SSLDebugMenu::HandleSearch)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 8.0f))
				[
					SAssignNew(CategoryText, STextBlock)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SBox)
					.HeightOverride(ListHeight)
					[
						SAssignNew(List, SListView<TSharedPtr<FSLDebugEntry>>)
						.ListItemsSource(&Model.GetEntries())
						.SelectionMode(ESelectionMode::Single)
						.OnGenerateRow(this, &SSLDebugMenu::MakeRow)
						.OnSelectionChanged(this, &SSLDebugMenu::HandleSelected)
						.OnMouseButtonDoubleClick(this, &SSLDebugMenu::HandleDoubleClick)
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 8.0f))
				[
					SAssignNew(HelpText, STextBlock)
					.AutoWrapText(true)
					.ColorAndOpacity(FLinearColor(0.6f, 0.75f, 0.9f))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SAssignNew(OutputText, STextBlock)
					.AutoWrapText(true)
					.Font(FCoreStyle::GetDefaultFontStyle("Mono", 9))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SAssignNew(ReportBox, SEditableTextBox)
						.HintText(LOCTEXT("ReportHint", "Was ist passiert?"))
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
					[
						SNew(SButton)
						.Text(LOCTEXT("ReportButton", "Fehler melden"))
						.OnClicked(this, &SSLDebugMenu::HandleReport)
					]
				]
			]
		]
	];
	Refresh();
}

TSharedPtr<SWidget> SSLDebugMenu::GetFocusTarget() const
{
	return SearchBox;
}

TSharedRef<ITableRow> SSLDebugMenu::MakeRow(TSharedPtr<FSLDebugEntry> Entry, const TSharedRef<STableViewBase>& OwnerTable) const
{
	return SNew(STableRow<TSharedPtr<FSLDebugEntry>>, OwnerTable)
	[
		SNew(STextBlock)
		.Text(FText::FromString(Entry->Label))
	];
}

FReply SSLDebugMenu::OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right)
	{
		OnClose.ExecuteIfBound();
	}
	else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
	{
		StepSelection(1);
	}
	else if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
	{
		StepSelection(-1);
	}
	else if (Key == EKeys::Tab || Key == EKeys::Gamepad_RightShoulder)
	{
		StepCategory(InKeyEvent.IsShiftDown() ? -1 : 1);
	}
	else if (Key == EKeys::Gamepad_LeftShoulder)
	{
		StepCategory(-1);
	}
	else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (ReportBox->HasKeyboardFocus() || ReportBox->HasFocusedDescendants())
		{
			return HandleReport();
		}
		RunSelected();
	}
	else
	{
		return SCompoundWidget::OnPreviewKeyDown(MyGeometry, InKeyEvent);
	}
	return FReply::Handled();
}

void SSLDebugMenu::HandleSearch(const FText& Text)
{
	Model.SetSearch(Text.ToString());
	Refresh();
}

void SSLDebugMenu::StepCategory(int32 Direction)
{
	Model.StepCategory(Direction);
	Refresh();
}

void SSLDebugMenu::Refresh()
{
	const int32 Index = Model.GetCategoryIndex();
	CategoryText->SetText(FText::Format(LOCTEXT("Category", "Kategorie: {0}  ({1} von {2}, Tab wechselt)"),
		FText::FromString(Model.GetCategories()[Index]), Index + 1, Model.GetCategories().Num()));
	List->RequestListRefresh();
	SelectedIndex = 0;
	StepSelection(0);
}

void SSLDebugMenu::StepSelection(int32 Direction)
{
	const TArray<TSharedPtr<FSLDebugEntry>>& Entries = Model.GetEntries();
	if (Entries.IsEmpty())
	{
		List->ClearSelection();
		HelpText->SetText(LOCTEXT("NoMatch", "Kein Befehl passt"));
		return;
	}
	SelectedIndex = FMath::Clamp(SelectedIndex + Direction, 0, Entries.Num() - 1);
	List->SetSelection(Entries[SelectedIndex], ESelectInfo::Direct);
	List->RequestScrollIntoView(Entries[SelectedIndex]);
}

void SSLDebugMenu::HandleSelected(TSharedPtr<FSLDebugEntry> Entry, ESelectInfo::Type SelectInfo)
{
	if (Entry.IsValid())
	{
		SelectedIndex = FMath::Max(0, Model.GetEntries().IndexOfByKey(Entry));
		HelpText->SetText(FText::FromString(Entry->Line + TEXT("\n") + Entry->Help));
	}
}

void SSLDebugMenu::HandleDoubleClick(TSharedPtr<FSLDebugEntry> Entry)
{
	HandleSelected(Entry, ESelectInfo::OnMouseClick);
	RunSelected();
}

void SSLDebugMenu::RunSelected()
{
	if (!Model.GetEntries().IsValidIndex(SelectedIndex) || !OnRun.IsBound())
	{
		return;
	}
	// Kopie, denn der Befehl kann das Menü schließen.
	const TSharedRef<SWidget> KeepAlive = AsShared();
	const FString Line = Model.GetEntries()[SelectedIndex]->Line;
	TArray<FString> Output = OnRun.Execute(Line);
	if (Output.IsEmpty())
	{
		Output.Add(TEXT("Ausgefuehrt: ") + Line);
	}
	if (Output.Num() > MaxOutputCount)
	{
		Output.RemoveAt(0, Output.Num() - MaxOutputCount);
	}
	OutputText->SetText(FText::FromString(FString::Join(Output, TEXT("\n"))));
}

FReply SSLDebugMenu::HandleReport()
{
	OnReport.ExecuteIfBound(ReportBox->GetText().ToString());
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE

#endif
