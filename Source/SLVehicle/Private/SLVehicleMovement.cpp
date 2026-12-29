#include "SLVehicleMovement.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/SLEffects.h"
#include "Interfaces/SLGroundTracks.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "Interfaces/SLWeather.h"
#include "Perf/SLTimingScope.h"
#include "Physics/PhysicsInterfaceCore.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/BodyInstance.h"
#include "SLEventBus.h"
#include "SLGameplayTags.h"
#include "SLServices.h"
#include "SLVehicleCsv.h"
#include "SLVehiclePhys.h"
#include "SLVehicleSimulation.h"
#include "SLVehicleUnits.h"
#include "SLWheelFront.h"
#include "SLWheelRear.h"
#include "StructUtils/InstancedStruct.h"

namespace
{
	/** Teilschritte je Physik-Schritt. Unter 2 wird der Reifenschlupf beim Anfahren zu grob. */
	constexpr int32 NearSubsteps = 4;
	constexpr int32 FarSubsteps = 2;

	/** Ferne Autos suchen den Boden in jedem zweiten Physik-Schritt und den Untergrund seltener. */
	constexpr int32 FarTraceInterval = 2;
	constexpr int32 FarSurfaceInterval = 4;

	/** Steht das Auto so lange so still, legt die Physik es schlafen. Dann kostet es nichts. */
	constexpr float SleepAfterSec = 1.0f;
	constexpr double StillCmPerSec = 2.0;
	constexpr double StillRadPerSec = 0.02;

	/** Kleinere Eingaben wecken ein stehendes Auto nicht. */
	constexpr double WakeThrottle = 0.02;
	constexpr double WakeSteer = 0.005;

	/** Kürzere Stücke Reifenspur lohnen nicht. Bei längeren ist das Auto gesprungen, z. B. nach dem Laden. */
	constexpr double MinTrackCm = 5.0;
	constexpr double MaxTrackCm = 400.0;

#if ENABLE_DRAW_DEBUG
	TAutoConsoleVariable<int32> CVarDebug(
		TEXT("sl.Vehicle.Debug"), 0,
		TEXT("1 zeichnet Radlast, Reifenkraft und Rutschen je Rad"),
		ECVF_Cheat);

	/** So lang ist der Pfeil für eine Last von 1000 N. */
	constexpr double DebugCmPerKn = 15.0;
#endif

	float CleanInput(float Value, float Min)
	{
		return FMath::IsFinite(Value) ? FMath::Clamp(Value, Min, 1.0f) : 0.0f;
	}
}

