#include "SLNightLightSettings.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

double USLNightLightSettings::GetWindowShare01(double Hour, bool bShop) const
{
	if (WindowHours.IsEmpty())
	{
		return 0.0;
	}
	constexpr double DayLengthHours = 24.0;
	const auto Read = [bShop](const FSLWindowHour& Row) { return static_cast<double>(bShop ? Row.ShopShare01 : Row.HomeShare01); };
	const int32 Next = WindowHours.IndexOfByPredicate([Hour](const FSLWindowHour& Row) { return Row.AtHour > Hour; });
	// Nach der letzten Zeile geht es mit der ersten des nächsten Tages weiter.
	const FSLWindowHour& Right = Next != INDEX_NONE ? WindowHours[Next] : WindowHours[0];
	const FSLWindowHour& Left = Next > 0 ? WindowHours[Next - 1] : WindowHours.Last();
	const double LeftHour = Next == 0 ? Left.AtHour - DayLengthHours : Left.AtHour;
	const double RightHour = Next == INDEX_NONE ? Right.AtHour + DayLengthHours : Right.AtHour;
	return FMath::Lerp(Read(Left), Read(Right), RightHour > LeftHour ? (Hour - LeftHour) / (RightHour - LeftHour) : 0.0);
}

#if WITH_EDITOR
EDataValidationResult USLNightLightSettings::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};
	if (SwitchOffLx <= SwitchOnLx)
	{
		AddProblem(TEXT("SwitchOffLx muss groesser sein als SwitchOnLx, sonst flackern die Laternen in der Daemmerung"));
	}
	for (int32 Index = 1; Index < WindowHours.Num(); ++Index)
	{
		if (WindowHours[Index].AtHour <= WindowHours[Index - 1].AtHour)
		{
			AddProblem(FString::Printf(TEXT("WindowHours[%d]: AtHour muss von Zeile zu Zeile steigen"), Index));
		}
	}
	return Result;
}
#endif
