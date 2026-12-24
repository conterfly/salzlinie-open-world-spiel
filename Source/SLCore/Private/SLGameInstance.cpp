#include "SLGameInstance.h"

#include "HAL/PlatformTime.h"
#include "SLLog.h"

void USLGameInstance::Init()
{
	constexpr double MaxInitMs = 50.0;

	const double StartTimeSec = FPlatformTime::Seconds();
	Super::Init();
	const double InitMs = (FPlatformTime::Seconds() - StartTimeSec) * 1000.0;

	UE_LOG(LogSLCore, Log, TEXT("Subsysteme in %.1f ms gestartet"), InitMs);
	if (InitMs > MaxInitMs)
	{
		UE_LOG(LogSLCore, Warning, TEXT("Der Start der Subsysteme dauerte laenger als %.0f ms"), MaxInitMs);
	}
}
