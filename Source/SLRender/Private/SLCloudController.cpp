#include "SLCloudController.h"

#include "Components/VolumetricCloudComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/PackageName.h"
#include "SLCloudSettings.h"
#include "SLLog.h"
#include "SLMaterialParameterSubsystem.h"
#include "SLSkyDef.h"
#include "SLSkyParams.h"
#include "SLWeatherSubsystem.h"
#include "SLWind.h"

namespace
{
	constexpr double CmPerM = 100.0;
	constexpr double MPerKm = 1000.0;
	constexpr double KmhToMs = 1.0 / 3.6;

	/** Lichtschwächung mal Sichtweite. Nach Koschmieder verschwindet ein dunkler Gegenstand bei 2 % Kontrast. */
	constexpr double SightFactor = 3.912;

	/** Ab hier zählt Wind als Richtung. */
	constexpr double MinWindMs = 0.1;

	/**
	 * Bis hierher füllt die dichte Luft den Raum um die Kamera. Zwei Schritte des Raymarchings (je rund 260 m),
	 * damit jeder Bildpunkt sie trifft, egal wo sein erster Schritt liegt.
	 */
	constexpr double InsideRadiusM = 520.0;

	FLinearColor ToParam(const FVector& Xyz, double W)
	{
		return FLinearColor(static_cast<float>(Xyz.X), static_cast<float>(Xyz.Y), static_cast<float>(Xyz.Z), static_cast<float>(W));
	}

	FLinearColor ToParam(const FVector2D& Xy, const FVector2D& Zw)
	{
		return ToParam(FVector(Xy.X, Xy.Y, Zw.X), Zw.Y);
	}

	FLinearColor ToParam(const FSLCloudLayerShape& Layer)
	{
		return ToParam(FVector(Layer.BottomM, Layer.ThicknessM, Layer.Edge01), Layer.DensityPerM);
	}
}

USLCloudController::USLCloudController()
{
	PrimaryComponentTick.bCanEverTick = false;
}

const USLCloudSettings& USLCloudController::LoadSettings()
{
	const TSoftObjectPtr<USLCloudSettings>& Asset = GetDefault<USLCloudController>()->SettingsAsset;
	const USLCloudSettings* Loaded = nullptr;
	if (!Asset.IsNull() && FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: Der Himmel gehört zum ersten Bild, alle Texturen zusammen haben rund 10 MB.
		Loaded = Asset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("DA_CloudSettings fehlt (%s), der Himmel bleibt ohne Wolken und Sterne. Tools/CreateAssets.ps1 legt es an"), *Asset.ToString());
		Loaded = GetDefault<USLCloudSettings>();
	}
	return *Loaded;
}

const USLCloudSettings& USLCloudController::SetUp(UVolumetricCloudComponent& Clouds)
{
	const bool bFirstTime = Settings == nullptr;
	Settings = &LoadSettings();
	if (bFirstTime && Settings->StartSky != nullptr)
	{
		State = Settings->StartSky->State;
	}
	Field.SetState(State, *Settings);

	const double BottomM = Settings->Low.BottomM;
	const double TopM = Settings->High.BottomM + Settings->HighThicknessM;
	Clouds.SetLayerBottomAltitude(static_cast<float>(BottomM / MPerKm));
	Clouds.SetLayerHeight(static_cast<float>((TopM - BottomM) / MPerKm));
	Clouds.SetTracingMaxDistance(Settings->TraceDistanceKm);
	Clouds.SetViewSampleCountScale(Settings->ViewSampleFactor);
	Clouds.SetShadowViewSampleCountScale(Settings->ShadowSampleFactor);
	Clouds.SetReflectionViewSampleCountScale(Settings->ReflectionSampleFactor);
	Clouds.SetShadowReflectionViewSampleCountScale(Settings->ReflectionSampleFactor);
	// Die Sonnenfarbe gilt je Messpunkt: Abends glühen die Spitzen noch, wenn die Unterseiten schon grau sind.
	Clouds.SetbUsePerSampleAtmosphericLightTransmittance(true);
	Clouds.SetMaterial(Settings->CloudMaterial);
	ShowClouds(Clouds);
	return *Settings;
}

void USLCloudController::SetSky(const FSLSkyState& NewSky, float Seconds)
{
	From = State;
	Target = NewSky;
	BlendSec = FMath::Max(0.0, static_cast<double>(Seconds));
	BlendLeftSec = BlendSec;
	if (BlendLeftSec <= 0.0)
	{
		State = Target;
	}
	if (Settings != nullptr)
	{
		Field.SetState(State, *Settings);
	}
}

