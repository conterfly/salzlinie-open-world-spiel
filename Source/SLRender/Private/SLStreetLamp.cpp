#include "SLStreetLamp.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "SLLampComponent.h"

ASLStreetLamp::ASLStreetLamp()
{
	PrimaryActorTick.bCanEverTick = false;
	Pole = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pole"));
	Pole->SetMobility(EComponentMobility::Static);
	Pole->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	SetRootComponent(Pole);

	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	Glass->SetupAttachment(Pole);
	Glass->SetMobility(EComponentMobility::Static);
	Glass->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	// Die Lampe sitzt direkt dahinter, ihr eigenes Glas darf keinen Schatten werfen.
	Glass->SetCastShadow(false);

	Lamp = CreateDefaultSubobject<USLLampComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Pole);
	Lamp->SetRelativeTransform(GetLampPlace());
}

void ASLStreetLamp::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	// Nicht im Konstruktor, sonst zeigte der Verweis auf das Glas des Blueprints statt auf das eigene.
	Lamp->AddGlow(*Glass);
}

void ASLStreetLamp::SetUp(UStaticMesh* PoleMesh, UStaticMesh* GlassMesh, const USLLightDef* Light)
{
	Pole->SetStaticMesh(PoleMesh);
	Glass->SetStaticMesh(GlassMesh);
	Lamp->SetLightDef(Light);
}

FTransform ASLStreetLamp::GetLampPlace()
{
	// Blick nach unten. Die Z-Achse der Lampe zeigt von der Straße weg, dann liegt „90 Grad“ im Profil auf der Fahrbahn.
	return FTransform(FRotator(-90.0, 180.0, 0.0), FVector(ArmCm, 0.0, LampHeightCm));
}
