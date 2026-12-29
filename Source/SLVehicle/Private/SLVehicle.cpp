#include "SLVehicle.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Input/SLInputComponent.h"
#include "Input/SLInputTags.h"
#include "InputActionValue.h"
#include "Interfaces/SLCameraDirector.h"
#include "Interfaces/SLNightLights.h"
#include "Interfaces/SLVehicleSim.h"
#include "Misc/PackageName.h"
#include "SLEventBus.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLPlayerController.h"
#include "SLSeatLayout.h"
#include "SLServices.h"
#include "SLTypes.h"
#include "SLVehicleEntryComponent.h"
#include "SLVehicleHull.h"
#include "SLVehicleMovement.h"
#include "SLVehiclePhys.h"
#include "SLVehiclePlaceholder.h"
#include "SLVehicleSeatComponent.h"
#include "SLVehicleUnits.h"

namespace
{
	/** Dauer, mit der die Kamera zum Fahrzeug übergeht. */
	constexpr float CameraBlendSec = 0.6f;

	/** So weit dürfen die Räder im Modell von den Kennwerten abweichen, bevor es auffällt. */
	constexpr double MaxWheelOffsetCm = 3.0;

	/** Beim Hinstellen bleibt so viel Luft unter den Rädern, dass keines im Boden steckt. */
	constexpr double PlaceGapCm = 2.0;

	/** Wagenkasten bis zur Fensterlinie und schmalerer Dachaufbau darüber, in cm. */
	TArray<FBox> MakeHullBoxes(const USLVehiclePhys& Phys)
	{
		constexpr double BeltLineShare = 0.62;
		constexpr double RoofFrontShare = 0.16;
		constexpr double RoofBackShare = 0.36;
		constexpr double RoofWidthShare = 0.8;
		const FVector Size = FVector(Phys.LengthM, Phys.WidthM, Phys.HeightM) * SLVehicleUnits::CmPerM;
		const double ClearanceCm = Phys.ClearanceM * SLVehicleUnits::CmPerM;
		const double BeltCm = Size.Z * BeltLineShare;
		return {
			FBox(FVector(-Size.X / 2.0, -Size.Y / 2.0, ClearanceCm), FVector(Size.X / 2.0, Size.Y / 2.0, BeltCm)),
			FBox(FVector(-Size.X * RoofBackShare, -Size.Y / 2.0 * RoofWidthShare, BeltCm), FVector(Size.X * RoofFrontShare, Size.Y / 2.0 * RoofWidthShare, Size.Z)),
		};
	}
}

const FName ASLVehicle::MovementName(TEXT("Movement"));

ASLVehicle::ASLVehicle(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;

	Hull = CreateDefaultSubobject<USLVehicleHull>(TEXT("Hull"));
	SetRootComponent(Hull);

	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Hull);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);

	Placeholder = CreateDefaultSubobject<USLVehiclePlaceholder>(TEXT("Placeholder"));
	Placeholder->SetupAttachment(Hull);

	Seats = CreateDefaultSubobject<USLVehicleSeatComponent>(TEXT("Seats"));
	Movement = CreateOptionalDefaultSubobject<USLVehicleMovement>(MovementName);
}

void ASLVehicle::PostActorCreated()
{
	Super::PostActorCreated();
	SaveGuid = FGuid::NewGuid();
}

#if WITH_EDITOR
void ASLVehicle::PostEditImport()
{
	Super::PostEditImport();
	SaveGuid = FGuid::NewGuid();
}
#endif

void ASLVehicle::PreRegisterAllComponents()
{
	if (SeatLayout == nullptr)
	{
		LoadSeats();
	}
	// Der Körper braucht seine Form, bevor die Engine ihn in der Physik anlegt.
	if (Movement != nullptr && Phys == nullptr)
	{
		LoadPhys();
	}
	Super::PreRegisterAllComponents();
}

const USLVehiclePhys* ASLVehicle::FindPhys()
{
	// Synchron ist hier richtig: winziges Asset, ohne Kennwerte gibt es kein Fahrzeug.
	const bool bExists = !PhysAsset.IsNull() && FPackageName::DoesPackageExist(PhysAsset.GetLongPackageName());
	return bExists ? PhysAsset.LoadSynchronous() : nullptr;
}

const USLSeatLayout* ASLVehicle::FindSeatLayout()
{
	// Synchron wie die Fahrwerte: winziges Asset, die Türen gehören von Anfang an zum Auto.
	const bool bExists = !SeatLayoutAsset.IsNull() && FPackageName::DoesPackageExist(SeatLayoutAsset.GetLongPackageName());
	return bExists ? SeatLayoutAsset.LoadSynchronous() : nullptr;
}

