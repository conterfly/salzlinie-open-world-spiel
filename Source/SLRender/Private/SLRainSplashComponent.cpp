#include "SLRainSplashComponent.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SLFallParams.h"

USLRainSplashComponent::USLRainSplashComponent()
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

void USLRainSplashComponent::SetUp(UStaticMesh& Mesh, UMaterialInterface& Material)
{
	SetStaticMesh(&Mesh);
	Look = CreateDynamicMaterialInstance(0, &Material);
}

void USLRainSplashComponent::Show(const FVector& Camera, double Share01)
{
	constexpr double LeastShare01 = 0.01;
	const bool bShow = Look != nullptr && Share01 >= LeastShare01;
	if (GetVisibleFlag() != bShow)
	{
		SetVisibility(bShow);
	}
	if (bShow)
	{
		SetWorldLocation(Camera);
		Look->SetVectorParameterValue(SLFallParams::Eye, FLinearColor(Camera));
		Look->SetScalarParameterValue(SLFallParams::Shown01, static_cast<float>(FMath::Min(Share01, 1.0)));
	}
}
