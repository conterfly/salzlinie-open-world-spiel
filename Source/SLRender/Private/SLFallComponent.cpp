#include "SLFallComponent.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SLFallParams.h"
#include "SLWeatherSettings.h"
#include "SLWeatherValues.h"

namespace
{
	FVector ToFraction(const FVector& Value)
	{
		return FVector(FMath::Frac(Value.X), FMath::Frac(Value.Y), FMath::Frac(Value.Z));
	}

	FLinearColor ToFallParam(const FVector& Xyz, double W)
	{
		return FLinearColor(static_cast<float>(Xyz.X), static_cast<float>(Xyz.Y), static_cast<float>(Xyz.Z), static_cast<float>(W));
	}
}

USLFallComponent::USLFallComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetMobility(EComponentMobility::Movable);
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetCastShadow(false);
	SetVisibility(false);
	bReceivesDecals = false;
	bAffectDynamicIndirectLighting = false;
	bAffectDistanceFieldLighting = false;
	bVisibleInRayTracing = false;
}

void USLFallComponent::SetUp(const USLWeatherSettings& InSettings)
{
	Settings = &InSettings;
	SetStaticMesh(InSettings.FallMesh);
	Look = InSettings.FallMesh != nullptr && InSettings.FallMaterial != nullptr ? CreateDynamicMaterialInstance(0, InSettings.FallMaterial) : nullptr;
}

void USLFallComponent::Advance(const FSLWeatherValues& Weather, const FVector& WindMs, double FlashCdPerM2, double Seconds, const FVector& Camera)
{
	if (Settings == nullptr || Look == nullptr)
	{
		return;
	}
	// Schon leichter Regen soll zu sehen sein, deshalb die Wurzel.
	const double Rain01 = FMath::Sqrt(FMath::Clamp(static_cast<double>(Weather.RainMmH) / Settings->FullRainMmH, 0.0, 1.0));
	const double Dust01 = Weather.Dust01;
	Visible01 = FMath::Max(Rain01, Dust01);

	constexpr double MinVisible01 = 0.01;
	const bool bShow = Visible01 >= MinVisible01;
	if (GetVisibleFlag() != bShow)
	{
		SetVisibility(bShow);
	}

	constexpr double FallCmPerM = 100.0;
	const double DustShare01 = Dust01 / FMath::Max(Rain01 + Dust01, UE_DOUBLE_SMALL_NUMBER);
	const auto Mix = [this, DustShare01](float FSLFallLook::* Member)
	{
		return FMath::Lerp(static_cast<double>(Settings->Rain.*Member), static_cast<double>(Settings->Dust.*Member), DustShare01);
	};
	const double SpeedCmS = Mix(&FSLFallLook::SpeedMs) * FallCmPerM;
	const FVector WindCmS = WindMs * FallCmPerM;
	const FVector BoxCm(BoxSizeCm, BoxSizeCm, BoxHeightCm);
	WindTravel = ToFraction(WindTravel + WindCmS * Seconds / BoxCm);
	FallTravel = FMath::Fmod(FallTravel + SpeedCmS * Seconds / BoxHeightCm, TravelWrap);

	// Ein Sprung der Kamera (Teleport, Schnitt) ist keine Fahrt.
	constexpr double MaxCameraCmS = 20000.0;
	const FVector CameraCmS = bHasCamera && Seconds > 0.0 ? (Camera - LastCamera) / Seconds : FVector::ZeroVector;
	const FVector Flown = CameraCmS.Size() < MaxCameraCmS ? CameraCmS : FVector::ZeroVector;
	LastCamera = Camera;
	bHasCamera = true;
	if (!bShow)
	{
		return;
	}

	SetWorldLocation(Camera);
	const FLinearColor Color = FMath::Lerp(Settings->Rain.Color, Settings->Dust.Color, static_cast<float>(DustShare01));
	const float Brightness = static_cast<float>(Mix(&FSLFallLook::BrightnessFactor));
	Look->SetVectorParameterValue(SLFallParams::Travel, ToFallParam(ToFraction(WindTravel - Camera / BoxCm), FallTravel));
	Look->SetVectorParameterValue(SLFallParams::Velocity, ToFallParam(WindCmS - Flown, SpeedCmS));
	Look->SetVectorParameterValue(SLFallParams::Wind, FLinearColor(WindCmS));
	Look->SetVectorParameterValue(SLFallParams::Drop, ToFallParam(FVector(Mix(&FSLFallLook::StreakSec), Mix(&FSLFallLook::WidthCm), Visible01), 0.0));
	Look->SetVectorParameterValue(SLFallParams::Tint, Color * Brightness);
	Look->SetVectorParameterValue(SLFallParams::Eye, FLinearColor(Camera));
	Look->SetScalarParameterValue(SLFallParams::FlashCdPerM2, static_cast<float>(FlashCdPerM2));
}
