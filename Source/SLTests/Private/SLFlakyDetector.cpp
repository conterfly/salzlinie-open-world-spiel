#include "SLFlakyDetector.h"

void FSLFlakyDetector::AddRun(bool bGood, const FString& Message)
{
	++RunCount;
	if (!bGood)
	{
		++FailureCount;
		if (FirstMessage.IsEmpty())
		{
			FirstMessage = Message;
		}
	}
}

FSLFlakyDetector::EVerdict FSLFlakyDetector::GetVerdict() const
{
	if (RunCount > 0 && FailureCount == RunCount)
	{
		return EVerdict::Broken;
	}
	return FailureCount * 100.0 > RunCount * MaxFailurePct ? EVerdict::Flaky : EVerdict::Stable;
}

const TCHAR* FSLFlakyDetector::GetVerdictName() const
{
	switch (GetVerdict())
	{
	case EVerdict::Flaky: return TEXT("wackelt");
	case EVerdict::Broken: return TEXT("immer rot");
	default: return TEXT("stabil");
	}
}
