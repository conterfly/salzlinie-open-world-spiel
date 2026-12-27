#include "SLVehiclePlaceholder.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "SLVehicleCsv.h"
#include "SLVehicleHull.h"
#include "SLVehicleMovement.h"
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

UStaticMeshComponent* USLVehiclePlaceholder::AddPart(UStaticMesh* Mesh)
{
	UStaticMeshComponent* const Component = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Component->SetStaticMesh(Mesh);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetGenerateOverlapEvents(false);
	Component->SetCanEverAffectNavigation(false);
	Component->SetupAttachment(this);
	Component->RegisterComponent();
	return Component;
}

void USLVehiclePlaceholder::Show(const USLVehicleHull& Hull, const USLVehicleMovement& InMovement, double TireWidthCm)
{
	Movement = &InMovement;
	const FSLVehicleSpec& Spec = Movement->GetSpec();
	const int32 WheelCount = Spec.Wheels.Num();
	while (BodyParts.Num() < Hull.GetBoxes().Num())
	{
		BodyParts.Add(AddPart(CubeMesh));
	}
	while (Tires.Num() < WheelCount)
	{
		Tires.Add(AddPart(CylinderMesh));
		Spokes.Add(AddPart(CubeMesh));
	}

	// Der Aufbau ist so schmal, dass die Räder daneben sichtbar bleiben.
	const double InnerTrackCm = (Spec.Wheels[1].MountM.Y - Spec.Wheels[0].MountM.Y) * SLVehicleUnits::CmPerM - TireWidthCm;
	for (int32 Index = 0; Index < BodyParts.Num(); ++Index)
	{
		const FBox& Box = Hull.GetBoxes()[Index];
		FVector Size = Box.GetSize();
		Size.Y = FMath::Min(Size.Y, InnerTrackCm);
		BodyParts[Index]->SetRelativeLocation(Box.GetCenter());
		BodyParts[Index]->SetRelativeScale3D(Size / ShapeCm);
	}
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

void USLVehiclePlaceholder::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (Movement != nullptr && Movement->IsAwake())
	{
		CSV_SCOPED_TIMING_STAT(SLVehicle, Placeholder);
		UpdateWheels();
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
