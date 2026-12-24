#include "SLTestGame.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "SLGameInstance.h"

FSLTestGame::FSLTestGame()
{
	GameInstance = NewObject<USLGameInstance>(GEngine);
	GameInstance->AddToRoot();

	// Legt Weltkontext und leere Welt an und ruft Init auf.
	GameInstance->InitializeStandalone();
	World = GameInstance->GetWorld();
}

FSLTestGame::~FSLTestGame()
{
	GameInstance->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(/*bInformEngineOfWorld*/ false);
	GameInstance->RemoveFromRoot();
}
