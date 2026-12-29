// Gestreute Bäume. An einem dünnen Stamm prallen nur Figuren ab, Autos fahren ihn um. An einem dicken bleibt alles stehen.

#pragma once

#include "CoreMinimal.h"
#include "SLBushComponent.h"

#include "SLTreeComponent.generated.h"

UCLASS(ClassGroup = "SL", meta = (BlueprintSpawnableComponent))
class SLWORLD_API USLTreeComponent final : public USLBushComponent
{
	GENERATED_BODY()

public:
	/** Collision Preset für dünne Stämme aus DefaultEngine.ini. Dicke bekommen BlockAll. */
	static const FName ThinProfileName;

	USLTreeComponent();
};
