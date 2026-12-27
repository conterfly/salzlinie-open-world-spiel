#include "SLVehicleHull.h"

#include "Engine/CollisionProfile.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/BodySetup.h"

namespace
{
	/** Blech federt beim Aufprall kaum zurück. */
	constexpr float BodyRestitution = 0.05f;
}

USLVehicleHull::USLVehicleHull()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetCollisionProfileName(UCollisionProfile::Vehicle_ProfileName);
	SetGenerateOverlapEvents(true);
	SetCanEverAffectNavigation(false);
	SetMobility(EComponentMobility::Movable);

	BodyInstance.bSimulatePhysics = true;
	BodyInstance.bNotifyRigidBodyCollision = true;

	// Mit 200 km/h legt ein Auto je Physik-Schritt einen halben Meter zurück. Ohne CCD käme es durch dünne Wände.
	BodyInstance.bUseCCD = true;

	// Den Luftwiderstand rechnet FSLVehicleDynamics.
	BodyInstance.LinearDamping = 0.0f;
	BodyInstance.AngularDamping = 0.0f;
}

void USLVehicleHull::SetShape(TConstArrayView<FBox> InBoxes, float Friction)
{
	Boxes = TArray<FBox>(InBoxes);

	Shape = NewObject<UBodySetup>(this, NAME_None, RF_Transient);
	Shape->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	Shape->bNeverNeedsCookedCollisionData = true;
	for (const FBox& Box : Boxes)
	{
		const FVector Size = Box.GetSize();
		FKBoxElem Element(static_cast<float>(Size.X), static_cast<float>(Size.Y), static_cast<float>(Size.Z));
		Element.Center = Box.GetCenter();
		Shape->AggGeom.BoxElems.Add(Element);
	}

	// Der kleinere Reibwert gilt, sonst würde rauer Beton ein streifendes Auto herumreißen.
	Material = NewObject<UPhysicalMaterial>(this, NAME_None, RF_Transient);
	Material->Friction = Friction;
	Material->bOverrideFrictionCombineMode = true;
	Material->FrictionCombineMode = EFrictionCombineMode::Min;
	Material->Restitution = BodyRestitution;
	BodyInstance.SetPhysMaterialOverride(Material);

	if (IsRegistered())
	{
		RecreatePhysicsState();
		UpdateBounds();
	}
}

UBodySetup* USLVehicleHull::GetBodySetup()
{
	return Shape;
}

FBoxSphereBounds USLVehicleHull::CalcBounds(const FTransform& LocalToWorld) const
{
	if (Boxes.IsEmpty())
	{
		return FBoxSphereBounds(LocalToWorld.GetLocation(), FVector::ZeroVector, 0.0);
	}
	FBox Sum(ForceInit);
	for (const FBox& Box : Boxes)
	{
		Sum += Box;
	}
	return FBoxSphereBounds(Sum).TransformBy(LocalToWorld);
}
