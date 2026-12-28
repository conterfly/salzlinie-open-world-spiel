// Budgetkategorien der CPU aus Master 5.

#pragma once

#include "CoreMinimal.h"

#include "SLPerfCategory.generated.h"

UENUM(BlueprintType)
enum class ESLPerfCategory : uint8
{
	Ai,
	Physics,
	Animation,
	Gameplay,
	Streaming,
	UiAudio,
	Count UMETA(Hidden)
};