void ASLVehicle::LoadPhys()
{
	const USLVehiclePhys* Loaded = FindPhys();
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLVehicle, Warning, TEXT("DA_VehiclePhys fehlt (%s), das Fahrzeug faehrt mit Standardwerten. Tools/CreateAssets.ps1 legt es an"), *PhysAsset.ToString());
		Loaded = GetDefault<USLVehiclePhys>();
	}
	ApplyPhys(*Loaded);
}

void ASLVehicle::LoadSeats()
{
	const USLSeatLayout* Loaded = FindSeatLayout();
	if (Loaded == nullptr || Loaded->GetDoorsFor(USLSeatLayout::DriverSeat).IsEmpty())
	{
		UE_LOG(LogSLVehicle, Warning, TEXT("DA_SeatLayout fehlt oder hat keine Tuer (%s), es gelten Standardwerte. Tools/CreateAssets.ps1 legt es an"), *SeatLayoutAsset.ToString());
		Loaded = GetDefault<USLSeatLayout>();
	}
	SeatLayout = Loaded;
	Seats->Setup(*SeatLayout, Mesh);
}

void ASLVehicle::ApplyPhys(const USLVehiclePhys& NewPhys)
{
	if (!ensureMsgf(Movement != nullptr, TEXT("%s hat keine Raeder"), *GetName()))
	{
		return;
	}
	Phys = &NewPhys;

	// Erst der Körper, denn die Fahrphysik gibt ihm danach Masse und Schwerpunkt.
	Hull->SetShape(MakeHullBoxes(NewPhys), NewPhys.BodyFrictionFactor);
	Movement->ApplyPhys(NewPhys);
	if (Placeholder->IsShown())
	{
		Placeholder->Show(*Hull, *Movement, *Seats, Phys->WheelWidthCm);
	}
}

void ASLVehicle::BeginPlay()
{
	Super::BeginPlay();
	if (!SaveGuid.IsValid())
	{
		SaveGuid = FGuid::NewGuid();
	}
	if (Mesh->GetSkeletalMeshAsset() != nullptr)
	{
		CheckMesh();
		return;
	}
	UE_LOG(LogSLVehicle, Warning, TEXT("%s hat noch kein Skeletal Mesh, bis dahin faehrt ein Platzhalter"), *GetClass()->GetName());
	if (Movement != nullptr)
	{
		Placeholder->Show(*Hull, *Movement, *Seats, Phys->WheelWidthCm);
	}
}

void ASLVehicle::CheckMesh() const
{
	if (Movement == nullptr)
	{
		return;
	}
	const FSLVehicleSpec& Spec = Movement->GetSpec();
	for (int32 Index = 0; Index < Spec.Wheels.Num(); ++Index)
	{
		const FName Bone = Movement->WheelSetups[Index].BoneName;
		if (Mesh->GetBoneIndex(Bone) == INDEX_NONE)
		{
			UE_LOG(LogSLVehicle, Warning, TEXT("%s: Knochen %s fehlt im Skeletal Mesh, dieses Rad steht still"), *GetClass()->GetName(), *Bone.ToString());
			continue;
		}
		const FVector Wanted = (Spec.MassCenterM + Spec.Wheels[Index].MountM) * SLVehicleUnits::CmPerM;
		const FVector Actual = GetActorTransform().InverseTransformPosition(Mesh->GetBoneLocation(Bone));
		if (FVector::Dist(Wanted, Actual) > MaxWheelOffsetCm)
		{
			UE_LOG(LogSLVehicle, Warning, TEXT("%s: %s liegt bei %s, laut DA_VehiclePhys bei %s"), *GetClass()->GetName(), *Bone.ToString(), *Actual.ToCompactString(), *Wanted.ToCompactString());
		}
	}
}

bool ASLVehicle::CanInteract(AActor* Actor) const
{
	const ACharacter* const Character = Cast<ACharacter>(Actor);
	return Character != nullptr && USLVehicleEntryComponent::CanEnter(*this, *Character);
}

void ASLVehicle::BeginInteract(AActor* Actor)
{
	if (ACharacter* const Character = Cast<ACharacter>(Actor))
	{
		USLVehicleEntryComponent::FindOrAdd(*Character).Enter(*this);
	}
}

FText ASLVehicle::GetPrompt() const
{
	return Seats->IsLocked() ? NSLOCTEXT("SLVehicle", "ForceOpen", "Auto aufbrechen") : NSLOCTEXT("SLVehicle", "Enter", "Einsteigen");
}

ISLVehicleSim* ASLVehicle::GetSim() const
{
	return Movement != nullptr ? static_cast<ISLVehicleSim*>(Movement) : Cast<ISLVehicleSim>(FindComponentByInterface(USLVehicleSim::StaticClass()));
}

