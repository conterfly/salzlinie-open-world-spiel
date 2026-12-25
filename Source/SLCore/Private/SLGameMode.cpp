#include "SLGameMode.h"

#include "SLPlayerController.h"

ASLGameMode::ASLGameMode()
{
	PlayerControllerClass = ASLPlayerController::StaticClass();
}
