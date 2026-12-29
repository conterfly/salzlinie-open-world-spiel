#include "SLVehicleSimulation.h"

#include "ChaosVehicleManagerAsyncCallback.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Perf/SLTimingScope.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLVehicleCsv.h"
#include "SLVehicleUnits.h"

namespace
{
	/** Nur fester Boden wie in Modul 009: keine Personen, Fahrzeuge oder losen Gegenstände. */
	FCollisionResponseParams MakeGroundResponses()
	{
		FCollisionResponseParams Responses(ECR_Ignore);
		Responses.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
		Responses.CollisionResponse.SetResponse(ECC_WorldDynamic, ECR_Block);
		return Responses;
	}
}

FSLVehicleSimulation::FSLVehicleSimulation(const FSLVehicleSpec& InSpec, const TSharedRef<FSLVehicleExchange>& InExchange, const AActor* Vehicle)
	: Spec(InSpec)
	, Exchange(InExchange)
	, TraceParams(SCENE_QUERY_STAT(SLWheel), /*bInTraceComplex*/ false, Vehicle)
{
	TraceParams.bReturnPhysicalMaterial = true;
	Contacts.SetNum(Spec.Wheels.Num());
	ResetCount = Exchange->GetOrders().ResetCount;
	Dynamics.Reset(Spec);
	Publish();
}

void FSLVehicleSimulation::UpdateState(float DeltaTime, const FChaosVehicleAsyncInput& InputData, Chaos::FRigidBodyHandle_Internal* Handle)
{
	// Die Radklasse des Plugins würde hier eigene Strahlen mit ihren eigenen Maßen schießen.
	UChaosVehicleSimulation::UpdateState(DeltaTime, InputData, Handle);
}

void FSLVehicleSimulation::ApplyInput(const FControlInputs& ControlInputs, float DeltaTime)
{
	// Die Eingaben kommen über FSLVehicleExchange.
}

FVector FSLVehicleSimulation::GetMassCenterCm() const
{
	return VehicleState.VehicleWorldTransform.TransformPositionNoScale(Spec.MassCenterM * SLVehicleUnits::CmPerM);
}

void FSLVehicleSimulation::UpdateSimulation(float DeltaTime, const FChaosVehicleAsyncInput& InputData, Chaos::FRigidBodyHandle_Internal* Handle)
{
	SL_TIMING_SCOPE(SLVehicle, Simulation, Physics);

	const FSLVehicleOrders Orders = Exchange->GetOrders();
	if (Orders.ResetCount != ResetCount)
	{
		ResetCount = Orders.ResetCount;
		Dynamics.Reset(Spec, Orders.ResetForwardMs);
		StepsSinceTrace = 0;
	}

	if (StepsSinceTrace == 0)
	{
		FindGround();
	}
	StepsSinceTrace = (StepsSinceTrace + 1) % FMath::Max(Orders.TraceInterval, 1);

	FSLBodyMotion Body;
	Body.Rotation = VehicleState.VehicleWorldTransform.GetRotation();
	Body.VelocityMs = VehicleState.VehicleWorldVelocity / SLVehicleUnits::CmPerM;
	Body.AngularRadS = VehicleState.VehicleWorldAngularVelocity;
	const double GravityMs2 = FMath::Abs(InputData.PhysicsInputs.GravityZ) / SLVehicleUnits::CmPerM;
	const FSLVehicleForces Forces = Dynamics.Advance(DeltaTime, Orders.SubstepCount, GravityMs2, Body, MakeGround(Orders), Orders.Controls, Orders.Condition, Spec);

	if (ensureMsgf(!Forces.ForceN.ContainsNaN() && !Forces.TorqueNm.ContainsNaN(), TEXT("Fahrdynamik liefert keine Zahl, das Auto wird zurueckgesetzt")))
	{
		AddForce(Forces.ForceN * SLVehicleUnits::ChaosPerN);
		AddTorqueInRadians(Forces.TorqueNm * SLVehicleUnits::ChaosPerNm);
	}
	else
	{
		Dynamics.Reset(Spec);
	}
	Publish();
}

void FSLVehicleSimulation::FindGround()
{
	static const FCollisionResponseParams GroundResponses = MakeGroundResponses();

	const FVector MassCenter = GetMassCenterCm();
	const FQuat Rotation = VehicleState.VehicleWorldTransform.GetRotation();
	const FVector Up = Rotation.GetUpVector();
	for (int32 Index = 0; Index < Contacts.Num(); ++Index)
	{
		const FSLWheelSpec& Wheel = Spec.Wheels[Index];
		const FVector Mount = MassCenter + Rotation.RotateVector(Wheel.MountM * SLVehicleUnits::CmPerM);

		// Von der Oberkante des eingefederten Rades bis zur Unterkante des ausgefederten
		const FVector Start = Mount + Up * ((Wheel.BumpTravelM + Wheel.RadiusM) * SLVehicleUnits::CmPerM);
		const FVector End = Mount - Up * ((Wheel.DroopTravelM + Wheel.RadiusM) * SLVehicleUnits::CmPerM);

		FHitResult Hit;
		FContact& Contact = Contacts[Index];
		const bool bBlocked = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, TraceParams, GroundResponses);
		if (bBlocked && Hit.bStartPenetrating)
		{
			// Der Strahl beginnt im Boden. Bis das Auto wieder frei ist, gilt der letzte gefundene Boden.
			continue;
		}
		Contact.bHit = bBlocked;
		if (bBlocked)
		{
			Contact.PointCm = Hit.ImpactPoint;
			Contact.Normal = Hit.ImpactNormal;
			Contact.Material = Hit.PhysMaterial;
		}
	}
}