void ASLVehicle::PlaceAt(const FVector& RoadLocation, const FRotator& Rotation)
{
	SetActorLocationAndRotation(RoadLocation + FVector(0.0, 0.0, PlaceGapCm), Rotation, /*bSweep*/ false, nullptr, ETeleportType::ResetPhysics);
	if (Movement != nullptr)
	{
		Movement->ResetMotion();
	}
}

void ASLVehicle::Restore(const FTransform& Transform, const FVector& Velocity, const FVector& AngularVelocity)
{
	SetActorLocationAndRotation(Transform.GetLocation(), Transform.GetRotation(), /*bSweep*/ false, nullptr, ETeleportType::ResetPhysics);
	if (Movement != nullptr)
	{
		Movement->ResetMotion(Velocity, AngularVelocity);
	}
}

ASLPlayerController* ASLVehicle::GetLocalPlayer() const
{
	ASLPlayerController* const Player = Cast<ASLPlayerController>(GetController());
	return Player != nullptr && Player->IsLocalController() ? Player : nullptr;
}

void ASLVehicle::PawnClientRestart()
{
	Super::PawnClientRestart();
	ASLPlayerController* const Player = GetLocalPlayer();
	if (Player == nullptr || bPlayerSettled)
	{
		return;
	}
	bPlayerSettled = true;
	// Löst auch die Handbremse vom letzten Aussteigen.
	ReleaseControls();
	Player->OnInputInterrupted.AddUObject(this, &ASLVehicle::ReleaseControls);
	Player->PushInputContext(ESLInputContext::Vehicle);
	USLServices::Find<ISLCameraDirector>(this)->PushMode(SLTags::Camera_Vehicle, CameraBlendSec);

	// Lichtautomatik wie im echten Auto: Im Dunkeln geht das Abblendlicht an.
	ISLNightLights* const Lights = USLServices::Find<ISLNightLights>(this);
	if (Lights->IsDark() && Lights->GetHeadlights(*this) == ESLHeadlights::Off)
	{
		Lights->SetHeadlights(*this, ESLHeadlights::Low);
	}
}

void ASLVehicle::UnPossessed()
{
	ASLPlayerController* const Player = GetLocalPlayer();
	if (Player != nullptr && bPlayerSettled)
	{
		Player->OnInputInterrupted.RemoveAll(this);
		Player->PopInputContext(ESLInputContext::Vehicle);
		USLServices::Find<ISLCameraDirector>(this)->PopMode(SLTags::Camera_Vehicle);
		USLServices::Find<ISLNightLights>(this)->SetHeadlights(*this, ESLHeadlights::Off);
	}
	bPlayerSettled = false;
	ReleaseControls();
	Super::UnPossessed();
}

void ASLVehicle::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	USLInputComponent* const Input = Cast<USLInputComponent>(PlayerInputComponent);
	if (!ensureMsgf(Input != nullptr, TEXT("USLInputComponent ist nicht aktiv, siehe Config/DefaultInput.ini")))
	{
		return;
	}
	// Completed meldet beim Loslassen den Wert 0.
	for (const ETriggerEvent Event : { ETriggerEvent::Triggered, ETriggerEvent::Completed })
	{
		Input->BindByTag(SLInputTags::Throttle, Event, this, &ASLVehicle::HandleThrottle);
		Input->BindByTag(SLInputTags::Brake, Event, this, &ASLVehicle::HandleBrake);
		Input->BindByTag(SLInputTags::Steer, Event, this, &ASLVehicle::HandleSteer);
		Input->BindByTag(SLInputTags::Handbrake, Event, this, &ASLVehicle::HandleHandbrake);
	}
	Input->BindByTag(SLInputTags::Interact, ETriggerEvent::Started, this, &ASLVehicle::HandleInteract);
	Input->BindByTag(SLInputTags::Headlights, ETriggerEvent::Started, this, &ASLVehicle::HandleHeadlights);
}

void ASLVehicle::HandleThrottle(const FInputActionValue& Value)
{
	Gas01 = Value.Get<float>();
	SendInput();
}

void ASLVehicle::HandleBrake(const FInputActionValue& Value)
{
	Brake01 = Value.Get<float>();
	SendInput();
}

void ASLVehicle::HandleSteer(const FInputActionValue& Value)
{
	Steer = Value.Get<float>();
	SendInput();
}

void ASLVehicle::HandleHandbrake(const FInputActionValue& Value)
{
	Handbrake01 = Value.Get<float>();
	SendInput();
}

void ASLVehicle::HandleInteract()
{
	if (ASLPlayerController* const Player = GetLocalPlayer())
	{
		Player->ConsumeBufferedInput(SLInputTags::Interact);
	}
	const AActor* const Occupant = Seats->GetOccupant(USLSeatLayout::DriverSeat);
	if (USLVehicleEntryComponent* const Entry = Occupant != nullptr ? Occupant->FindComponentByClass<USLVehicleEntryComponent>() : nullptr)
	{
		Entry->Exit();
	}
}

