// Ersatz für ISLEffects, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLEffects.h"
#include "UObject/Object.h"

#include "SLNullEffects.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullEffects final : public UObject, public ISLEffects
{
	GENERATED_BODY()

public:
	virtual bool Play(const FGameplayTag& Effect, const FVector& Place, const FVector& Normal, float Strength01, const FVector& MoveMs) override { return false; }
	virtual bool PlayImpact(const FVector& Place, const FVector& Normal, float Strength01) override { return false; }
	virtual int32 Start(const FGameplayTag& Effect, const FVector& Place, const FVector& Normal, float Strength01) override { return 0; }
	virtual void Stop(int32 EffectId) override {}
	virtual void AddTireMotion(const FSLTireMotion& Motion, const FSLSurfaceState& Ground) override {}
	virtual void AddStep(const FSLFootprint& Print, const FSLSurfaceState& Ground) override {}
};
