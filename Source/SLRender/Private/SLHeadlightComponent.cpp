#include "SLHeadlightComponent.h"

#include "Components/MeshComponent.h"
#include "GameFramework/Actor.h"
#include "SLLampComponent.h"
#include "SLNightLightSettings.h"
#include "SLNightLightSubsystem.h"

const FName USLHeadlightComponent::LeftSocket(TEXT("Headlight_L"));
const FName USLHeadlightComponent::RightSocket(TEXT("Headlight_R"));

USLHeadlightComponent::USLHeadlightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USLHeadlightComponent::BeginPlay()
{
	Super::BeginPlay();
	const USLNightLightSettings& Settings = USLNightLightSubsystem::LoadSettings();
	const auto AddBeam = [this](const USLLightDef* Def, const FTransform& Place, double DownDeg)
	{
		USLLampComponent* const Lamp = NewObject<USLLampComponent>(this);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetupAttachment(this);
		Lamp->SetRelativeTransform(FTransform(Place.GetRotation() * FQuat(FRotator(-DownDeg, 0.0, 0.0)), Place.GetLocation()));
		Lamp->SetLightDef(Def);
		Lamp->SetLevel(0.0);
		Lamp->RegisterComponent();
		return Lamp;
	};
	for (const bool bLeft : { true, false })
	{
		const FTransform Place = FindPlace(bLeft);
		LowBeams.Add(AddBeam(Settings.LowBeam, Place, Settings.LowBeamDownDeg));
		HighBeams.Add(AddBeam(Settings.HighBeam, Place, 0.0));
	}
	SetMode(Mode);
}

void USLHeadlightComponent::SetMode(ESLHeadlights InMode)
{
	Mode = InMode;
	for (USLLampComponent* const Lamp : LowBeams)
	{
		Lamp->SetLevel(Mode != ESLHeadlights::Off ? 1.0 : 0.0);
	}
	for (USLLampComponent* const Lamp : HighBeams)
	{
		Lamp->SetLevel(Mode == ESLHeadlights::High ? 1.0 : 0.0);
	}
}

double USLHeadlightComponent::GetLx(const FVector& Place, const FVector& Normal) const
{
	double Lx = 0.0;
	for (const TArray<TObjectPtr<USLLampComponent>>* const Beams : { &LowBeams, &HighBeams })
	{
		for (const USLLampComponent* const Lamp : *Beams)
		{
			Lx += Lamp->GetLx(Place, Normal);
		}
	}
	return Lx;
}

FTransform USLHeadlightComponent::FindPlace(bool bLeft) const
{
	const AActor* const Vehicle = GetOwner();
	const FName Socket = bLeft ? LeftSocket : RightSocket;
	TArray<UMeshComponent*> Meshes;
	Vehicle->GetComponents(Meshes);
	for (const UMeshComponent* const Mesh : Meshes)
	{
		if (Mesh->DoesSocketExist(Socket))
		{
			return Mesh->GetSocketTransform(Socket).GetRelativeTransform(GetComponentTransform());
		}
	}
	// Übliche Lage bei einem PKW: 65 cm über der Straße, etwas innerhalb der Kotflügel und knapp vor dem Blech.
	constexpr double LampHeightCm = 65.0;
	constexpr double SideShare = 0.76;
	constexpr double OutCm = 2.0;
	const FBox Body = Vehicle->CalculateComponentsBoundingBoxInLocalSpace(/*bNonColliding*/ false);
	if (!Body.IsValid)
	{
		return FTransform::Identity;
	}
	const double SideCm = Body.GetExtent().Y * SideShare * (bLeft ? -1.0 : 1.0);
	return FTransform(FVector(Body.Max.X + OutCm, Body.GetCenter().Y + SideCm, Body.Min.Z + LampHeightCm));
}
