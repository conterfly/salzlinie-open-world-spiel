#include "SLPostProcessBase.h"

#include "Components/PostProcessComponent.h"
#include "Engine/Scene.h"
#include "HAL/IConsoleManager.h"
#include "SLLightSettings.h"
#include "SLLog.h"
#include "SLSkyRig.h"

namespace
{
	/** Ohne diese Projekteinstellung liest die Engine Min EV100 und Max EV100 als cd/m2 und belichtet völlig falsch. */
	void CheckProjectSetting()
	{
		const TCHAR* const Name = TEXT("r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange");
		const IConsoleVariable* const Variable = IConsoleManager::Get().FindConsoleVariable(Name);
		if (Variable == nullptr || Variable->GetInt() == 0)
		{
			UE_LOG(LogSLRender, Warning, TEXT("%s ist aus. Project Settings > Rendering > Extend default luminance range einschalten"), Name);
		}
	}
}

ASLPostProcessBase::ASLPostProcessBase()
{
	PrimaryActorTick.bCanEverTick = false;
	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->bUnbound = true;
	SetRootComponent(PostProcess);

#if WITH_EDITORONLY_DATA
	bIsSpatiallyLoaded = false;
#endif
}

void ASLPostProcessBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySettings();
}

void ASLPostProcessBase::BeginPlay()
{
	Super::BeginPlay();
	// Bei Actors aus der Karte läuft OnConstruction im Spiel nicht.
	ApplySettings();
	CheckProjectSetting();
}

void ASLPostProcessBase::ApplySettings()
{
	const USLLightSettings& Light = ASLSkyRig::LoadSettings();
	FPostProcessSettings& Post = PostProcess->Settings;

	Post.bOverride_DynamicGlobalIlluminationMethod = true;
	Post.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
	Post.bOverride_ReflectionMethod = true;
	Post.ReflectionMethod = EReflectionMethod::Lumen;

	Post.bOverride_LumenFinalGatherQuality = true;
	Post.LumenFinalGatherQuality = Light.FinalGatherQualityFactor;
	Post.bOverride_LumenReflectionQuality = true;
	Post.LumenReflectionQuality = Light.ReflectionQualityFactor;
	Post.bOverride_LumenSceneLightingUpdateSpeed = true;
	Post.LumenSceneLightingUpdateSpeed = Light.LightUpdateSpeedFactor;
	Post.bOverride_LumenFinalGatherLightingUpdateSpeed = true;
	Post.LumenFinalGatherLightingUpdateSpeed = Light.LightUpdateSpeedFactor;

	Post.bOverride_AutoExposureMethod = true;
	Post.AutoExposureMethod = AEM_Histogram;
	Post.bOverride_AutoExposureMinBrightness = true;
	Post.AutoExposureMinBrightness = Light.MinEv100;
	Post.bOverride_AutoExposureMaxBrightness = true;
	Post.AutoExposureMaxBrightness = Light.MaxEv100;
}
