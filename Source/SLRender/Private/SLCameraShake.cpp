#include "SLCameraShake.h"

#include "SLCameraShakePattern.h"

USLCameraShake::USLCameraShake(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<USLCameraShakePattern>(TEXT("RootShakePattern")))
{
	// Ein neuer Stoß ersetzt den alten, sonst schaukeln sich viele Treffer auf.
	bSingleInstance = true;
}

float USLCameraShake::GetRemainingStrength01() const
{
	const USLCameraShakePattern* const Pattern = Cast<USLCameraShakePattern>(GetRootShakePattern());
	return IsActive() && Pattern != nullptr ? ShakeScale * Pattern->GetRest01() : 0.0f;
}
