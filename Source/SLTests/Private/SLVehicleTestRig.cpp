#include "SLVehicleTestRig.h"

#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "Interfaces/SLVehicleSim.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLCar.h"
#include "SLServices.h"
#include "SLSurfaceSubsystem.h"
#include "SLTestSurface.h"
#include "SLVehicle.h"
#include "SLVehicleMovement.h"
#include "SLVehiclePhys.h"
#include "SLVehicleUnits.h"
#include "UObject/SoftObjectPath.h"

namespace
{
	/** Rand der Fahrbahn neben und hinter dem Start */
	constexpr double RoadMarginM = 100.0;
	constexpr double RoadHalfHeightCm = 50.0;

	/** So lange federt das Auto nach dem Aufstellen aus. */
	constexpr double SettleSec = 1.0;

	/** Kein Messlauf dauert länger. */
	constexpr double MaxRunSec = 180.0;

	/** Schwung über dem Bremstempo, der beim Ausrollen verschwindet. */
	constexpr double CoastKmh = 5.0;

	/** Langsamer gilt als Stand. */
	constexpr double StandKmh = 0.1;
}

FSLVehicleTestRig::FSLVehicleTestRig(double FramesPerSec)
	: FrameSec(1.0 / FramesPerSec)
{
	GetWorld().InitializeActorsForPlay(FURL());

	// Im Spiel meldet sich die Abfrage des Untergrunds beim Start der Karte an.
	if (USLSurfaceSubsystem* const Surfaces = GetWorld().GetSubsystem<USLSurfaceSubsystem>())
	{
		Surfaces->OnWorldBeginPlay(GetWorld());
	}
}

AActor* FSLVehicleTestRig::AddBlock(const FVector& CenterCm, const FRotator& Rotation, const FVector& HalfSizeCm) const
{
	const TCHAR* const AsphaltPackage = TEXT("/Game/SL/World/009_Terrain/PM_Asphalt");
	AActor* const Actor = GetWorld().SpawnActor<AActor>();
	UBoxComponent* const Box = NewObject<UBoxComponent>(Actor);
	Box->SetBoxExtent(HalfSizeCm);
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	if (FPackageName::DoesPackageExist(AsphaltPackage))
	{
		Box->SetPhysMaterialOverride(LoadObject<UPhysicalMaterial>(nullptr, TEXT("/Game/SL/World/009_Terrain/PM_Asphalt.PM_Asphalt")));
	}
	Box->SetWorldLocation(CenterCm);
	Box->SetWorldRotation(Rotation);
	Actor->SetRootComponent(Box);
	Box->RegisterComponent();
	return Actor;
}

void FSLVehicleTestRig::AddRoad(double LengthM, double SlopePct) const
{
	const FRotator Rotation(FMath::RadiansToDegrees(FMath::Atan(SlopePct / 100.0)), 0.0, 0.0);
	const FVector HalfSize = FVector((LengthM + RoadMarginM) / 2.0, RoadMarginM, 0.0) * SLVehicleUnits::CmPerM + FVector(0.0, 0.0, RoadHalfHeightCm);
	const FVector Center = FVector((LengthM - RoadMarginM) / 2.0 * SLVehicleUnits::CmPerM, 0.0, -RoadHalfHeightCm);
	AddBlock(Rotation.RotateVector(Center), Rotation, HalfSize);
}

AActor* FSLVehicleTestRig::AddWall(double DistanceM) const
{
	const FVector HalfSize(100.0, 1000.0, 300.0);
	return AddBlock(FVector(DistanceM * SLVehicleUnits::CmPerM + HalfSize.X, 0.0, HalfSize.Z), FRotator::ZeroRotator, HalfSize);
}

void FSLVehicleTestRig::SetSurface(const FSLSurfaceState& Surface)
{
	TestSurface.Reset(NewObject<USLTestSurface>());
	TestSurface->State = Surface;

	USLServices* const Services = USLServices::Get(&GetWorld());
	Services->Unregister<ISLSurfaceQuery>(GetWorld().GetSubsystem<USLSurfaceSubsystem>());
	Services->Register<ISLSurfaceQuery>(TestSurface.Get());
}

