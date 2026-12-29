#include "SLCarSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Perf/SLTimingScope.h"
#include "Save/SLSaveSubsystem.h"
#include "SLVehicleCsv.h"
#include "SLVehicleUnits.h"
#include "Stats/Stats.h"

bool USLCarSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USLCarSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->RegisterSaveable(*this);
	}
}

void USLCarSubsystem::Deinitialize()
{
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->UnregisterSaveable(*this);
	}
	Super::Deinitialize();
}

TStatId USLCarSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLCarSubsystem, STATGROUP_Tickables);
}

void USLCarSubsystem::AddCar(ASLCar& Car)
{
	Cars.AddDefaulted_GetRef().Car = &Car;
}

void USLCarSubsystem::RemoveCar(ASLCar& Car)
{
	Cars.RemoveAll([&Car](const FEntry& Entry) { return !Entry.Car.IsValid() || Entry.Car.Get() == &Car; });
}

void USLCarSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SL_TIMING_SCOPE(SLVehicle, Cars, Gameplay);

	if (!Loaded.IsEmpty())
	{
		ApplyLoaded();
	}
	const APlayerController* const Player = GetWorld()->GetFirstPlayerController();
	const APlayerCameraManager* const Camera = Player != nullptr ? Player->PlayerCameraManager : nullptr;
	++FrameCount;
	for (int32 Index = 0; Index < Cars.Num(); ++Index)
	{
		FEntry& Entry = Cars[Index];
		ASLCar* const Car = Entry.Car.Get();
		if (Car == nullptr)
		{
			continue;
		}
		Entry.WaitedSec += DeltaTime;
		// Ohne Kamera, z. B. im Test, ist jedes Auto nah.
		const double CameraCm = Camera != nullptr ? FVector::Dist(Camera->GetCameraLocation(), Car->GetActorLocation()) : 0.0;
		if (CameraCm < NearM * SLVehicleUnits::CmPerM || (FrameCount + Index) % FarInterval == 0)
		{
			Car->Step(Entry.WaitedSec, CameraCm);
			Entry.WaitedSec = 0.0;
		}
	}
}

void USLCarSubsystem::ApplyLoaded()
{
	for (const FEntry& Entry : Cars)
	{
		FSLCarSave Save;
		if (ASLCar* const Car = Entry.Car.Get(); Car != nullptr && Loaded.RemoveAndCopyValue(Car->GetSaveGuid(), Save))
		{
			Car->ApplySave(Save);
		}
	}
	// Alle Autos des Spielstands stehen schon. Was übrig ist, gehört zu keinem mehr.
	Loaded.Reset();
}

void USLCarSubsystem::WriteSave(FArchive& Ar)
{
	TMap<FGuid, FSLCarSave> States;
	for (const FEntry& Entry : Cars)
	{
		if (const ASLCar* const Car = Entry.Car.Get())
		{
			States.Add(Car->GetSaveGuid(), Car->MakeSave());
		}
	}
	Ar << States;
}

void USLCarSubsystem::ReadSave(FArchive& Ar, int32 Version)
{
	TMap<FGuid, FSLCarSave> States;
	Ar << States;
	if (!Ar.IsError())
	{
		Loaded = MoveTemp(States);
	}
}
