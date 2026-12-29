#include "SLCar.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/SLVehicleSim.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Optional.h"
#include "SLCarDashboard.h"
#include "SLCarFit.h"
#include "SLCarLightsComponent.h"
#include "SLCarLookComponent.h"
#include "SLCarModel.h"
#include "SLCarSubsystem.h"
#include "SLFuelComponent.h"
#include "SLLog.h"
#include "SLSeatLayout.h"
#include "SLTypes.h"
#include "SLVehicleMovement.h"
#include "SLVehiclePhys.h"
#include "SLVehicleSeatComponent.h"
#include "SLVehicleUnits.h"

namespace
{
	/** So nah vor oder hinter dem Auto erreicht man Haube und Kofferraum. */
	constexpr double LidReachCm = 110.0;
	/** Langsamer gilt das Auto als abgestellt. Schneller bleiben die Klappen zu. */
	constexpr double StandKmh = 3.0;

	void ReadParams(const USkeletalMesh& Mesh, TArray<FName>& OutScalars, TArray<FName>& OutColors)
	{
		for (const FSkeletalMaterial& Slot : Mesh.GetMaterials())
		{
			if (Slot.MaterialInterface == nullptr)
			{
				continue;
			}
			TArray<FMaterialParameterInfo> Infos;
			TArray<FGuid> Ids;
			Slot.MaterialInterface->GetAllScalarParameterInfo(Infos, Ids);
			for (const FMaterialParameterInfo& Info : Infos)
			{
				OutScalars.AddUnique(Info.Name);
			}
			Slot.MaterialInterface->GetAllVectorParameterInfo(Infos, Ids);
			for (const FMaterialParameterInfo& Info : Infos)
			{
				OutColors.AddUnique(Info.Name);
			}
		}
	}
}

FArchive& operator<<(FArchive& Ar, FSLCarSave& Save)
{
	return Ar << Save.Liters << Save.Dirt01 << Save.Paint << Save.Windows;
}

ASLCar::ASLCar(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Interior = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Interior"));
	Interior->SetupAttachment(GetMesh());
	Interior->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Interior->SetGenerateOverlapEvents(false);
	Parts = CreateDefaultSubobject<USLCarPartsComponent>(TEXT("Parts"));
	Lights = CreateDefaultSubobject<USLCarLightsComponent>(TEXT("Lights"));
	Fuel = CreateDefaultSubobject<USLFuelComponent>(TEXT("Fuel"));
	Dashboard = CreateDefaultSubobject<USLCarDashboard>(TEXT("Dashboard"));
	Look = CreateDefaultSubobject<USLCarLookComponent>(TEXT("Look"));
}

void ASLCar::PreRegisterAllComponents()
{
	if (Model != nullptr && FittedPhys == nullptr)
	{
		FitMesh();
	}
	Super::PreRegisterAllComponents();
}

const USLVehiclePhys* ASLCar::FindPhys()
{
	return FittedPhys != nullptr ? FittedPhys.Get() : Super::FindPhys();
}

const USLSeatLayout* ASLCar::FindSeatLayout()
{
	return FittedSeats != nullptr ? FittedSeats.Get() : Super::FindSeatLayout();
}

FName ASLCar::GetDefinitionId() const
{
	return Model != nullptr ? Model->VehicleId : Super::GetDefinitionId();
}

