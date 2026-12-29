#include "SLFxBurstComponent.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

USLFxBurstComponent::USLFxBurstComponent()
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

void USLFxBurstComponent::Play(const FSLFxBurst& InBurst, const FVector& Place, UStaticMesh& Mesh, UMaterialInterface& Material)
{
	Burst = InBurst;
	LocalBox = FSLFxFlight::GetBounds(Burst);
	SetStaticMesh(&Mesh);
	SetMaterial(0, &Material);
	SetWorldLocation(Place);
	Send();
	UpdateBounds();
	SetVisibility(true);
}

void USLFxBurstComponent::StopAt(double ClockSec)
{
	if (Burst.StopSec >= 0.0f)
	{
		Burst.StopSec = static_cast<float>(FSLFxFlight::GetPassedSec(Burst, ClockSec));
		Send();
	}
}

void USLFxBurstComponent::Rebase(double ClockSec)
{
	if (Burst.StopSec < FSLFxFlight::Endless)
	{
		return;
	}
	const double RoundSec = static_cast<double>(FSLFxFlight::CycleCount) * Burst.LifeSec;
	const double Shift = RoundSec * FMath::FloorToDouble(FSLFxFlight::GetPassedSec(Burst, ClockSec) / RoundSec);
	if (Shift <= 0.0)
	{
		return;
	}
	Burst.StartSec = static_cast<float>(FMath::Fmod(Burst.StartSec + Shift, FSLFxFlight::ClockWrapSec));
	Send();
}

void USLFxBurstComponent::Hide()
{
	SetVisibility(false);
}

void USLFxBurstComponent::SetKeep01(double Keep01)
{
	// Grobe Stufen, sonst gingen in jedem Bild neue Zahlen an die Grafikkarte.
	constexpr float StepCount = 256.0f;
	const float Skip01 = FMath::CeilToFloat((1.0f - static_cast<float>(FMath::Clamp(Keep01, 0.0, 1.0))) * StepCount) / StepCount;
	const float Seed = FMath::FloorToFloat(Burst.Seed) + FMath::Min(Skip01, 1.0f - 1.0f / StepCount);
	if (Seed != Burst.Seed)
	{
		Burst.Seed = Seed;
		Send();
	}
}

FBoxSphereBounds USLFxBurstComponent::CalcBounds(const FTransform& LocalToWorld) const
{
	return FBoxSphereBounds(LocalBox.ShiftBy(LocalToWorld.GetLocation()));
}

void USLFxBurstComponent::Send()
{
	constexpr int32 FloatsPerVector = 4;
	const float* const Values = reinterpret_cast<const float*>(&Burst);
	for (int32 Index = 0; Index < static_cast<int32>(sizeof(FSLFxBurst) / sizeof(float)); Index += FloatsPerVector)
	{
		SetCustomPrimitiveDataVector4(Index, FVector4(Values[Index], Values[Index + 1], Values[Index + 2], Values[Index + 3]));
	}
}