USLVehicleMovement::USLVehicleMovement(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, Exchange(MakeShared<FSLVehicleExchange>())
{
	// Einzelspieler, es gibt nichts abzugleichen.
	SetIsReplicatedByDefault(false);

	// Motor, Federung und Reibung des Plugins bleiben aus, FSLVehicleDynamics rechnet sie.
	bMechanicalSimEnabled = false;
	bSuspensionEnabled = false;
	bWheelFrictionEnabled = false;

	// Reihenfolge wie in FSLVehicleSpec: vorn links, vorn rechts, hinten links, hinten rechts
	AddWheel(USLWheelFront::StaticClass(), TEXT("Wheel_FL"));
	AddWheel(USLWheelFront::StaticClass(), TEXT("Wheel_FR"));
	AddWheel(USLWheelRear::StaticClass(), TEXT("Wheel_RL"));
	AddWheel(USLWheelRear::StaticClass(), TEXT("Wheel_RR"));
}

void USLVehicleMovement::AddWheel(const TSubclassOf<UChaosVehicleWheel>& Class, const FName& Bone)
{
	FChaosWheelSetup& Setup = WheelSetups.AddDefaulted_GetRef();
	Setup.WheelClass = Class;
	Setup.BoneName = Bone;
}

void USLVehicleMovement::ApplyPhys(const USLVehiclePhys& NewPhys)
{
	Phys = &NewPhys;
	Spec = FSLVehicleSpec::Make(NewPhys);
	bAbs = NewPhys.bAbs;
	bTractionControl = NewPhys.bTractionControl;
	if (!ensureMsgf(Spec.Wheels.Num() == WheelSetups.Num(), TEXT("Zahl der Raeder in Kennwerten und Fahrphysik ist verschieden")))
	{
		return;
	}
	for (int32 Index = 0; Index < WheelSetups.Num(); ++Index)
	{
		WheelSetups[Index].AdditionalOffset = (Spec.MassCenterM + Spec.Wheels[Index].MountM) * SLVehicleUnits::CmPerM;
	}
	Surfaces.SetNum(Spec.Wheels.Num());
	SurfaceMaterials.SetNum(Spec.Wheels.Num());
	TrackEnds.SetNum(Spec.Wheels.Num());
	RolledCm.SetNumZeroed(Spec.Wheels.Num());
	Mass = static_cast<float>(Spec.MassKg);

	if (IsPhysicsStateCreated())
	{
		RecreatePhysicsState();
	}
}

TUniquePtr<Chaos::FSimpleWheeledVehicle> USLVehicleMovement::CreatePhysicsVehicle()
{
	if (Phys == nullptr)
	{
		ApplyPhys(*GetDefault<USLVehiclePhys>());
	}
	SendOrders(Exchange->GetReadout());

	// Kein Super: Die Radklasse des Plugins würde hier ihre eigene Simulation anlegen.
	VehicleSimulationPT = MakeUnique<FSLVehicleSimulation>(Spec, Exchange, GetOwner());
	return UChaosVehicleMovementComponent::CreatePhysicsVehicle();
}

void USLVehicleMovement::SetupVehicleMass()
{
	// Kein Super: Das Plugin schätzt die Trägheit aus der Form, hier gelten die Werte aus USLVehiclePhys.
	FBodyInstance* const Body = GetBodyInstance();
	if (Body == nullptr)
	{
		return;
	}
	// Die Engine rechnet die Masse neu, z. B. wenn etwas angeschweißt wird. Danach gelten wieder unsere Werte.
	Body->OnRecalculatedMassProperties().RemoveAll(this);
	Body->OnRecalculatedMassProperties().AddUObject(this, &USLVehicleMovement::SetMassProperties);
	SetMassProperties(Body);
}

void USLVehicleMovement::SetMassProperties(FBodyInstance* Body)
{
	if (Body == nullptr || !FPhysicsInterface::IsValid(Body->GetPhysicsActor()) || !FPhysicsInterface::IsRigidBody(Body->GetPhysicsActor()))
	{
		return;
	}
	FPhysicsCommand::ExecuteWrite(Body->GetPhysicsActor(), [this](const FPhysicsActorHandle& Actor)
	{
		FPhysicsInterface::SetComLocalPose_AssumesLocked(Actor, FTransform(Spec.MassCenterM * SLVehicleUnits::CmPerM));
		FPhysicsInterface::SetMassSpaceInertiaTensor_AssumesLocked(Actor, Spec.InertiaKgM2 * SLVehicleUnits::ChaosPerNm);
		FPhysicsInterface::SetMass_AssumesLocked(Actor, static_cast<float>(Spec.MassKg));
	});
}

void USLVehicleMovement::FixupSkeletalMesh()
{
	// Kein Super: Es würde Federungen des Plugins an die Räder hängen.
}

void USLVehicleMovement::BeginPlay()
{
	Super::BeginPlay();
	WindMs = USLServices::Find<ISLWeather>(this)->GetWeather().WindMs;
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		WeatherHandle = Bus->Subscribe(SLTags::Event_Weather_Changed, FSLEventDelegate::CreateUObject(this, &USLVehicleMovement::HandleWeather));
	}
}

