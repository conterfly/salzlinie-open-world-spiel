#include "SLTestWorld.h"

#include "Engine/World.h"
#include "SLServices.h"

FSLTestWorld::FSLTestWorld()
	: Services(USLServices::Get(Game.GetWorld()))
{
	// Ohne diesen Aufruf stehen neue Actors nicht in den Listen der Welt, z. B. fehlt dann der PlayerController.
	Game.GetWorld()->InitializeActorsForPlay(FURL());
	Services->UnregisterAll();
}
