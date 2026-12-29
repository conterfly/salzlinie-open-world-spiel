#include "Graphics/SLGraphicsStep.h"

bool FSLGraphicsStep::SplitVariable(const FString& Variable, FString& OutName, FString& OutValue, bool& bOutRestart)
{
	if (!Variable.Split(TEXT("="), &OutName, &OutValue))
	{
		return false;
	}
	OutName.TrimStartAndEndInline();
	OutValue.TrimStartAndEndInline();
	bOutRestart = !OutName.IsEmpty() && OutName[0] == RestartMark;
	if (bOutRestart)
	{
		OutName.RightChopInline(1);
	}
	return !OutName.IsEmpty() && !OutValue.IsEmpty();
}
