#include "SLPuddleMaskActor.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "SLPuddleMask.h"
#include "SLWetnessSubsystem.h"

ASLPuddleMaskActor::ASLPuddleMaskActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	GetRootComponent()->SetMobility(EComponentMobility::Static);
	SetCanBeDamaged(false);
	Mask = CreateDefaultSubobject<USLPuddleMask>(TEXT("Mask"));
}

void ASLPuddleMaskActor::BeginPlay()
{
	Super::BeginPlay();
	if (USLWetnessSubsystem* const Wetness = GetWorld()->GetSubsystem<USLWetnessSubsystem>())
	{
		Wetness->AddPuddles(*Mask);
	}
}

void ASLPuddleMaskActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USLWetnessSubsystem* const Wetness = GetWorld() != nullptr ? GetWorld()->GetSubsystem<USLWetnessSubsystem>() : nullptr)
	{
		Wetness->RemovePuddles(*Mask);
	}
	Super::EndPlay(EndPlayReason);
}