TArray<FSLWheelGround, TInlineAllocator<4>> FSLVehicleSimulation::MakeGround(const FSLVehicleOrders& Orders) const
{
	const FVector MassCenter = GetMassCenterCm();
	TArray<FSLWheelGround, TInlineAllocator<4>> Ground;
	Ground.SetNum(Contacts.Num());
	for (int32 Index = 0; Index < Contacts.Num(); ++Index)
	{
		Ground[Index].PointM = (Contacts[Index].PointCm - MassCenter) / SLVehicleUnits::CmPerM;
		Ground[Index].Normal = Contacts[Index].Normal;
		Ground[Index].bHit = Contacts[Index].bHit;
		if (Orders.Surfaces.IsValidIndex(Index))
		{
			Ground[Index].Friction = Orders.Surfaces[Index].Friction;
			Ground[Index].RollingResistance = Orders.Surfaces[Index].RollingResistance;
		}
	}
	return Ground;
}

void FSLVehicleSimulation::Publish() const
{
	FSLVehicleReadout Readout;
	Readout.Wheels.SetNum(Contacts.Num());
	for (int32 Index = 0; Index < Contacts.Num(); ++Index)
	{
		Readout.Wheels[Index].Motion = Dynamics.GetWheels()[Index];
		Readout.Wheels[Index].ContactCm = Contacts[Index].PointCm;
		Readout.Wheels[Index].Normal = Contacts[Index].Normal;
		Readout.Wheels[Index].Material = Contacts[Index].Material;
	}
	Readout.EngineRpm = Dynamics.GetDriveline().GetEngineRadS() * SLVehicleUnits::RpmPerRadS;
	Readout.Gear = Dynamics.GetDriveline().GetGear();
	Readout.Steer = Dynamics.GetSteer();
	Readout.Throttle01 = Dynamics.GetThrottle01();
	Readout.Brake01 = Dynamics.GetBrake01();
	Exchange->SetReadout(Readout);
}

void FSLVehicleSimulation::FillOutputState(FChaosVehicleAsyncOutput& Output)
{
	// Damit laufen Animation Blueprints mit VehicleAnimationInstance und die Debug-Anzeige des Plugins.
	FPhysicsVehicleOutput& Result = Output.VehicleSimOutput;
	Result.CurrentGear = Dynamics.GetDriveline().GetGear();
	Result.TargetGear = Result.CurrentGear;
	Result.EngineRPM = static_cast<float>(Dynamics.GetDriveline().GetEngineRadS() * SLVehicleUnits::RpmPerRadS);

	const TConstArrayView<FSLWheelMotion> Wheels = Dynamics.GetWheels();
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		const FSLWheelMotion& Wheel = Wheels[Index];
		const FSLWheelSpec& WheelSpec = Spec.Wheels[Index];
		FWheelsOutput& Out = Result.Wheels.AddDefaulted_GetRef();
		Out.InContact = Wheel.bGrounded;
		Out.SteeringAngle = static_cast<float>(FMath::RadiansToDegrees(Wheel.SteerRad));
		Out.AngularPosition = static_cast<float>(Wheel.SpinRad);
		Out.AngularVelocity = static_cast<float>(Wheel.SpinRadS);
		Out.WheelRadius = static_cast<float>(WheelSpec.RadiusM * SLVehicleUnits::CmPerM);
		Out.bIsSlipping = Wheel.SlipShare > 1.0 && FMath::Abs(Wheel.Slip.X) > Spec.Tire.PeakSlip.X;
		Out.SlipMagnitude = static_cast<float>(FMath::Abs(Wheel.Slip.X));
		Out.bIsSkidding = Wheel.SlipShare > 1.0 && FMath::Abs(Wheel.Slip.Y) > Spec.Tire.PeakSlip.Y;
		Out.SkidMagnitude = static_cast<float>(FMath::Abs(Wheel.Slip.Y));
		Out.SlipAngle = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan(Wheel.Slip.Y)));
		Out.SuspensionOffset = static_cast<float>(Wheel.TravelM * SLVehicleUnits::CmPerM);
		Out.SpringForce = static_cast<float>(Wheel.LoadN);
		Out.NormalizedSuspensionLength = static_cast<float>((WheelSpec.BumpTravelM - Wheel.TravelM) / (WheelSpec.BumpTravelM + WheelSpec.DroopTravelM));
		Out.bABSActivated = Wheel.bAbsActive;
		Out.bBlockingHit = Contacts[Index].bHit;
		Out.ImpactPoint = Contacts[Index].PointCm;
		Out.HitLocation = Contacts[Index].PointCm;
		Out.PhysMaterial = Contacts[Index].Material;
	}
}