void ASLCar::FitMesh()
{
	const USLVehiclePhys* const Source = Model->Phys != nullptr ? Model->Phys.Get() : GetDefault<USLVehiclePhys>();
	FittedPhys = DuplicateObject<USLVehiclePhys>(Source, this);
	FittedSeats = Model->MakeSeatLayout(*this);
	Bones = Model->Bones;
	Params = Model->Params;
	if (Model->Mesh == nullptr)
	{
		return;
	}

	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(Model->MeshTurnDeg));
	TArray<FSLCarBone> Places = FSLCarNames::ReadBones(Model->Mesh->GetRefSkeleton(), Model->MeshTurnDeg);
	// Erst die Räder: Aus ihnen folgt, wo im Modell der Nullpunkt des Fahrzeugs liegt. Danach stimmen auch die Orte der Türen.
	const FSLCarFit Fit = FSLCarFit::Find(Places, FSLCarNames::FindBones(Places, Model->Bones, {}));
	for (FSLCarBone& Bone : Places)
	{
		Bone.PlaceCm.X += Fit.ShiftCm;
	}
	TArray<FVector> Hinges;
	for (const FSLDoorSpec& Door : FittedSeats->Doors)
	{
		Hinges.Add(Door.HingeCm);
	}
	Bones = FSLCarNames::FindBones(Places, Model->Bones, Hinges);
	Fit.ApplyTo(*FittedPhys, Model->Mesh->GetBounds().GetBox().TransformBy(FTransform(Turn)));
	FSLCarFit::ApplyTo(*FittedSeats, Places, Bones);

	TArray<FName> Scalars;
	TArray<FName> Colors;
	ReadParams(*Model->Mesh, Scalars, Colors);
	Params = FSLCarNames::FindParams(Scalars, Colors, Model->Params);

	USkeletalMeshComponent& Body = *GetMesh();
	Body.SetSkeletalMeshAsset(Model->Mesh);
	Body.SetRelativeLocationAndRotation(FVector(Fit.ShiftCm, 0.0, 0.0), Turn);
	Body.SetAnimInstanceClass(USLCarAnimInstance::StaticClass());
	// Autos, die niemand sieht, brauchen keine Pose.
	Body.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Interior->SetSkeletalMeshAsset(Model->InteriorMesh);
	Interior->SetLeaderPoseComponent(&Body);

	// Die Physik kennt die Räder unter ihren festen Namen, das Modell hat eigene.
	for (int32 Index = 0; Index < GetWheeledMovement()->WheelSetups.Num() && Index < Bones.Wheels.Num(); ++Index)
	{
		// Ein Rad ganz ohne Namen nimmt Chaos nicht an.
		if (!Bones.Wheels[Index].IsNone())
		{
			GetWheeledMovement()->WheelSetups[Index].BoneName = Bones.Wheels[Index];
		}
	}
	if (!Fit.bHasWheels)
	{
		UE_LOG(LogSLVehicle, Warning, TEXT("%s: Nicht alle Raeder erkannt. sl.Car.Check zeigt alle Knochen, danach in %s eintragen"), *GetName(), *Model->GetName());
	}
}

void ASLCar::BeginPlay()
{
	Super::BeginPlay();

	if (Model == nullptr)
	{
		UE_LOG(LogSLVehicle, Error, TEXT("%s hat kein Automodell (DA_Car_*)"), *GetName());
		return;
	}
	USLVehicleMovement& Movement = *GetWheeledMovement();
	Parts->Setup(*Model, Bones, *GetSeats(), Movement);
	Lights->Setup(Params, Model->LampOnFactor, Movement, *GetMesh());
	Fuel->Setup(*Model, Movement);
	Dashboard->Setup(*Model, Bones, Params, *GetMesh());
	Look->Setup(*Model, Params, Movement, *GetMesh(), GetTypeHash(GetSaveGuid()));
	if (USLCarSubsystem* const Cars = GetWorld()->GetSubsystem<USLCarSubsystem>())
	{
		Cars->AddCar(*this);
	}
}

void ASLCar::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USLCarSubsystem* const Cars = GetWorld()->GetSubsystem<USLCarSubsystem>())
	{
		Cars->RemoveCar(*this);
	}
	Super::EndPlay(EndPlayReason);
}

void ASLCar::Step(double DeltaSec, double CameraCm)
{
	USLVehicleMovement& Movement = *GetWheeledMovement();
	const FSLVehicleInput& Input = Movement.GetInput();
	// Der Verkehr hat keine Figur am Steuer. Dort zählt, ob jemand Gas gibt, bremst oder noch rollt.
	const bool bRolling = Movement.IsEngineOn() && (Input.Brake > 0.0f || GetVelocity().Size() * SLVehicleUnits::KmhPerCmPerSec > StandKmh);
	const bool bWanted = GetController() != nullptr || Input.Throttle != 0.0f || bRolling || GetSeats()->GetOccupant(USLSeatLayout::DriverSeat) != nullptr;
	Fuel->Step(DeltaSec, bWanted);
	Parts->Step(DeltaSec);
	Lights->Step(DeltaSec);
	Look->Step(DeltaSec);

	Interior->SetVisibility(CameraCm < Model->InteriorM * SLVehicleUnits::CmPerM);
	const bool bGauges = CameraCm < Model->GaugeM * SLVehicleUnits::CmPerM;
	if (bGauges)
	{
		Dashboard->Step(DeltaSec, Movement.GetState(), Movement.IsEngineOn());
	}
	if (Model->Mesh != nullptr)
	{
		BoneMoves.Reset();
		Parts->AddMoves(BoneMoves);
		Dashboard->AddMoves(*Parts, BoneMoves);
	}
}

