#include "SLLightning.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLGameplayTags.h"
#include "SLMaterialParams.h"
#include "SLSkyRig.h"
#include "SLWeatherSettings.h"
#include "SLWeatherSubsystem.h"

namespace
{
	/** Sanftes Glühen für lichtempfindliche Spieler: langsam an, langsam aus, viel dunkler. */
	constexpr double SoftFlashSec = 2.4;
	constexpr double SoftPeak01 = 0.25;

	/** Das Licht sitzt auf halber Höhe des Kanals. */
	constexpr double LightHeightShare = 0.5;
}

ASLLightning::ASLLightning()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	FlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FlashLight"));
	FlashLight->SetupAttachment(GetRootComponent());
	FlashLight->SetRelativeLocation(FVector(0.0, 0.0, HeightCm * LightHeightShare));
	FlashLight->IntensityUnits = ELightUnits::Candelas;
	FlashLight->Intensity = 0.0f;
	FlashLight->LightColor = FColor(205, 220, 255);
	// Schatten über Kilometer kosten in diesen 0,4 s mehr, als man davon sieht.
	FlashLight->CastShadows = false;
	FlashLight->SetVisibility(false);

	Bolt = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bolt"));
	Bolt->SetupAttachment(GetRootComponent());
	Bolt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bolt->SetGenerateOverlapEvents(false);
	Bolt->SetCanEverAffectNavigation(false);
	Bolt->SetCastShadow(false);
	Bolt->SetVisibility(false);
	Bolt->bReceivesDecals = false;
	Bolt->bAffectDynamicIndirectLighting = false;
	Bolt->bAffectDistanceFieldLighting = false;
	Bolt->bVisibleInRayTracing = false;
}

FVector ASLLightning::FindGround(const FVector& Place) const
{
	// Höher als jeder Berg der Karte
	constexpr double TopCm = 300000.0;
	const FVector Start(Place.X, Place.Y, TopCm);
	const FVector End(Place.X, Place.Y, 0.0);
	FHitResult Hit;
	const UWorld* const World = GetWorld();
	const bool bHit = World != nullptr && World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility);
	// Weit weg ist der Boden nicht geladen, dann zählt die Höhe des Meeres.
	return bHit ? Hit.ImpactPoint : End;
}

void ASLLightning::Strike(const USLWeatherSettings& Settings, double DistanceKm, bool bReduceFlashes)
{
	const UWorld* const World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	constexpr double CmPerKm = 100000.0;
	const FVector Camera = ASLSkyRig::GetCamera(*World, FVector::ZeroVector);
	const double AngleRad = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI);
	const FVector Away(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0);
	SetActorLocation(FindGround(Camera + Away * (DistanceKm * CmPerKm)));

	DistanceToCameraKm = DistanceKm;
	ThunderSec = DistanceKm * Settings.ThunderPerKmSec;
	FlashCd = Settings.FlashCd;
	CloudGlowCdPerM2 = Settings.CloudGlowCdPerM2;
	BoltCdPerM2 = Settings.BoltCdPerM2;
	bSoft = bReduceFlashes;
	FlashSec = bSoft ? SoftFlashSec : Settings.FlashSec;
	AgeSec = 0.0;
	bFlashDone = false;

	Pulses.Reset();
	if (!bSoft)
	{
		const int32 Count = FMath::RandRange(MinPulseCount, MaxPulseCount);
		PulseSec = FlashSec / Count;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			// Der erste Impuls ist der hellste, danach flackert es unregelmäßig nach.
			FPulse& Pulse = Pulses.AddDefaulted_GetRef();
			Pulse.StartSec = Index * PulseSec + (Index > 0 ? FMath::FRandRange(0.0, 0.3) * PulseSec : 0.0);
			Pulse.Peak01 = Index == 0 ? 1.0 : FMath::FRandRange(0.35, 0.8);
		}

		// Reichweite, bei der noch 1 lx ankommt
		constexpr double BoltCmPerM = 100.0;
		FlashLight->SetAttenuationRadius(static_cast<float>(FMath::Sqrt(FlashCd) * BoltCmPerM));
		if (!Settings.BoltMeshes.IsEmpty())
		{
			Bolt->SetStaticMesh(Settings.BoltMeshes[FMath::RandHelper(Settings.BoltMeshes.Num())]);
			Bolt->SetRelativeRotation(FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0));
			BoltLook = Bolt->GetStaticMesh() != nullptr ? Bolt->CreateDynamicMaterialInstance(0) : nullptr;
		}
	}
	Show(GetBrightness01(0.0));
}

double ASLLightning::GetBrightness01(double Seconds) const
{
	if (Seconds < 0.0 || Seconds >= FlashSec)
	{
		return 0.0;
	}
	if (bSoft)
	{
		return SoftPeak01 * FMath::Square(FMath::Sin(UE_DOUBLE_PI * Seconds / FlashSec));
	}
	// Jeder Impuls springt an und ist bis zum nächsten auf ein Zwanzigstel gefallen.
	constexpr double DecayPerPulse = 3.0;
	double Brightest01 = 0.0;
	for (const FPulse& Pulse : Pulses)
	{
		if (Seconds >= Pulse.StartSec)
		{
			Brightest01 = FMath::Max(Brightest01, Pulse.Peak01 * FMath::Exp(-DecayPerPulse * (Seconds - Pulse.StartSec) / PulseSec));
		}
	}
	return Brightest01;
}

void ASLLightning::Show(double Brightness01)
{
	const UWorld* const World = GetWorld();
	if (USLWeatherSubsystem* const Weather = World != nullptr ? World->GetSubsystem<USLWeatherSubsystem>() : nullptr)
	{
		Weather->SetFlash(GetActorLocation() + FVector(0.0, 0.0, HeightCm), CloudGlowCdPerM2 * Brightness01);
	}
	const bool bLit = !bSoft && Brightness01 > 0.0;
	FlashLight->SetIntensity(static_cast<float>(FlashCd * Brightness01));
	FlashLight->SetVisibility(bLit);
	Bolt->SetVisibility(bLit && BoltLook != nullptr);
	if (BoltLook != nullptr)
	{
		BoltLook->SetScalarParameterValue(SLMaterialParams::LitBrightness, static_cast<float>(BoltCdPerM2 * Brightness01));
	}
}

void ASLLightning::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AgeSec += DeltaTime;
	if (!bFlashDone)
	{
		bFlashDone = AgeSec >= FlashSec;
		Show(GetBrightness01(AgeSec));
	}
	if (AgeSec < ThunderSec)
	{
		return;
	}
	// Bei einem sehr nahen Einschlag ist der Donner da, bevor das Licht aus ist.
	if (ThunderSec >= 0.0)
	{
		SendThunder();
		ThunderSec = -1.0;
	}
	if (bFlashDone)
	{
		Destroy();
	}
}

void ASLLightning::SendThunder() const
{
	if (USLEventBus* const EventBus = USLEventBus::Get(this))
	{
		FSLThunderPayload Payload;
		Payload.Location = GetActorLocation();
		Payload.DistanceKm = static_cast<float>(DistanceToCameraKm);
		EventBus->BroadcastStruct(SLTags::Event_Weather_Thunder, Payload);
	}
}
