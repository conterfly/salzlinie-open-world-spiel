#include "SLBushComponent.h"

#include "Engine/World.h"
#include "SLFoliageInteractionSubsystem.h"
#include "SLVegetationSettings.h"

const FName USLBushComponent::ProfileName(TEXT("SLBush"));

USLBushComponent::USLBushComponent()
{
	SetCollisionProfileName(ProfileName);
	SetGenerateOverlapEvents(true);
}

void USLBushComponent::OnRegister()
{
	Super::OnRegister();
	// PCG verwendet Komponenten wieder, deshalb nicht doppelt anmelden.
	OnComponentBeginOverlap.AddUniqueDynamic(this, &USLBushComponent::HandleBeginOverlap);
}

int32 USLBushComponent::FindNearest(const FVector& Place) const
{
	int32 Nearest = INDEX_NONE;
	double NearestSquared = UE_DOUBLE_BIG_NUMBER;
	for (int32 Index = 0; Index < GetInstanceCount(); ++Index)
	{
		FTransform Instance;
		if (GetInstanceTransform(Index, Instance, /*bWorldSpace*/ true) && FVector::DistSquared2D(Instance.GetLocation(), Place) < NearestSquared)
		{
			NearestSquared = FVector::DistSquared2D(Instance.GetLocation(), Place);
			Nearest = Index;
		}
	}
	return Nearest;
}

void USLBushComponent::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const UWorld* const World = GetWorld();
	USLFoliageInteractionSubsystem* const Subsystem = World != nullptr ? World->GetSubsystem<USLFoliageInteractionSubsystem>() : nullptr;
	if (Subsystem == nullptr || OtherComp == nullptr || !OtherComp->IsSimulatingPhysics())
	{
		return;
	}
	const double Rest01 = 1.0 - Subsystem->GetSettings().BushSlow01;
	const FVector Velocity = OtherComp->GetPhysicsLinearVelocity();
	// Bei einer Berührung ohne Sweep nennt die Engine die Pflanze nicht, dann wackelt die nächste.
	Subsystem->Bump(*this, bFromSweep ? SweepResult.Item : FindNearest(OtherComp->GetComponentLocation()), Velocity, OtherComp->GetMass());
	// Der Fall nach unten bleibt, ein Busch trägt kein Auto.
	OtherComp->SetPhysicsLinearVelocity(FVector(Velocity.X * Rest01, Velocity.Y * Rest01, Velocity.Z));
}
