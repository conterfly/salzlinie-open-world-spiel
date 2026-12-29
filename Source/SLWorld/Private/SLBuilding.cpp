#include "SLBuilding.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Interfaces/SLNightLights.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLBuildingDef.h"
#include "SLBuildingKit.h"
#include "SLFacadeBuilder.h"
#include "SLLog.h"
#include "SLServices.h"

namespace
{
	/** Schrifthöhe auf dem 40 cm hohen und 260 cm breiten Ladenschild. */
	constexpr float SignTextSizeCm = 24.0f;

	/** Materialplatz der Fenster und Bestandteil im Namen aller Schaufenster und Ladentüren. */
	const FName GlassName(TEXT("Glass"));
	const TCHAR* const ShopName = TEXT("_Shop");
}

ASLBuilding::ASLBuilding()
{
	Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
	Body->SetMobility(EComponentMobility::Static);
	Body->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	SignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SignText"));
	SignText->SetupAttachment(GetRootComponent());
	SignText->SetMobility(EComponentMobility::Static);
	SignText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SignText->SetHorizontalAlignment(EHTA_Center);
	SignText->SetVerticalAlignment(EVRTA_TextCenter);
	SignText->SetWorldSize(SignTextSizeCm);
}

void ASLBuilding::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const USLBuildingDef* Def = BuildingDef;
	if (Def == nullptr)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("%s hat keine Building Def und zeigt ein Musterhaus"), *GetName());
		Def = GetDefault<USLBuildingDef>();
	}
	const USLBuildingKit* const Kit = LoadKit();
	const FSLFacade Facade = USLFacadeBuilder::Build(*Def, Def->SeedNumber);

	FLook Look;
	Look.Style = Def->Style;
	Look.ColorMix01 = Def->ColorMix01;
	BuildParts(Facade.Parts, Kit, Look);
	UpdateBody(*Def, Kit != nullptr ? Kit->WallSurface.Get() : nullptr);
	UpdateSign(*Def, Facade.Sign);
}

void ASLBuilding::BeginPlay()
{
	Super::BeginPlay();
	USLServices::Find<ISLNightLights>(this)->AddHouse(*this);
}

TArray<FSLHouseWindows> ASLBuilding::GetWindows() const
{
	TArray<FSLHouseWindows> Windows;
	for (UInstancedStaticMeshComponent* const Component : GetPartComponents())
	{
		if (Component != nullptr && Component->GetMaterialSlotNames().Contains(GlassName))
		{
			// Der Name der Komponente ist der des Bauteils, z. B. Window_Shop_0.
			Windows.Add({ Component, Component->GetName().Contains(ShopName) });
		}
	}
	return Windows;
}

TOptional<FTransform> ASLBuilding::GetSignPlace() const
{
	return SignText->GetVisibleFlag() ? SignText->GetComponentTransform() : TOptional<FTransform>();
}

void ASLBuilding::UpdateBody(const USLBuildingDef& Def, UPhysicalMaterial* Surface)
{
	const double ParapetCm = Def.RoofType == ESLRoofType::Flat ? FSLBuildingDims::ParapetHeightCm : 0.0;
	const FBox Box(FVector(0.0, -Def.GetDepthCm(), -FSLBuildingDims::FootingCm), FVector(Def.GetWidthCm(), 0.0, Def.GetWallHeightCm() + ParapetCm));
	Body->SetRelativeLocation(Box.GetCenter());
	Body->SetBoxExtent(Box.GetExtent());
	Body->SetPhysMaterialOverride(Surface);
}

void ASLBuilding::UpdateSign(const USLBuildingDef& Def, const TOptional<FTransform>& Place)
{
	SignText->SetVisibility(Place.IsSet());
	if (Place.IsSet())
	{
		SignText->SetRelativeTransform(Place.GetValue());
		SignText->SetText(Def.SignText);
	}
}
