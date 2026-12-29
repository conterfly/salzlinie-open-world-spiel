#include "SLWindowLightComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Interfaces/SLLitHouse.h"
#include "Materials/MaterialInterface.h"
#include "SLLampComponent.h"
#include "SLLightDef.h"
#include "SLMaterialParams.h"
#include "SLNightLightSettings.h"
#include "SLNightLightSubsystem.h"

USLWindowLightComponent::USLWindowLightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USLWindowLightComponent::BeginPlay()
{
	Super::BeginPlay();
	const ISLLitHouse* const House = Cast<ISLLitHouse>(GetOwner());
	USLNightLightSubsystem* const Lights = GetWorld()->GetSubsystem<USLNightLightSubsystem>();
	if (House == nullptr || Lights == nullptr)
	{
		return;
	}
	for (const FSLHouseWindows& Item : House->GetWindows())
	{
		Windows.Add({ Item.Component, Item.bIsShop });
	}
	AddShopLights();
	Lights->AddLight(*this);
}

void USLWindowLightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USLNightLightSubsystem* const Lights = GetWorld() != nullptr ? GetWorld()->GetSubsystem<USLNightLightSubsystem>() : nullptr)
	{
		Lights->RemoveLight(*this);
	}
	Super::EndPlay(EndPlayReason);
}

FVector USLWindowLightComponent::GetLightPlace() const
{
	return GetOwner() != nullptr ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
}

double USLWindowLightComponent::ShowWorld(const FSLLightWorld& World)
{
	// Eine Spielminute. So fein ist der Tagesablauf.
	constexpr double RefreshSec = 2.0;
	const USLNightLightSettings& Settings = USLNightLightSubsystem::LoadSettings();
	ShownHomeShare01 = Settings.GetWindowShare01(World.Hour, /*bShop*/ false);
	ShownShopShare01 = Settings.GetWindowShare01(World.Hour, /*bShop*/ true);
	RoomShift01 = FSLLampSwitch::GetRoomShift01(World.Night);
	ShownPower01 = World.bPowered ? 1.0 : FMath::Clamp(1.0 - World.PowerSec / FSLLampSwitch::PowerFadeSec, 0.0, 1.0);
	for (const FWindows& Item : Windows)
	{
		if (UPrimitiveComponent* const Component = Item.Component.Get())
		{
			Component->SetCustomPrimitiveDataFloat(SLGlowData::LitShare01, SLGlowData::OwnShareBase + static_cast<float>(GetShownShare01(Item.bIsShop)));
			Component->SetCustomPrimitiveDataFloat(SLGlowData::RoomShift01, static_cast<float>(RoomShift01));
			Component->SetCustomPrimitiveDataFloat(SLGlowData::Off01, static_cast<float>(1.0 - ShownPower01));
		}
	}
	return ShownPower01 > 0.0 && !World.bPowered ? 0.0 : RefreshSec;
}

void USLWindowLightComponent::AddShopLights()
{
	AActor* const Owner = GetOwner();
	const USLNightLightSettings& Settings = USLNightLightSubsystem::LoadSettings();
	const TOptional<FTransform> Sign = CastChecked<ISLLitHouse>(Owner)->GetSignPlace();
	if (!Sign.IsSet())
	{
		return;
	}
	// Leuchte aus Mesh und Lampe. LampPlace ist die Lage der Lampe zur Mitte des Schilds.
	const FTransform SignInHouse = Sign->GetRelativeTransform(Owner->GetActorTransform());
	const auto AddFixture = [Owner, &SignInHouse](const USLLightDef* Def, UStaticMesh* Mesh, const FTransform& LampPlace) -> TPair<UStaticMeshComponent*, USLLampComponent*>
	{
		UStaticMeshComponent* const Body = NewObject<UStaticMeshComponent>(Owner);
		Body->SetupAttachment(Owner->GetRootComponent());
		Body->SetRelativeTransform(SignInHouse);
		Body->SetStaticMesh(Mesh);
		Body->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		// Die Lampe steckt im Schirm, der soll ihr Licht nicht schlucken.
		Body->SetCastShadow(false);
		Body->RegisterComponent();
		USLLampComponent* const Lamp = NewObject<USLLampComponent>(Owner);
		Lamp->SetupAttachment(Owner->GetRootComponent());
		Lamp->SetRelativeTransform(LampPlace * SignInHouse);
		Lamp->SetLightDef(Def);
		Lamp->RegisterComponent();
		Lamp->AddGlow(*Body);
		return { Body, Lamp };
	};
	if (Settings.ShopLight != nullptr && Settings.ShopLampMesh != nullptr)
	{
		AddFixture(Settings.ShopLight, Settings.ShopLampMesh, GetShopLampPlace());
	}
	if (Settings.NeonLight == nullptr || Settings.NeonMesh == nullptr || Settings.NeonMaterials.IsEmpty())
	{
		return;
	}
	constexpr uint32 ColorSalt = 28;
	const double Random01 = FSLLampSwitch::GetRandom01(FSLLampSwitch::MakeSeed(Sign->GetLocation()), ColorSalt);
	UMaterialInterface* const Material = Settings.NeonMaterials[FMath::Min(static_cast<int32>(Random01 * Settings.NeonMaterials.Num()), Settings.NeonMaterials.Num() - 1)];
	// Das Licht sitzt vor dem Schild und färbt Wand und Gehweg.
	constexpr double LampOutCm = 20.0;
	const TPair<UStaticMeshComponent*, USLLampComponent*> Neon = AddFixture(Settings.NeonLight, Settings.NeonMesh, FTransform(FVector(LampOutCm, 0.0, 0.0)));
	Neon.Key->SetMaterial(0, Material);
	FLinearColor Color = FLinearColor::White;
	if (Material != nullptr && Material->GetVectorParameterValue(FHashedMaterialParameterInfo(SLMaterialParams::Color), Color))
	{
		Neon.Value->SetUseTemperature(false);
		Neon.Value->SetLightColor(Color);
	}
}

FTransform USLWindowLightComponent::GetShopLampPlace()
{
	// Schräg nach unten und leicht zum Haus: Das Licht trifft Schild, Tür und Gehweg.
	return FTransform(FRotator(-100.0, 0.0, 0.0), FVector(ShopLampOutCm, 0.0, ShopLampUpCm));
}
