#include "SLCharacterTestRig.h"

#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "Input/SLInputTags.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLCharacter.h"
#include "SLCharacterMovement.h"
#include "SLMotionComponent.h"
#include "SLMovementSettings.h"
#include "SLPlaceholderBody.h"
#include "SLPlayerController.h"
#include "SLSurfaceSubsystem.h"

FSLCharacterTestRig::FSLCharacterTestRig()
{
	// Im Spiel meldet sich die Abfrage des Untergrunds beim Start der Karte an.
	if (USLSurfaceSubsystem* const Surfaces = GetWorld().GetSubsystem<USLSurfaceSubsystem>())
	{
		Surfaces->OnWorldBeginPlay(GetWorld());
	}
}

UPhysicalMaterial* FSLCharacterTestRig::LoadSurface(const TCHAR* Name)
{
	const FString PackageName = FString(TEXT("/Game/SL/World/009_Terrain/PM_")) + Name;
	return FPackageName::DoesPackageExist(PackageName) ? LoadObject<UPhysicalMaterial>(nullptr, *(PackageName + TEXT(".PM_") + Name)) : nullptr;
}

void FSLCharacterTestRig::AddGround(double FromX, double FromZ, double ToX, double ToZ, const TCHAR* Surface, double HalfWidthCm) const
{
	constexpr double HalfHeightCm = 50.0;
	const FVector From(FromX, 0.0, FromZ);
	const FVector Way = FVector(ToX, 0.0, ToZ) - From;
	const FRotator Rotation = Way.Rotation();
	AActor* const Actor = GetWorld().SpawnActor<AActor>();
	UBoxComponent* const Box = NewObject<UBoxComponent>(Actor);
	Box->SetBoxExtent(FVector(Way.Size() / 2.0, HalfWidthCm, HalfHeightCm));
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Box->SetPhysMaterialOverride(LoadSurface(Surface));
	Box->SetWorldLocation(From + Way / 2.0 - Rotation.RotateVector(FVector::UpVector) * HalfHeightCm);
	Box->SetWorldRotation(Rotation);
	Actor->SetRootComponent(Box);
	Box->RegisterComponent();
}

bool FSLCharacterTestRig::Spawn(FAutomationTestBase& Test, const FVector& Ground)
{
	Character = GetWorld().SpawnActor<ASLCharacter>(Ground + FVector(0.0, 0.0, 95.0), FRotator::ZeroRotator);
	if (!Test.TestNotNull(TEXT("Figur"), Character))
	{
		return false;
	}
	if (Character->GetSettings().HasAnyFlags(RF_ClassDefaultObject))
	{
		Test.AddError(TEXT("DA_Movement_Default fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	Character->DispatchBeginPlay();
	// Sonst hinge vom Tempo der Festplatte ab, ab welchem Frame sich die Figur nach den Aufnahmen bewegt.
	Character->GetMotion()->FinishLoading();
	Player.GetController()->Possess(Character);
	Move(0.0, 0.5);
	return Test.TestTrue(TEXT("Figur steht auf dem Boden"), GetMovement().IsMovingOnGround());
}

bool FSLCharacterTestRig::SpawnWithMotion(FAutomationTestBase& Test, const FVector& Ground)
{
	if (!Spawn(Test, Ground))
	{
		return false;
	}
	if (GetBody().GetPlayer() == nullptr)
	{
		Test.AddError(TEXT("Die Figur laeuft ohne Aufnahmen. Fehlt CHT_Locomotion, dann Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	return true;
}

void FSLCharacterTestRig::MoveFrame(const FVector2D& Stick)
{
	if (!Stick.IsZero())
	{
		Player.InjectAxis(SLInputTags::Move, Stick);
	}
	constexpr float DeltaTime = static_cast<float>(FrameSec);
	Player.StepFrame(DeltaTime);
	GetWorld().TimeSeconds += FrameSec;
	GetMovement().TickComponent(DeltaTime, LEVELTICK_All, nullptr);
	Character->GetPlaceholderBody()->TickComponent(DeltaTime, LEVELTICK_All, nullptr);
}

void FSLCharacterTestRig::Move(double Stick01, double Seconds)
{
	for (int32 Frame = FMath::RoundToInt32(Seconds / FrameSec); Frame > 0; --Frame)
	{
		MoveFrame(Stick01);
	}
}

void FSLCharacterTestRig::SetSprint(bool bOn)
{
	if (bOn)
	{
		Player.Press(EKeys::LeftShift);
	}
	else
	{
		Player.Release(EKeys::LeftShift);
	}
}

void FSLCharacterTestRig::PressJump()
{
	Player.Press(EKeys::SpaceBar);
}

void FSLCharacterTestRig::ReleaseJump()
{
	Player.Release(EKeys::SpaceBar);
}

double FSLCharacterTestRig::MeasureSpeed(double Stick01, double DistanceCm)
{
	constexpr int32 MaxFrames = 6000;
	const FVector Start = GetFeet();
	int32 Frames = 0;
	while (FVector::Dist2D(Start, GetFeet()) < DistanceCm && Frames < MaxFrames)
	{
		MoveFrame(Stick01);
		++Frames;
	}
	return Frames > 0 ? FVector::Dist2D(Start, GetFeet()) / (Frames * FrameSec) : 0.0;
}

UWorld& FSLCharacterTestRig::GetWorld() const
{
	return *Player.GetController()->GetWorld();
}

USLCharacterMovement& FSLCharacterTestRig::GetMovement() const
{
	return *Character->GetSLMovement();
}

const USLPlaceholderBody& FSLCharacterTestRig::GetBody() const
{
	return *Character->GetPlaceholderBody();
}

FVector FSLCharacterTestRig::GetFeet() const
{
	return GetMovement().GetActorFeetLocation();
}

double FSLCharacterTestRig::GetSpeed() const
{
	return GetMovement().Velocity.Size2D();
}