void USLVehicleMovement::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		Bus->Unsubscribe(WeatherHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void USLVehicleMovement::HandleWeather(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	if (const FSLWeatherState* const Weather = Payload.GetPtr<FSLWeatherState>())
	{
		WindMs = Weather->WindMs;
	}
}

void USLVehicleMovement::SetInput(FSLVehicleInput Input)
{
	Wish.Throttle = CleanInput(Input.Throttle, -1.0f);
	Wish.Brake = CleanInput(Input.Brake, 0.0f);
	Wish.Steer = CleanInput(Input.Steer, -1.0f);
	Wish.Handbrake = CleanInput(Input.Handbrake, 0.0f);
}

void USLVehicleMovement::SetEngineOn(bool bOn)
{
	if (bEngineOn == bOn)
	{
		return;
	}
	bEngineOn = bOn;
	// Ein schlafendes Auto liest keine Aufträge, seine Drehzahl bliebe sonst stehen.
	StillSec = 0.0f;
	if (FBodyInstance* const Body = GetBodyInstance(); Body != nullptr && !Body->IsInstanceAwake())
	{
		Body->WakeInstance();
	}
}

FSLVehicleState USLVehicleMovement::GetState() const
{
	const FBodyInstance* const Body = GetBodyInstance();
	const FSLVehicleReadout Readout = Exchange->GetReadout();
	FSLVehicleState State;
	State.SpeedKmh = Body != nullptr ? static_cast<float>(Body->GetUnrealWorldVelocity().Size() * SLVehicleUnits::KmhPerCmPerSec) : 0.0f;
	State.EngineRpm = static_cast<float>(Readout.EngineRpm);
	State.Gear = Readout.Gear;

	State.Fuel01 = Fuel01;
	// Kein Schaden, bis Modul 048 ihn rechnet.
	State.Damage01 = 0.0f;
	return State;
}

FVector USLVehicleMovement::GetVelocityBeforeStep(const FVector& WorldPoint) const
{
	const FVector MassCenter = VehicleState.VehicleWorldTransform.TransformPositionNoScale(Spec.MassCenterM * SLVehicleUnits::CmPerM);
	return VehicleState.VehicleWorldVelocity + (VehicleState.VehicleWorldAngularVelocity ^ (WorldPoint - MassCenter));
}

void USLVehicleMovement::ResetMotion(const FVector& Velocity, const FVector& AngularVelocity)
{
	++ResetCount;
	ResetForwardMs = UpdatedPrimitive != nullptr ? (Velocity | UpdatedPrimitive->GetForwardVector()) / SLVehicleUnits::CmPerM : 0.0;
	StillSec = 0.0f;
	Wish = FSLVehicleInput();
	if (UpdatedPrimitive != nullptr)
	{
		UpdatedPrimitive->SetPhysicsLinearVelocity(Velocity);
		UpdatedPrimitive->SetPhysicsAngularVelocityInRadians(AngularVelocity);
		UpdatedPrimitive->WakeAllRigidBodies();
	}
	SendOrders(Exchange->GetReadout());
}

bool USLVehicleMovement::IsAwake() const
{
	const FBodyInstance* const Body = GetBodyInstance();
	return Body != nullptr && Body->IsInstanceAwake();
}

float USLVehicleMovement::GetSuspensionOffset(int WheelIndex)
{
	// Kein Super: Das Plugin rechnet mit den Federwegen aus USLWheelFront und USLWheelRear.
	const FSLVehicleReadout Readout = Exchange->GetReadout();
	return Readout.Wheels.IsValidIndex(WheelIndex) ? static_cast<float>(Readout.Wheels[WheelIndex].Motion.TravelM * SLVehicleUnits::CmPerM) : 0.0f;
}

void USLVehicleMovement::UpdateState(float DeltaTime)
{
	SL_TIMING_SCOPE(SLVehicle, Update, Physics);

	// Kein Super: Das Plugin würde Eingaben vom Controller holen, glätten und an einen Server schicken.
	VehicleState.CaptureState(GetBodyInstance(), GetGravityZ(), DeltaTime);

	const FSLVehicleReadout Readout = Exchange->GetReadout();
	bFar = IsFar();
	UpdateSleep(Readout, DeltaTime);
	if (IsAwake())
	{
		UpdateSurfaces(Readout);
		LeaveTracks(Readout);
		StirGround(Readout);
		SendOrders(Readout);
	}
	DrawWheels(Readout);
}

void USLVehicleMovement::ProcessSleeping(const FControlInputs& ControlInputs)
{
	// Kein Super: Das Plugin kann nur Skeletal Meshes schlafen legen. Siehe UpdateSleep.
}

bool USLVehicleMovement::IsFar() const
{
	const APlayerController* const Player = GetWorld()->GetFirstPlayerController();
	const APlayerCameraManager* const Camera = Player != nullptr ? Player->PlayerCameraManager : nullptr;
	const double DetailCm = Phys->FullDetailM * SLVehicleUnits::CmPerM;
	return Camera != nullptr && FVector::DistSquared(Camera->GetCameraLocation(), VehicleState.VehicleWorldTransform.GetLocation()) > FMath::Square(DetailCm);
}

void USLVehicleMovement::UpdateSurfaces(const FSLVehicleReadout& Readout)
{
	const int32 WheelCount = Surfaces.Num();
	SurfaceTurn = (SurfaceTurn + 1) % (WheelCount * (bFar ? FarSurfaceInterval : 1));

	const ISLSurfaceQuery* const Query = USLServices::Find<ISLSurfaceQuery>(this);
	for (int32 Index = 0; Index < WheelCount; ++Index)
	{
		const FSLWheelReadout& Wheel = Readout.Wheels[Index];
		if (Wheel.Motion.bGrounded && (Index == SurfaceTurn || Wheel.Material != SurfaceMaterials[Index]))
		{
			Surfaces[Index] = Query->QuerySurface(Wheel.ContactCm);
			SurfaceMaterials[Index] = Wheel.Material;
		}
	}
}

void USLVehicleMovement::LeaveTracks(const FSLVehicleReadout& Readout)
{
	// Weit weg sieht niemand eine Spur.
	ISLGroundTracks* const Tracks = bFar ? nullptr : USLServices::Find<ISLGroundTracks>(this);
	for (int32 Index = 0; Index < TrackEnds.Num(); ++Index)
	{
		const FSLWheelReadout& Wheel = Readout.Wheels[Index];
		TOptional<FVector>& End = TrackEnds[Index];
		if (Tracks == nullptr || !Wheel.Motion.bGrounded)
		{
			End.Reset();
			continue;
		}
		const double WayCm = End.IsSet() ? FVector::Dist(*End, Wheel.ContactCm) : 0.0;
		if (End.IsSet() && WayCm < MinTrackCm)
		{
			continue;
		}
		if (End.IsSet() && WayCm < MaxTrackCm)
		{
			FSLTireTrack Track;
			Track.From = *End;
			Track.To = Wheel.ContactCm;
			Track.WidthCm = Phys->WheelWidthCm;
			Track.SinkCm = Surfaces[Index].GetTireSinkCm(static_cast<float>(Wheel.Motion.LoadN), Phys->WheelWidthCm, Phys->WheelRadiusCm);
			Track.Slip01 = static_cast<float>(FMath::Clamp(Wheel.Motion.SlipShare - 1.0, 0.0, 1.0));
			Track.RolledCm = RolledCm[Index];
			Track.Owner = GetOwner();
			Track.Wheel = Index;
			Tracks->AddTire(Track, Surfaces[Index]);
		}
		RolledCm[Index] += WayCm;
		End = Wheel.ContactCm;
	}
}

void USLVehicleMovement::StirGround(const FSLVehicleReadout& Readout)
{
	if (bFar)
	{
		return;
	}
	ISLEffects* const Effects = USLServices::Find<ISLEffects>(this);
	const FVector MoveMs = GetOwner()->GetVelocity() / SLVehicleUnits::CmPerM;
	for (int32 Index = 0; Index < Surfaces.Num(); ++Index)
	{
		const FSLWheelReadout& Wheel = Readout.Wheels[Index];
		if (!Wheel.Motion.bGrounded)
		{
			continue;
		}
		const double RollMs = Wheel.Motion.SpinRadS * Phys->WheelRadiusCm / SLVehicleUnits::CmPerM;
		const double RubMs = FVector2D(Wheel.Motion.GroundMs.X - RollMs, Wheel.Motion.GroundMs.Y).Size();
		// Bezogen auf das Schnellere von Rad und Straße. So ist ein blockiertes Rad ebenso 100 % wie eins, das im Stand durchdreht.
		const double FastMs = FMath::Max3(Wheel.Motion.GroundMs.Size(), FMath::Abs(RollMs), RubMs);
		FSLTireMotion Motion;
		Motion.Place = Wheel.ContactCm;
		Motion.Normal = Wheel.Normal;
		Motion.MoveMs = MoveMs;
		Motion.RubMs = static_cast<float>(RubMs);
		Motion.SlipPct = static_cast<float>(100.0 * RubMs / FMath::Max(FastMs, UE_DOUBLE_SMALL_NUMBER));
		Motion.Owner = GetOwner();
		Motion.Wheel = Index;
		Effects->AddTireMotion(Motion, Surfaces[Index]);
	}
}

void USLVehicleMovement::UpdateSleep(const FSLVehicleReadout& Readout, float DeltaTime)
{
	FBodyInstance* const Body = GetBodyInstance();
	if (Body == nullptr)
	{
		return;
	}
	if (FMath::Abs(Wish.Throttle) > WakeThrottle || FMath::Abs(Wish.Steer - Readout.Steer) > WakeSteer)
	{
		StillSec = 0.0f;
		if (!Body->IsInstanceAwake())
		{
			Body->WakeInstance();
		}
		return;
	}
	const bool bStill = VehicleState.VehicleWorldVelocity.SizeSquared() < FMath::Square(StillCmPerSec)
		&& VehicleState.VehicleWorldAngularVelocity.SizeSquared() < FMath::Square(StillRadPerSec);
	StillSec = bStill ? StillSec + DeltaTime : 0.0f;
	if (StillSec >= SleepAfterSec && Body->IsInstanceAwake())
	{
		// Ohne Körper im Wachzustand ruht auch FSLVehicleSimulation, das Auto fällt also nicht durch.
		Body->PutInstanceToSleep();
	}
}

void USLVehicleMovement::DrawWheels(const FSLVehicleReadout& Readout) const
{
#if ENABLE_DRAW_DEBUG
	if (CVarDebug.GetValueOnGameThread() == 0)
	{
		return;
	}
	const FQuat Rotation = VehicleState.VehicleWorldTransform.GetRotation();
	for (const FSLWheelReadout& Wheel : Readout.Wheels)
	{
		if (!Wheel.Motion.bGrounded)
		{
			continue;
		}
		const FVector Heading = Rotation.RotateVector(FVector(FMath::Cos(Wheel.Motion.SteerRad), FMath::Sin(Wheel.Motion.SteerRad), 0.0));
		const FVector Force = Heading * Wheel.Motion.ForceN.X + (Wheel.Normal ^ Heading) * Wheel.Motion.ForceN.Y;
		const FColor Color = Wheel.Motion.SlipShare > 1.0 ? FColor::Red : FColor::Green;
		DrawDebugLine(GetWorld(), Wheel.ContactCm, Wheel.ContactCm + Wheel.Normal * (Wheel.Motion.LoadN / 1000.0 * DebugCmPerKn), FColor::Blue, false, -1.0f, 0, 2.0f);
		DrawDebugLine(GetWorld(), Wheel.ContactCm, Wheel.ContactCm + Force / 1000.0 * DebugCmPerKn, Color, false, -1.0f, 0, 2.0f);
	}
#endif
}

void USLVehicleMovement::SendOrders(const FSLVehicleReadout& Readout)
{
	const float SpeedKmh = static_cast<float>(VehicleState.VehicleWorldVelocity.Size() * SLVehicleUnits::KmhPerCmPerSec);
	FSLVehicleOrders Orders;
	Orders.Controls.Throttle = Wish.Throttle;
	Orders.Controls.Brake01 = Wish.Brake;
	Orders.Controls.Steer = Wish.Steer;
	Orders.Controls.Handbrake01 = Wish.Handbrake;
	Orders.Controls.bAbs = bAbs;
	Orders.Controls.bTractionControl = bTractionControl;
	Orders.Controls.bEngineOn = bEngineOn;
	Orders.Controls.WindMs = WindMs;
	Orders.Condition = Condition;
	for (int32 Index = 0; Index < Surfaces.Num(); ++Index)
	{
		const FSLSurfaceState& Surface = Surfaces[Index];
		const float LoadN = Readout.Wheels.IsValidIndex(Index) ? static_cast<float>(Readout.Wheels[Index].Motion.LoadN) : 0.0f;
		Orders.Surfaces.Add({ Surface.GetFriction(SpeedKmh), Surface.GetTireResistance(LoadN, Phys->WheelWidthCm, Phys->WheelRadiusCm) });
	}
	Orders.SubstepCount = bFar ? FarSubsteps : NearSubsteps;
	Orders.TraceInterval = bFar ? FarTraceInterval : 1;
	Orders.ResetCount = ResetCount;
	Orders.ResetForwardMs = ResetForwardMs;
	Exchange->SetOrders(Orders);
}
