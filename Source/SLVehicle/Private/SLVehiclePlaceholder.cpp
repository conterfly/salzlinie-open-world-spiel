#include "SLVehiclePlaceholder.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Perf/SLTimingScope.h"
#include "SLCabinShape.h"
#include "SLSeatLayout.h"
#include "SLVehicle.h"
#include "SLVehicleCsv.h"
#include "SLVehicleHull.h"
#include "SLVehicleMovement.h"
#include "SLVehicleSeatComponent.h"
#include "SLVehicleUnits.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Würfel und Zylinder der Engine sind 100 cm groß. */
	constexpr double ShapeCm = 100.0;

	constexpr double SpokeThicknessCm = 5.0;

	/** Der Balken schaut so weit aus dem Reifen heraus, dass man ihn sieht. */
	constexpr double SpokeWidthFactor = 1.1;
	constexpr double SpokeLengthFactor = 0.85;

	/** Reihenfolge in Blocks */
	constexpr int32 SteeringBlock = 0;
	constexpr int32 FirstDoorBlock = 1;

	/** Kleinere Drehungen des Lenkrads sieht niemand. */
	constexpr double WheelStepDeg = 0.5;
}

USLVehiclePlaceholder::USLVehiclePlaceholder()
{
	// Tick, weil sich die Räder in jedem Bild bewegen. Mit einem Skeletal Mesh bleibt er aus. Nach der Physik, damit sie zum Auto passen.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	CubeMesh = Cube.Object;
	CylinderMesh = Cylinder.Object;
}

template <typename ComponentType>
ComponentType* USLVehiclePlaceholder::AddPart(UStaticMesh* Mesh)
{
	ComponentType* const Component = NewObject<ComponentType>(GetOwner(), NAME_None, RF_Transient);
	Component->SetStaticMesh(Mesh);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetGenerateOverlapEvents(false);
	Component->SetCanEverAffectNavigation(false);
	Component->SetupAttachment(this);
	Component->RegisterComponent();
	return Component;
}

void USLVehiclePlaceholder::Show(const USLVehicleHull& Hull, const USLVehicleMovement& InMovement, USLVehicleSeatComponent& InSeats, double TireWidthCm)
{
	Movement = &InMovement;
	const FSLVehicleSpec& Spec = Movement->GetSpec();
	const int32 WheelCount = Spec.Wheels.Num();
	if (Blocks == nullptr)
	{
		Blocks = AddPart<UInstancedStaticMeshComponent>(CubeMesh);
		Seats = &InSeats;
		InSeats.OnDoorMoved.AddUObject(this, &USLVehiclePlaceholder::HandleDoorMoved);
	}
	while (Tires.Num() < WheelCount)
	{
		Tires.Add(AddPart<UStaticMeshComponent>(CylinderMesh));
		Spokes.Add(AddPart<UStaticMeshComponent>(CubeMesh));
	}

	const double InnerTrackCm = (Spec.Wheels[1].MountM.Y - Spec.Wheels[0].MountM.Y) * SLVehicleUnits::CmPerM - TireWidthCm;
	TArray<FTransform> Transforms;
	Transforms.Add(SLCabinShape::MakeSteeringWheel(*Seats, DrawnWheelDeg));
	for (int32 Door = 0; Door < Seats->GetLayout().Doors.Num(); ++Door)
	{
		Transforms.Add(SLCabinShape::MakeDoor(*Seats, Door, Seats->GetDoorDeg(Door)));
	}
	for (const FBox& Box : SLCabinShape::MakeBody(Hull, *Seats, InnerTrackCm))
	{
		Transforms.Add(SLCabinShape::ToCube(Box));
	}
	Blocks->ClearInstances();
	Blocks->AddInstances(Transforms, /*bShouldReturnIndices*/ false);

	for (int32 Index = 0; Index < WheelCount; ++Index)
	{
		const double DiameterCm = Spec.Wheels[Index].RadiusM * 2.0 * SLVehicleUnits::CmPerM;
		Tires[Index]->SetRelativeScale3D(FVector(DiameterCm, DiameterCm, TireWidthCm) / ShapeCm);
		Spokes[Index]->SetRelativeScale3D(FVector(DiameterCm * SpokeLengthFactor, TireWidthCm * SpokeWidthFactor, SpokeThicknessCm) / ShapeCm);
	}
	UpdateWheels();
	SetComponentTickEnabled(true);
}

FVector USLVehiclePlaceholder::GetWheelLocation(int32 Wheel) const
{
	return Tires[Wheel]->GetComponentLocation();
}

FTransform USLVehiclePlaceholder::GetDoorTransform(int32 Door) const
{
	FTransform Result;
	Blocks->GetInstanceTransform(FirstDoorBlock + Door, Result, /*bWorldSpace*/ true);
	return Result;
}

void USLVehiclePlaceholder::HandleDoorMoved(int32 Door, double AngleDeg)
{
	Blocks->UpdateInstanceTransform(FirstDoorBlock + Door, SLCabinShape::MakeDoor(*Seats, Door, AngleDeg), /*bWorldSpace*/ false, /*bMarkRenderStateDirty*/ true);
}

void USLVehiclePlaceholder::UpdateSteeringWheel(double WheelDeg)
{
	if (FMath::Abs(WheelDeg - DrawnWheelDeg) >= WheelStepDeg)
	{
		DrawnWheelDeg = WheelDeg;
		Blocks->UpdateInstanceTransform(SteeringBlock, SLCabinShape::MakeSteeringWheel(*Seats, WheelDeg), /*bWorldSpace*/ false, /*bMarkRenderStateDirty*/ true);
	}
}

void USLVehiclePlaceholder::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (Movement != nullptr && Movement->IsAwake())
	{
		SL_TIMING_SCOPE(SLVehicle, Placeholder, Animation);
		UpdateWheels();
		if (Seats->GetOccupant(USLSeatLayout::DriverSeat) != nullptr)
		{
			const ASLVehicle* const Car = Cast<ASLVehicle>(GetOwner());
			UpdateSteeringWheel(Car != nullptr ? Car->GetSteeringWheelDeg() : 0.0);
		}
	}
}

void USLVehiclePlaceholder::UpdateWheels()
{
	const FSLVehicleSpec& Spec = Movement->GetSpec();
	const FSLVehicleReadout Readout = Movement->GetReadout();
	for (int32 Index = 0; Index < Tires.Num() && Index < Readout.Wheels.Num(); ++Index)
	{
		const FSLWheelMotion& Wheel = Readout.Wheels[Index].Motion;
		const FVector Center = (Spec.MassCenterM + Spec.Wheels[Index].MountM + FVector(0.0, 0.0, Wheel.TravelM)) * SLVehicleUnits::CmPerM;

		// Rollt das Rad vorwärts, dreht es sich um die Achse nach rechts: oben nach vorn.
		const FQuat Turned = FQuat(FVector::UpVector, Wheel.SteerRad) * FQuat(FVector::RightVector, Wheel.SpinRad);
		Spokes[Index]->SetRelativeLocationAndRotation(Center, Turned);

		// Der Zylinder der Engine steht, das Rad liegt quer.
		Tires[Index]->SetRelativeLocationAndRotation(Center, Turned * FQuat(FVector::ForwardVector, UE_DOUBLE_HALF_PI));
	}
}
