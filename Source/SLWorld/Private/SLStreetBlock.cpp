#include "SLStreetBlock.h"

#include "SLBlockLayout.h"

void ASLStreetBlock::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	FLook Look;
	Look.bCollision = true;
	BuildParts(FSLBlockLayout::BuildStreet(bWithRoad), LoadKit(), Look);
}