TOptional<ESLCarLid> ASLCar::FindLid(const AActor& Actor) const
{
	if (Model == nullptr || GetSeats()->IsLocked() || GetVelocity().Size() * SLVehicleUnits::KmhPerCmPerSec > StandKmh)
	{
		return {};
	}
	const FVector Place = GetActorTransform().InverseTransformPosition(Actor.GetActorLocation());
	const double HalfLengthCm = GetPhys()->LengthM * SLVehicleUnits::CmPerM / 2.0;
	const double HalfWidthCm = GetPhys()->WidthM * SLVehicleUnits::CmPerM / 2.0;
	const double OutCm = FMath::Abs(Place.X) - HalfLengthCm;
	if (FMath::Abs(Place.Y) > HalfWidthCm || OutCm < 0.0 || OutCm > LidReachCm)
	{
		return {};
	}
	return Place.X > 0.0 ? ESLCarLid::Hood : ESLCarLid::Trunk;
}

bool ASLCar::CanInteract(AActor* Actor) const
{
	return (Actor != nullptr && FindLid(*Actor).IsSet()) || Super::CanInteract(Actor);
}

void ASLCar::BeginInteract(AActor* Actor)
{
	const TOptional<ESLCarLid> Lid = Actor != nullptr ? FindLid(*Actor) : TOptional<ESLCarLid>();
	if (Lid.IsSet())
	{
		Parts->SetLidOpen(*Lid, !Parts->IsLidOpen(*Lid));
		return;
	}
	Super::BeginInteract(Actor);
}

FText ASLCar::GetPrompt() const
{
	// Den Hinweis sieht nur der Spieler, deshalb zählt seine Figur.
	const APlayerController* const Player = GetWorld()->GetFirstPlayerController();
	const APawn* const Viewer = Player != nullptr ? Player->GetPawn() : nullptr;
	const TOptional<ESLCarLid> Lid = Viewer != nullptr ? FindLid(*Viewer) : TOptional<ESLCarLid>();
	if (!Lid.IsSet())
	{
		return Super::GetPrompt();
	}
	const bool bOpen = Parts->IsLidOpen(*Lid);
	if (*Lid == ESLCarLid::Hood)
	{
		return bOpen ? NSLOCTEXT("SLCar", "ShutHood", "Haube schlie\u00dfen") : NSLOCTEXT("SLCar", "OpenHood", "Haube \u00f6ffnen");
	}
	return bOpen ? NSLOCTEXT("SLCar", "ShutTrunk", "Kofferraum schlie\u00dfen") : NSLOCTEXT("SLCar", "OpenTrunk", "Kofferraum \u00f6ffnen");
}

void ASLCar::AddDebugLines(TArray<FString>& OutLines) const
{
	Super::AddDebugLines(OutLines);
	if (Model != nullptr)
	{
		OutLines.Add(FString::Printf(TEXT("%s, Tank %.1f von %.0f l, Motor %s, Schmutz %.0f %%"), *Model->VehicleId.ToString(), Fuel->GetLiters(), Fuel->GetTankL(),
			GetWheeledMovement()->IsEngineOn() ? TEXT("an") : TEXT("aus"), Look->GetDirt01() * 100.0));
	}
}

FSLCarSave ASLCar::MakeSave() const
{
	FSLCarSave Save;
	Save.Liters = Fuel->GetLiters();
	Save.Dirt01 = Look->GetDirt01();
	Save.Paint = Look->GetPaint();
	for (int32 Door = 0; Door < Parts->GetWindowCount(); ++Door)
	{
		Save.Windows.Add(static_cast<uint8>(Parts->GetWindow(Door)));
	}
	return Save;
}

void ASLCar::ApplySave(const FSLCarSave& Save)
{
	Fuel->SetLiters(Save.Liters);
	Look->SetDirt01(Save.Dirt01);
	Look->SetPaint(Save.Paint);
	Parts->RepairWindows();
	for (int32 Door = 0; Door < Parts->GetWindowCount() && Door < Save.Windows.Num(); ++Door)
	{
		Parts->SetWindow(Door, static_cast<ESLCarWindow>(FMath::Min<uint8>(Save.Windows[Door], static_cast<uint8>(ESLCarWindow::Broken))));
	}
}
