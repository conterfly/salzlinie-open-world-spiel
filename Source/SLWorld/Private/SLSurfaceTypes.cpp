#include "SLSurfaceTypes.h"

#include "SLGameplayTags.h"

const TArray<FSLSurfaceType>& FSLSurfaceTypes::GetAll()
{
	// Die Nummern stecken in jedem Physical Material. Nur anhängen, nie umsortieren.
	static const TArray<FSLSurfaceType> Types =
	{
		{ SurfaceType1, SLTags::Surface_Asphalt, TEXT("Asphalt") },
		{ SurfaceType2, SLTags::Surface_Concrete, TEXT("Concrete") },
		{ SurfaceType3, SLTags::Surface_Cobble, TEXT("Cobble") },
		{ SurfaceType4, SLTags::Surface_Gravel, TEXT("Gravel") },
		{ SurfaceType5, SLTags::Surface_Grass, TEXT("Grass") },
		{ SurfaceType6, SLTags::Surface_Dirt, TEXT("Dirt") },
		{ SurfaceType7, SLTags::Surface_Sand, TEXT("Sand") },
		{ SurfaceType8, SLTags::Surface_Mud, TEXT("Mud") }
	};
	return Types;
}

int32 FSLSurfaceTypes::FindIndex(EPhysicalSurface Surface)
{
	const int32 Index = static_cast<int32>(Surface) - static_cast<int32>(SurfaceType1);
	return Index >= 0 && Index < Count ? Index : INDEX_NONE;
}

FGameplayTag FSLSurfaceTypes::FindTag(EPhysicalSurface Surface)
{
	const int32 Index = FindIndex(Surface);
	return Index != INDEX_NONE ? GetAll()[Index].Tag : FGameplayTag();
}
