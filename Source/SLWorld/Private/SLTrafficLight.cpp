#include "SLTrafficLight.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadSettings.h"
#include "TimerManager.h"

namespace
{
	/** Kurz nach dem Wechsel nachsehen, damit Rundung nicht noch den alten Stand liefert. */
	constexpr double MarginSec = 0.02;

	const TCHAR* const LampNames[] = { TEXT("LampRed"), TEXT("LampYellow"), TEXT("LampGreen") };
	const TCHAR* const LitSlots[] = { TEXT("Lamp_Red"), TEXT("Lamp_Yellow"), TEXT("Lamp_Green") };
	constexpr ESLSignal LampSignals[] = { ESLSignal::Red, ESLSignal::Yellow, ESLSignal::Green };
	static_assert(UE_ARRAY_COUNT(LampSignals) == ASLTrafficLight::LampCount);
}

ASLTrafficLight::ASLTrafficLight()
{
	PrimaryActorTick.bCanEverTick = false;
	// Aus der Ferne zu klein für ein Fernmodell.
	bEnableAutoLODGeneration = false;
	Pole = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pole"));
	SetRootComponent(Pole);
	Pole->SetMobility(EComponentMobility::Static);
	Pole->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	for (int32 Index = 0; Index < LampCount; ++Index)
	{
		UStaticMeshComponent* const Lamp = CreateDefaultSubobject<UStaticMeshComponent>(LampNames[Index]);
		Lamp->SetupAttachment(Pole);
		Lamp->SetMobility(EComponentMobility::Static);
		Lamp->SetRelativeLocation(GetLampPlace(Index));
		Lamp->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		// Die Lampen sind zu klein für sichtbare Schatten.
		Lamp->SetCastShadow(false);
		Lamps.Add(Lamp);
	}
}

void ASLTrafficLight::BeginPlay()
{
	Super::BeginPlay();
	Refresh();
}

void ASLTrafficLight::SetUp(const FGuid& InJunctionId, int32 InArm, const USLRoadSettings& Settings)
{
	Modify();
	JunctionId = InJunctionId;
	Arm = InArm;
	Pole->SetStaticMesh(Settings.LightMesh);
	DarkMaterial = Settings.FindMaterial(TEXT("Lamp_Off"));
	LitMaterials.Reset();
	for (const TCHAR* const Slot : LitSlots)
	{
		LitMaterials.Add(Settings.FindMaterial(Slot));
	}
	for (UStaticMeshComponent* const Lamp : Lamps)
	{
		Lamp->SetStaticMesh(Settings.LampMesh);
	}
	// Im Editor steht die Zeit, eine rote Ampel ist dort gut zu erkennen.
	Show(ESLSignal::Red);
}

void ASLTrafficLight::Refresh()
{
	const USLRoadGraphSubsystem* const Roads = GetWorld()->GetSubsystem<USLRoadGraphSubsystem>();
	if (Roads == nullptr)
	{
		return;
	}
	Show(Roads->GetSignal(JunctionId, Arm));
	const double WaitSec = Roads->GetTimeToChangeSec(JunctionId);
	if (WaitSec > 0.0)
	{
		GetWorldTimerManager().SetTimer(ChangeTimer, this, &ASLTrafficLight::Refresh, static_cast<float>(WaitSec + MarginSec), /*bLoop*/ false);
	}
}

void ASLTrafficLight::Show(ESLSignal Signal)
{
	Shown = Signal;
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		const bool bIsLit = LampSignals[Index] == Signal && LitMaterials.IsValidIndex(Index);
		Lamps[Index]->SetMaterial(0, bIsLit ? LitMaterials[Index].Get() : DarkMaterial.Get());
	}
}