ASLVehicle* FSLVehicleTestRig::SpawnVehicle(FAutomationTestBase& Test, const FVector& RoadM, const FRotator& Rotation)
{
	const FVector RoadCm = RoadM * SLVehicleUnits::CmPerM;
	ASLVehicle* const Vehicle = GetWorld().SpawnActor<ASLVehicle>(RoadCm, Rotation);
	if (!Test.TestNotNull(TEXT("Auto"), Vehicle))
	{
		return nullptr;
	}
	if (Vehicle->GetPhys()->HasAnyFlags(RF_ClassDefaultObject))
	{
		Test.AddError(TEXT("DA_VehiclePhys_Limousine fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return nullptr;
	}
	return Settle(Test, *Vehicle, RoadCm, Rotation) ? Vehicle : nullptr;
}

ASLCar* FSLVehicleTestRig::SpawnCar(FAutomationTestBase& Test, const FString& Name, const FVector& RoadM)
{
	const FString PackageName = TEXT("/Game/SL/Vehicle/042_Autos/BP_Car_") + Name;
	const FSoftClassPath Path(PackageName + TEXT(".BP_Car_") + Name + TEXT("_C"));
	UClass* const Class = FPackageName::DoesPackageExist(PackageName) ? Path.TryLoadClass<ASLCar>() : nullptr;
	if (Class == nullptr)
	{
		Test.AddError(FString::Printf(TEXT("BP_Car_%s fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"), *Name));
		return nullptr;
	}
	const FVector RoadCm = RoadM * SLVehicleUnits::CmPerM;
	ASLCar* const Car = GetWorld().SpawnActor<ASLCar>(Class, RoadCm, FRotator::ZeroRotator);
	if (!Test.TestNotNull(TEXT("Auto"), Car))
	{
		return nullptr;
	}
	return Settle(Test, *Car, RoadCm, FRotator::ZeroRotator) ? Car : nullptr;
}

bool FSLVehicleTestRig::Settle(FAutomationTestBase& Test, ASLVehicle& Vehicle, const FVector& RoadCm, const FRotator& Rotation)
{
	Vehicle.DispatchBeginPlay();
	Vehicle.PlaceAt(RoadCm, Rotation);
	Run(SettleSec);

	int32 GroundedCount = 0;
	for (const FSLWheelReadout& Wheel : Vehicle.GetWheeledMovement()->GetReadout().Wheels)
	{
		GroundedCount += Wheel.Motion.bGrounded ? 1 : 0;
	}
	return Test.TestEqual(TEXT("Raeder am Boden"), GroundedCount, 4);
}

void FSLVehicleTestRig::Tick()
{
	// Die Engine erkennt an GFrameCounter, was in diesem Bild schon an der Reihe war.
	GetWorld().Tick(LEVELTICK_All, static_cast<float>(FrameSec));
	++GFrameCounter;
}

void FSLVehicleTestRig::Run(double Seconds)
{
	for (int32 Frame = FMath::RoundToInt32(Seconds / FrameSec); Frame > 0; --Frame)
	{
		Tick();
	}
}

double FSLVehicleTestRig::MeasureFrameMs(double Seconds)
{
	const int32 FrameCount = FMath::RoundToInt32(Seconds / FrameSec);
	const double StartSec = FPlatformTime::Seconds();
	Run(Seconds);
	return (FPlatformTime::Seconds() - StartSec) * 1000.0 / FrameCount;
}

double FSLVehicleTestRig::GetSpeedKmh(const ASLVehicle& Vehicle)
{
	return (Vehicle.GetVelocity() | Vehicle.GetActorForwardVector()) * SLVehicleUnits::KmhPerCmPerSec;
}

void FSLVehicleTestRig::Drive(const ASLVehicle& Vehicle, double Throttle, double Brake01, double Steer, double Handbrake01)
{
	FSLVehicleInput Input;
	Input.Throttle = static_cast<float>(Throttle);
	Input.Brake = static_cast<float>(Brake01);
	Input.Steer = static_cast<float>(Steer);
	Input.Handbrake = static_cast<float>(Handbrake01);
	Vehicle.GetSim()->SetInput(Input);
}

double FSLVehicleTestRig::MeasureAccelSec(ASLVehicle& Vehicle, double ToKmh)
{
	Drive(Vehicle, 1.0);
	double LastKmh = GetSpeedKmh(Vehicle);
	for (double Time = 0.0; Time < MaxRunSec; Time += FrameSec)
	{
		Tick();
		const double Kmh = GetSpeedKmh(Vehicle);
		if (Kmh >= ToKmh)
		{
			// Der genaue Zeitpunkt liegt zwischen zwei Bildern.
			return Time + FrameSec * (ToKmh - LastKmh) / (Kmh - LastKmh);
		}
		LastKmh = Kmh;
	}
	return TNumericLimits<double>::Max();
}

double FSLVehicleTestRig::MeasureTopSpeedKmh(ASLVehicle& Vehicle, double Seconds)
{
	Drive(Vehicle, 1.0);
	Run(Seconds);
	return GetSpeedKmh(Vehicle);
}

FSLVehicleTestRig::FBraking FSLVehicleTestRig::MeasureBraking(ASLVehicle& Vehicle, double FromKmh)
{
	double TimeLeft = MaxRunSec;
	MeasureAccelSec(Vehicle, FromKmh + CoastKmh);
	Drive(Vehicle, 0.0);
	for (; GetSpeedKmh(Vehicle) > FromKmh && TimeLeft > 0.0; TimeLeft -= FrameSec)
	{
		Tick();
	}

	const FVector Start = Vehicle.GetActorLocation();
	const double StartKmh = GetSpeedKmh(Vehicle);
	FBraking Result;
	Drive(Vehicle, 0.0, 1.0);
	for (; GetSpeedKmh(Vehicle) > StandKmh && TimeLeft > 0.0; TimeLeft -= FrameSec)
	{
		Tick();
		Result.PitchDeg = FMath::Max(Result.PitchDeg, -Vehicle.GetActorRotation().Pitch);
	}

	// Das Tempo beim Bremsbeginn trifft FromKmh nicht genau. Der Bremsweg wächst mit dem Quadrat des Tempos.
	Result.DistanceM = FVector::Dist(Start, Vehicle.GetActorLocation()) / SLVehicleUnits::CmPerM * FMath::Square(FromKmh / StartKmh);
	return Result;
}

FSLVehicleTestRig::FCornering FSLVehicleTestRig::MeasureCornering(ASLVehicle& Vehicle, double RadiusM)
{
	constexpr double StartMs = 12.0;
	constexpr double GainMs2 = 0.15;
	constexpr double RollAtG = 0.8;
	constexpr double LaneHalfWidthM = 1.0;
	constexpr double LostM = 6.0;

	// Der Fahrer lenkt nach Abstand vom Kreis, dessen Änderung und dessen Summe.
	constexpr double SteerPerM = 0.06;
	constexpr double DampingSec = 0.8;
	constexpr double SteerPerSum = 0.05;
	constexpr double SumPerSec = 0.24;
	constexpr double ThrottlePerMs = 0.8;
	constexpr double RollingThrottle = 0.1;

	MeasureAccelSec(Vehicle, StartMs * SLVehicleUnits::KmhPerMs);

	const FSLVehicleSpec& Spec = Vehicle.GetWheeledMovement()->GetSpec();
	const FVector Center = Vehicle.GetActorLocation() + Vehicle.GetActorRightVector() * (RadiusM * SLVehicleUnits::CmPerM);
	FCornering Result;
	double Sum = 0.0;
	for (double Time = 0.0; Time < MaxRunSec; Time += FrameSec)
	{
		const FVector Offset = (Vehicle.GetActorTransform().TransformPosition(Spec.MassCenterM * SLVehicleUnits::CmPerM) - Center) / SLVehicleUnits::CmPerM;
		const FVector Velocity = Vehicle.GetVelocity() / SLVehicleUnits::CmPerM;
		const double Radius = Offset.Size2D();
		const double Speed = Velocity.Size2D();
		const double Error = Radius - RadiusM;
		if (FMath::Abs(Error) > LostM)
		{
			break;
		}
		const double SideG = FMath::Square(Speed) / Radius / SLVehicleUnits::GravityMs2;
		if (FMath::Abs(Error) < LaneHalfWidthM)
		{
			if (Result.MaxG < RollAtG && SideG >= RollAtG)
			{
				Result.RollDeg = FMath::Abs(Vehicle.GetActorRotation().Roll);
			}
			Result.MaxG = FMath::Max(Result.MaxG, SideG);
		}

		const double Drift = Error + DampingSec * (Velocity | Offset.GetSafeNormal2D());
		Sum = FMath::Clamp(Sum + Drift * SumPerSec * FrameSec, -1.0, 1.0);
		const double SteerRad = FMath::Atan(Spec.WheelbaseM / RadiusM) + SteerPerM * Drift + SteerPerSum * Sum;
		const double Throttle = (StartMs + GainMs2 * Time - Speed) * ThrottlePerMs + RollingThrottle;
		Drive(Vehicle, FMath::Clamp(Throttle, 0.0, 1.0), 0.0, FMath::Clamp(SteerRad / Spec.GetMaxSteerRad(Speed), -1.0, 1.0));
		Tick();
	}
	return Result;
}
