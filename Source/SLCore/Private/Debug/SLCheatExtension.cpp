#include "Debug/SLCheatExtension.h"

#include "Debug/SLDebugSubsystem.h"

void USLCheatExtension::Run(const FString& Line) const
{
#if WITH_SL_DEBUG
	if (USLDebugSubsystem* const Debug = USLDebugSubsystem::Get(this))
	{
		Debug->RunCommand(Line);
	}
#endif
}

void USLCheatExtension::SLTime(float Hour)
{
#if WITH_SL_DEBUG
	Run(FString::Printf(TEXT("sl.Time.Set %.4f"), Hour));
#endif
}

void USLCheatExtension::SLWeather(const FString& Weather)
{
#if WITH_SL_DEBUG
	Run(TEXT("sl.Weather.Set ") + Weather);
#endif
}

void USLCheatExtension::SLTeleport(const FString& Place)
{
#if WITH_SL_DEBUG
	Run(TEXT("sl.Teleport.To ") + Place);
#endif
}

void USLCheatExtension::SLWanted(int32 Level)
{
#if WITH_SL_DEBUG
	Run(FString::Printf(TEXT("sl.Wanted.Set %d"), Level));
#endif
}

void USLCheatExtension::SLMoney(float Credits)
{
#if WITH_SL_DEBUG
	Run(FString::Printf(TEXT("sl.Money.Set %.2f"), Credits));
#endif
}
