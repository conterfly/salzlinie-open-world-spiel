// Konsolenbefehl sl.Light.Status: Himmel und Helligkeit in Zahlen, zum Vergleich mit dem Bild.

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Components/DirectionalLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "SLLog.h"
#include "SLSkyRig.h"
#include "SLSunMath.h"

namespace
{
	void LogStatus(UWorld* World)
	{
		int32 Count = 0;
		for (TActorIterator<ASLSkyRig> It(World); It; ++It)
		{
			++Count;
			const UDirectionalLightComponent& Sun = It->GetSunLight();
			const UDirectionalLightComponent& Moon = It->GetMoonLight();
			UE_LOG(LogSLRender, Display, TEXT("%s: Boden %.4g lx | Sonne %.2f Grad, aussen %.4g lx | Mond %.2f Grad, aussen %.4g lx | Schatten: %s"),
				*It->GetName(), It->GetGroundLux(),
				USLSunMath::GetHeightDeg(ASLSkyRig::GetDirectionTo(Sun)), Sun.Intensity,
				USLSunMath::GetHeightDeg(ASLSkyRig::GetDirectionTo(Moon)), Moon.Intensity,
				Sun.CastShadows ? TEXT("Sonne") : TEXT("Mond"));
		}
		if (Count != 1)
		{
			UE_LOG(LogSLRender, Error, TEXT("Die Karte hat %d SkyRigs, richtig ist genau einer. Im Editor hilft sl.Light.Setup"), Count);
		}
	}

	const FAutoConsoleCommandWithWorld LightStatusCommand(
		TEXT("sl.Light.Status"),
		TEXT("Schreibt Stand von Sonne und Mond und die Helligkeit am Boden ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&LogStatus));
}

#endif
