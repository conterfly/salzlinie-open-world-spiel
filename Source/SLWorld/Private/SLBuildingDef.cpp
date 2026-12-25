#include "SLBuildingDef.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#if WITH_EDITOR
EDataValidationResult USLBuildingDef::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (RoofType == ESLRoofType::Gable && DepthBayCount % 2 != 0)
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("DepthBayCount: Ein Satteldach braucht eine gerade Zahl, nicht %d"), DepthBayCount)));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