void ASLVehicle::HandleHeadlights()
{
	ISLNightLights* const Lights = USLServices::Find<ISLNightLights>(this);
	switch (Lights->GetHeadlights(*this))
	{
	case ESLHeadlights::Off:
		Lights->SetHeadlights(*this, ESLHeadlights::Low);
		break;
	case ESLHeadlights::Low:
		Lights->SetHeadlights(*this, ESLHeadlights::High);
		break;
	default:
		Lights->SetHeadlights(*this, ESLHeadlights::Off);
		break;
	}
}

double ASLVehicle::GetSteeringWheelDeg() const
{
	return Movement != nullptr ? Movement->GetReadout().Steer * Phys->SteeringWheelDeg : 0.0;
}

void ASLVehicle::SetControlsLocked(bool bLocked)
{
	if (bLocked && !bControlsLocked)
	{
		ReleaseControls();
	}
	bControlsLocked = bLocked;
}

void ASLVehicle::Park()
{
	ReleaseControls();
	Handbrake01 = 1.0f;
	SendInput();
}

void ASLVehicle::ReleaseControls()
{
	Gas01 = 0.0f;
	Brake01 = 0.0f;
	Steer = 0.0f;
	Handbrake01 = 0.0f;
	SendInput();
}

void ASLVehicle::SendInput()
{
	ISLVehicleSim* const Sim = GetSim();
	if (Sim == nullptr || bControlsLocked)
	{
		return;
	}
	FSLVehicleInput Input;

	// Die Bremse allein bremst bis zum Stand und fährt dann rückwärts. Zusammen mit Gas bremst sie nur.
	Input.Throttle = Gas01 > 0.0f ? Gas01 : -Brake01;
	Input.Brake = Gas01 > 0.0f ? Brake01 : 0.0f;
	Input.Steer = Steer;
	Input.Handbrake = Handbrake01;
	Sim->SetInput(Input);
}

FVector ASLVehicle::GetVelocityBeforeImpact(const FVector& WorldPoint) const
{
	return Movement != nullptr ? Movement->GetVelocityBeforeStep(WorldPoint) : GetVelocity();
}

void ASLVehicle::NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved,
	FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);

	// Zwei Fahrzeuge melden beide, jedes für sich als Instigator. So rechnet jedes seinen eigenen Schaden.
	const ASLVehicle* const OtherVehicle = Cast<ASLVehicle>(Other);
	const FVector OtherVelocity = OtherVehicle != nullptr ? OtherVehicle->GetVelocityBeforeImpact(HitLocation) : Other != nullptr ? Other->GetVelocity() : FVector::ZeroVector;
	const double SpeedKmh = FMath::Abs((GetVelocityBeforeImpact(HitLocation) - OtherVelocity) | HitNormal) * SLVehicleUnits::KmhPerCmPerSec;
	const UObject* const Counterpart = OtherComp != nullptr ? static_cast<const UObject*>(OtherComp) : Other;
	if (!Impacts.Accept(Counterpart, SpeedKmh, GetWorld()->GetTimeSeconds()))
	{
		return;
	}

	FSLHitInfo Info;
	Info.Instigator = this;
	Info.Target = Other;
	Info.Location = HitLocation;
	Info.Impulse = NormalImpulse;
	Info.SpeedKmh = static_cast<float>(SpeedKmh);
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		// Eingereiht, denn ein Unfall berührt oft mehrere Dinge zugleich. Der Bus meldet davon den stärksten Schlag.
		Bus->BroadcastStructQueued(SLTags::Event_Vehicle_Impact, Info);
	}
}

void ASLVehicle::AddDebugLines(TArray<FString>& OutLines) const
{
	if (GetSim() == nullptr)
	{
		return;
	}
	const FSLVehicleState State = GetSim()->GetState();
	OutLines.Add(FString::Printf(TEXT("%.1f km/h, %.0f U/min, Gang %d"), State.SpeedKmh, State.EngineRpm, State.Gear));
	const USLVehicleMovement* const Wheeled = GetWheeledMovement();
	if (Wheeled == nullptr)
	{
		return;
	}
	const FSLVehicleReadout Readout = Wheeled->GetReadout();
	for (int32 Index = 0; Index < Readout.Wheels.Num(); ++Index)
	{
		const FSLWheelMotion& Wheel = Readout.Wheels[Index].Motion;
		const FSLSurfaceState& Surface = Wheeled->GetSurface(Index);
		OutLines.Add(FString::Printf(TEXT("Rad %d: %.0f N, %.1f cm eingefedert, Schlupf %.0f %% vom besten, %s mit Reibwert %.2f"),
			Index, Wheel.LoadN, Wheel.TravelM * 100.0, Wheel.SlipShare * 100.0, *Surface.Type.ToString(), Surface.Friction));
	}
}
