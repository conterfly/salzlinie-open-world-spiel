#include "SLLampComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/TextureLightProfile.h"
#include "Engine/World.h"
#include "SLLightDef.h"
#include "SLMaterialParams.h"
#include "SLNightLightSettings.h"
#include "SLNightLightSubsystem.h"

USLLampComponent::USLLampComponent()
{
	// Steht fest, ändert aber ihre Helligkeit.
	Mobility = EComponentMobility::Stationary;
	bUseInverseSquaredFalloff = true;
	bUseTemperature = true;
	LightColor = FColor::White;
	// Alle Lampen gehen durch MegaLights: Dort kostet die hundertste kaum mehr als die erste.
	bAllowMegaLights = true;
}

void USLLampComponent::OnRegister()
{
	ApplyDef();
	Super::OnRegister();
	ApplyLevel();
}

void USLLampComponent::BeginPlay()
{
	Super::BeginPlay();
	Seed = FSLLampSwitch::MakeSeed(GetComponentLocation());
	USLNightLightSubsystem* const Lights = GetWorld()->GetSubsystem<USLNightLightSubsystem>();
	if (Lights != nullptr && LightDef != nullptr && LightDef->Switch != ESLLightSwitch::Manual)
	{
		Lights->AddLight(*this);
	}
}

void USLLampComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USLNightLightSubsystem* const Lights = GetWorld() != nullptr ? GetWorld()->GetSubsystem<USLNightLightSubsystem>() : nullptr)
	{
		Lights->RemoveLight(*this);
	}
	Super::EndPlay(EndPlayReason);
}

double USLLampComponent::ShowWorld(const FSLLightWorld& World)
{
	if (LightDef == nullptr)
	{
		return FSLLightWorld::LongAgoSec;
	}
	const FSLLampLevel Lamp = FSLLampSwitch::GetLamp(*LightDef, World, Seed, USLNightLightSubsystem::LoadSettings().SwitchSpreadSec);
	SetLevel(Lamp.Level01);
	return Lamp.NextSec;
}

void USLLampComponent::SetLightDef(const USLLightDef* InDef)
{
	LightDef = InDef;
	ApplyDef();
	ApplyLevel();
	MarkRenderStateDirty();
}

void USLLampComponent::AddGlow(UPrimitiveComponent& Component)
{
	Glows.AddUnique(&Component);
	ApplyLevel();
}

void USLLampComponent::SetLevel(double InLevel01)
{
	const double NewLevel01 = FMath::Clamp(InLevel01, 0.0, 1.0);
	if (NewLevel01 != Level01)
	{
		Level01 = NewLevel01;
		ApplyLevel();
	}
}

double USLLampComponent::GetLx(const FVector& Place, const FVector& Normal) const
{
	return LightDef != nullptr && Level01 > 0.0 ? Level01 * LightDef->GetLx(GetComponentTransform(), Place, Normal) : 0.0;
}

void USLLampComponent::ApplyDef()
{
	if (LightDef == nullptr)
	{
		return;
	}
	constexpr float CmPerMeter = 100.0f;
	Temperature = LightDef->ColorKelvin;
	AttenuationRadius = LightDef->RangeM * CmPerMeter;
	OuterConeAngle = LightDef->ConeDeg;
	InnerConeAngle = FMath::Min(LightDef->InnerConeDeg, LightDef->ConeDeg);
	SourceRadius = LightDef->SourceRadiusCm;
	IESTexture = LightDef->HasProfile() ? LightDef->ProfileTexture : nullptr;
	bUseIESBrightness = LightDef->HasProfile();
	// Mit Profil rechnet die Engine in cd: hellster Wert der Datei mal IESBrightnessScale (LightComponent.cpp, IESLoader.cpp).
	IntensityUnits = LightDef->HasProfile() ? ELightUnits::Candelas : ELightUnits::Lumens;
	Intensity = LightDef->FluxLm;
}

void USLLampComponent::ApplyLevel()
{
	if (LightDef == nullptr)
	{
		return;
	}
	const bool bOn = Level01 > 0.0;
	if (bOn)
	{
		if (LightDef->HasProfile())
		{
			SetIESBrightnessScale(static_cast<float>(Level01 * LightDef->FluxLm / LightDef->ProfileFluxLm));
		}
		else
		{
			SetIntensity(static_cast<float>(Level01 * LightDef->FluxLm));
		}
	}
	// Eine Lampe, die aus ist, soll auch MegaLights nicht beschäftigen.
	SetVisibility(bOn);
	for (UPrimitiveComponent* const Glow : Glows)
	{
		if (Glow != nullptr)
		{
			Glow->SetCustomPrimitiveDataFloat(SLGlowData::Off01, static_cast<float>(1.0 - Level01));
		}
	}
}
