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

void USLBushComponent::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const UWorld* const World = GetWorld();
	const USLFoliageInteractionSubsystem* const Subsystem = World != nullptr ? World->GetSubsystem<USLFoliageInteractionSubsystem>() : nullptr;
	if (Subsystem == nullptr || OtherComp == nullptr || !OtherComp->IsSimulatingPhysics())
	{
		return;
	}
	const double Rest01 = 1.0 - Subsystem->GetSettings().BushSlow01;
	const FVector Velocity = OtherComp->GetPhysicsLinearVelocity();
	// Der Fall nach unten bleibt, ein Busch trägt kein Auto.
	OtherComp->SetPhysicsLinearVelocity(FVector(Velocity.X * Rest01, Velocity.Y * Rest01, Velocity.Z));
}
