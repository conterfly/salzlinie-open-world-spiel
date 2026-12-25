// Zuordnung der Physical Surfaces aus DefaultEngine.ini zu den Tags SL.Surface.*

#pragma once

#include "Chaos/ChaosEngineInterface.h"
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

struct FSLSurfaceType
{
	/** Nummer unter Project Settings > Physics > Physical Surface. */
	EPhysicalSurface Surface = SurfaceType_Default;

	/** Wert von FSLSurfaceState::Type. */
	FGameplayTag Tag;

	/** Name der Ebene im Landscape und Endung von PM_* und LI_*. */
	const TCHAR* Name = TEXT("");
};

struct SLWORLD_API FSLSurfaceTypes
{
	static constexpr int32 Count = 8;

	/** Alle Typen in der Reihenfolge ihrer Nummern. */
	static const TArray<FSLSurfaceType>& GetAll();

	/** Stelle in GetAll, INDEX_NONE für Default und unbenutzte Nummern. */
	static int32 FindIndex(EPhysicalSurface Surface);

	/** Leerer Tag für Default und unbenutzte Nummern. */
	static FGameplayTag FindTag(EPhysicalSurface Surface);
};
