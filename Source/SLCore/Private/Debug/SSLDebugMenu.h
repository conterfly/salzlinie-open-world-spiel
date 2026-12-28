// Debug-Menü: Suchfeld, Kategorien, Liste und Ausgabe des letzten Befehls.
//
// Tastatur: tippen sucht, Pfeile wählen, Enter führt aus, Tab wechselt die Kategorie, Esc oder F1 schließt.
// Gamepad: Steuerkreuz wählt, A führt aus, LB und RB wechseln die Kategorie, B schließt.

#pragma once

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugMenuModel.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class ITableRow;
class SEditableTextBox;
class SSearchBox;
class STableViewBase;
class STextBlock;

/** Führt eine Zeile aus und liefert, was sie ins Log schreibt. */
DECLARE_DELEGATE_RetVal_OneParam(TArray<FString>, FSLRunDebugLine, const FString& /*Line*/);
DECLARE_DELEGATE_OneParam(FSLReportBug, const FString& /*Description*/);

class SSLDebugMenu final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSLDebugMenu) {}
		SLATE_EVENT(FSLRunDebugLine, OnRun)
		SLATE_EVENT(FSLReportBug, OnReport)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TArray<FSLDebugCommand>& Commands);

	/** Dorthin gehört der Tastaturfokus nach dem Öffnen. */
	TSharedPtr<SWidget> GetFocusTarget() const;

	virtual FReply OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	TSharedRef<ITableRow> MakeRow(TSharedPtr<FSLDebugEntry> Entry, const TSharedRef<STableViewBase>& OwnerTable) const;
	void HandleSearch(const FText& Text);
	void HandleSelected(TSharedPtr<FSLDebugEntry> Entry, ESelectInfo::Type SelectInfo);
	void HandleDoubleClick(TSharedPtr<FSLDebugEntry> Entry);
	FReply HandleReport();

	void StepSelection(int32 Direction);
	void StepCategory(int32 Direction);
	void RunSelected();

	/** Zeigt Liste und Kategorie neu an und wählt die erste Zeile. */
	void Refresh();

	FSLDebugMenuModel Model;
	FSLRunDebugLine OnRun;
	FSLReportBug OnReport;
	FSimpleDelegate OnClose;

	TSharedPtr<SSearchBox> SearchBox;
	TSharedPtr<SEditableTextBox> ReportBox;
	TSharedPtr<SListView<TSharedPtr<FSLDebugEntry>>> List;
	TSharedPtr<STextBlock> CategoryText;
	TSharedPtr<STextBlock> HelpText;
	TSharedPtr<STextBlock> OutputText;
	int32 SelectedIndex = 0;
};

#endif
