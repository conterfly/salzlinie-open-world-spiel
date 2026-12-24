#include "SLGameInstanceLookup.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

UGameInstance* SLCore::FindGameInstance(const UObject* WorldContext)
{
	if (WorldContext == nullptr)
	{
		return nullptr;
	}

	if (const UGameInstance* const GameInstance = Cast<UGameInstance>(WorldContext))
	{
		return const_cast<UGameInstance*>(GameInstance);
	}

	const UWorld* const World = WorldContext->GetWorld();
	return World ? World->GetGameInstance() : nullptr;
}
