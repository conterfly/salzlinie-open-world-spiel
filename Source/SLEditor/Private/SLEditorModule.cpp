#include "SLEditorModule.h"

#include "Modules/ModuleManager.h"
#include "SLLampTool.h"
#include "SLLog.h"
#include "SLPuddleTool.h"
#include "ToolMenus.h"

void FSLEditorModule::StartupModule()
{
	if (!IsRunningCommandlet())
	{
		UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FSLEditorModule::RegisterMenus));
	}
	UE_LOG(LogSLEditor, Log, TEXT("Modul SLEditor gestartet"));
}

void FSLEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	UE_LOG(LogSLEditor, Log, TEXT("Modul SLEditor beendet"));
}

void FSLEditorModule::RegisterMenus()
{
	const FToolMenuOwnerScoped Owner(this);
	// [PRÜFEN] Name des Menüs in 5.9. In 5.8 heißt das Menü Tools so.
	UToolMenu* const Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	FToolMenuSection& Section = Menu->FindOrAddSection("Salzlinie", NSLOCTEXT("SLEditor", "MenuSection", "Salzlinie"));
	Section.AddMenuEntry("SLBuildPuddleMasks",
		NSLOCTEXT("SLEditor", "BuildPuddleMasks", "Build Puddle Masks"),
		NSLOCTEXT("SLEditor", "BuildPuddleMasksTip", "Sucht alle Senken an Stra\u00DFen und H\u00E4usern und legt fest, wo bei Regen Pf\u00FCtzen stehen. Danach speichern."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&USLPuddleTool::RunFromMenu)));
	Section.AddMenuEntry("SLBuildStreetLamps",
		NSLOCTEXT("SLEditor", "BuildStreetLamps", "Build Street Lamps"),
		NSLOCTEXT("SLEditor", "BuildStreetLampsTip", "Stellt Laternen an alle Stra\u00DFen und teilt das Stromnetz in Viertel. Danach speichern."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&USLLampTool::RunFromMenu)));
}

IMPLEMENT_MODULE(FSLEditorModule, SLEditor)
