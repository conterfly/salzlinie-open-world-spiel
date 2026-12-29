#include "SLFxDef.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"

#define LOCTEXT_NAMESPACE "SLFxDef"

EDataValidationResult USLFxDef::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	const int32 PartCount = Parts.Num();
	if ((PartCount == 0 && System.IsNull()) || PartCount > MaxPartCount)
	{
		Context.AddError(FText::Format(LOCTEXT("PartCount", "{0} Bausteine, erlaubt sind 1 bis {1}"), PartCount, MaxPartCount));
		Result = EDataValidationResult::Invalid;
	}
	if (ParticleCount.Num() != PartCount || SizeFactor.Num() != PartCount || SpeedFactor.Num() != PartCount || LifeFactor.Num() != PartCount || Colors.Num() != PartCount)
	{
		Context.AddError(LOCTEXT("ListLength", "ParticleCount, SizeFactor, SpeedFactor, LifeFactor und Colors brauchen je Baustein einen Eintrag"));
		Result = EDataValidationResult::Invalid;
	}
	return Result;
}

#undef LOCTEXT_NAMESPACE
#endif