void USLCloudController::Advance(UVolumetricCloudComponent& Clouds, double Seconds, const FVector& Camera)
{
	if (Settings == nullptr)
	{
		SetUp(Clouds);
	}
	if (BlendLeftSec > 0.0)
	{
		BlendLeftSec = FMath::Max(0.0, BlendLeftSec - Seconds);
		State = BlendLeftSec > 0.0 ? FSLSkyState::Blend(From, Target, 1.0 - BlendLeftSec / BlendSec) : Target;
		Field.SetState(State, *Settings);
	}

	const UWorld* const World = GetWorld();
	const USLWeatherSubsystem* const Weather = World != nullptr ? World->GetSubsystem<USLWeatherSubsystem>() : nullptr;
	const USLMaterialParameterSubsystem* const Materials = World != nullptr ? World->GetSubsystem<USLMaterialParameterSubsystem>() : nullptr;
	if (Weather != nullptr || Materials != nullptr)
	{
		const FVector2D WindMs(Weather != nullptr ? Weather->GetMeanWindMs() : Materials->GetWindMs());
		const double SpeedMs = WindMs.Size();
		DriftDirection = SpeedMs >= MinWindMs ? WindMs / SpeedMs : DriftDirection;
		DriftSpeedMs = KmhToMs * FMath::Lerp(static_cast<double>(Settings->MinSpeedKmh), static_cast<double>(Settings->MaxSpeedKmh), FMath::Min(1.0, SpeedMs / FSLWind::MaxSpeedMs));
	}
	Field.Drift(DriftDirection, DriftSpeedMs, Seconds, *Settings);

	const bool bInside = Field.GetDensityPerM(Camera) > FSLCloudField::InsideDensityPerM;
	Inside01 = FMath::Clamp(Inside01 + (bInside ? Seconds : -Seconds) / Settings->InsideSec, 0.0, 1.0);

	WriteClouds(Camera);
	ShowClouds(Clouds);
}

double USLCloudController::GetInsideDensityPerM() const
{
	return Settings != nullptr ? Inside01 * SightFactor / Settings->InsideSightM : 0.0;
}

double USLCloudController::GetSightM() const
{
	// Klare Luft am Meer: Sicht rund 100 km
	constexpr double ClearSightM = 100000.0;
	return FMath::Min(ClearSightM, SightFactor / FMath::Max(GetInsideDensityPerM(), UE_SMALL_NUMBER));
}

UMaterialParameterCollectionInstance* USLCloudController::GetParams() const
{
	const UWorld* const World = GetWorld();
	return World != nullptr && Settings != nullptr && Settings->SkyParams != nullptr ? World->GetParameterCollectionInstance(Settings->SkyParams) : nullptr;
}

void USLCloudController::WriteClouds(const FVector& Camera) const
{
	UMaterialParameterCollectionInstance* const Params = GetParams();
	if (Params == nullptr)
	{
		return;
	}
	const FSLCloudLayerShape& Low = Field.GetLayer(FSLCloudField::Low);
	const FSLCloudLayerShape& Middle = Field.GetLayer(FSLCloudField::Middle);
	const FSLCloudLayerShape& High = Field.GetLayer(FSLCloudField::High);
	Params->SetVectorParameterValue(SLSkyParams::LowLayer, ToParam(Low));
	Params->SetVectorParameterValue(SLSkyParams::MiddleLayer, ToParam(Middle));
	Params->SetVectorParameterValue(SLSkyParams::HighLayer, ToParam(High));
	Params->SetVectorParameterValue(SLSkyParams::LowOffset, ToParam(Low.OffsetA, Low.OffsetB));
	Params->SetVectorParameterValue(SLSkyParams::MiddleOffset, ToParam(Middle.OffsetA, Middle.OffsetB));
	Params->SetVectorParameterValue(SLSkyParams::HighOffset, ToParam(High.OffsetA, High.OffsetB));
	Params->SetVectorParameterValue(SLSkyParams::TilesPerM, ToParam(FVector(1.0 / Low.TileM, 1.0 / Middle.TileM, 1.0 / High.TileM), 1.0 / (Settings->NoiseTileKm * MPerKm)));
	Params->SetVectorParameterValue(SLSkyParams::Noise, ToParam(Field.GetNoiseOffset(), Settings->NoiseStrength01));
	Params->SetVectorParameterValue(SLSkyParams::Shape, ToParam(FVector(Settings->EdgeSoftness01, State.Rain01, InsideRadiusM), 0.0));
	Params->SetVectorParameterValue(SLSkyParams::CloudColor, State.Color);
	Params->SetVectorParameterValue(SLSkyParams::Inside, ToParam(Camera / CmPerM, GetInsideDensityPerM()));
}

void USLCloudController::SetFlash(const FVector& Place, double CdPerM2) const
{
	if (UMaterialParameterCollectionInstance* const Params = GetParams())
	{
		Params->SetVectorParameterValue(SLSkyParams::Flash, ToParam(Place / CmPerM, CdPerM2));
	}
}

void USLCloudController::SetNight(const FSLNightView& Night) const
{
	if (UMaterialParameterCollectionInstance* const Params = GetParams())
	{
		Params->SetVectorParameterValue(SLSkyParams::MoonDirection, ToParam(Night.ToMoon, FMath::Cos(FMath::DegreesToRadians(0.5 * Settings->MoonSizeDeg))));
		Params->SetVectorParameterValue(SLSkyParams::MoonSun, ToParam(Night.MoonToSun, Settings->MoonCdPerM2));
		Params->SetVectorParameterValue(SLSkyParams::Pole, ToParam(Night.StarRotation.GetAxisZ(), Settings->MoonMaxWhiteFactor));
		Params->SetVectorParameterValue(SLSkyParams::SpringPoint, ToParam(Night.StarRotation.GetAxisX(), 0.0));
		Params->SetVectorParameterValue(SLSkyParams::Stars, FLinearColor(Settings->StarCdPerM2, Settings->MilkyWayCdPerM2, 0.0f, 0.0f));
	}
}

void USLCloudController::ShowClouds(UVolumetricCloudComponent& Clouds) const
{
	const bool bAnyCloud = State.Coverage01 > 0.0f || State.MiddleCoverage01 > 0.0f || State.HighCoverage01 > 0.0f;
	const bool bShow = bAnyCloud && Settings->CloudMaterial != nullptr;
	if (Clouds.GetVisibleFlag() != bShow)
	{
		Clouds.SetVisibility(bShow);
	}
}
