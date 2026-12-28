#include "SLTestEditorWorld.h"

#if WITH_EDITOR

#include "Editor.h"
#include "Engine/World.h"

FSLTestEditorWorld::FSLTestEditorWorld()
{
	// Ohne eigenen Weltkontext: Für den Editor bleibt die geöffnete Karte die einzige.
	World = UWorld::CreateWorld(EWorldType::Editor, /*bInformEngineOfWorld*/ false);
}

FSLTestEditorWorld::~FSLTestEditorWorld()
{
	// Der Rückgängig-Speicher hielte sonst Actors der zerstörten Welt fest.
	GEditor->ResetTransaction(NSLOCTEXT("SLTests", "TestWorldClosed", "Testwelt geschlossen"));
	World->DestroyWorld(/*bInformEngineOfWorld*/ false);
}

#endif
