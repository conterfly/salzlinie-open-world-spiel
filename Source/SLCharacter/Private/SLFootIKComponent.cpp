#include "SLFootIKComponent.h"

#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/SLGroundTracks.h"
#include "Perf/SLTimingScope.h"
#include "SLCharacterCsv.h"
#include "SLCharacterMovement.h"
#include "SLMovementSettings.h"
#include "SLServices.h"

namespace
{
#if ENABLE_DRAW_DEBUG
	TAutoConsoleVariable<bool> CVarDebug(TEXT("sl.Character.Debug"), false, TEXT("Zeichnet den gefundenen Boden unter jedem Fuss und seine Neigung"));
#endif

	/** So viel tiefer als das gesenkte Becken erreicht ein gestrecktes Bein den Boden noch. */
	constexpr double LegReserveCm = 5.0;

	/** Kürzere Wege nach vorn sucht der Fuß nicht extra ab, er steht dann praktisch. */
	constexpr double MinLookAheadCm = 2.0;

	/** Der Körper ist träger als die Füße, sonst nickt er auf Treppen. */
	constexpr double BodyBlendFactor = 2.0;

	/** Steilere Flächen sind Kanten. Als Boden gelten sie wie waagerecht. */
	constexpr double MinNormalZ = 0.6;

	FVector GetGroundNormal(const FVector& Normal)
	{
		return Normal.Z >= MinNormalZ ? Normal : FVector::UpVector;
	}

	/** Alles, worauf die Kapsel steht, aber keine anderen Figuren. */
	FCollisionResponseParams MakeFloorResponses()
	{
		FCollisionResponseParams Responses(ECR_Block);
		Responses.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);
		return Responses;
	}
}

USLFootIKComponent::USLFootIKComponent()
{
	// Tick, weil sich der Boden unter den Füßen mit jedem Bild ändert. Ohne Skelett bleibt er aus.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	Settings = GetDefault<USLMovementSettings>();
	LeftLeg.Thigh = TEXT("thigh_l");
	LeftLeg.Calf = TEXT("calf_l");
	LeftLeg.Foot = TEXT("foot_l");
	RightLeg.Thigh = TEXT("thigh_r");
	RightLeg.Calf = TEXT("calf_r");
	RightLeg.Foot = TEXT("foot_r");
}

double USLFootIKComponent::FGround::GetHeightCm(const FVector& Location) const
{
	const FVector Way = Location - Point;
	return Point.Z - (Way.X * Normal.X + Way.Y * Normal.Y) / Normal.Z;
}

void USLFootIKComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* const Character = Cast<ACharacter>(GetOwner());
	const USkeletalMeshComponent* const Mesh = Character != nullptr ? Character->GetMesh() : nullptr;
	if (Mesh != nullptr && Mesh->GetSkeletalMeshAsset() != nullptr)
	{
		UpdateFeet(DeltaTime, Mesh->GetSocketLocation(LeftLeg.Foot), Mesh->GetSocketLocation(RightLeg.Foot));
	}
}

const FSLFootPlacement& USLFootIKComponent::UpdateFeet(double DeltaTime, const FVector& Left, const FVector& Right)
{
	const ACharacter* const Character = Cast<ACharacter>(GetOwner());
	if (!ensureMsgf(Character != nullptr && Character->GetCharacterMovement() != nullptr, TEXT("USLFootIKComponent braucht eine Figur mit Bewegung")) || DeltaTime <= 0.0)
	{
		return Placement;
	}
	SL_TIMING_SCOPE(SLCharacter, FootIK, Animation);

	const UCharacterMovementComponent& Movement = *Character->GetCharacterMovement();
	const bool bOnGround = Movement.IsMovingOnGround();
	const FVector Base = Movement.GetActorFeetLocation();
	const FVector BaseStep = Movement.GetImpartedMovementBaseVelocity() * DeltaTime;
	const FVector Locations[FSLFootPlacement::FootCount] = { Left, Right };

	if (!bStarted || FVector::DistSquared(Base, BaseGround.Point) > FMath::Square(FSLFootPlacement::TeleportCm))
	{
		for (int32 Index = 0; Index < FSLFootPlacement::FootCount; ++Index)
		{
			Feet[Index] = FFoot();
			Feet[Index].Location = Locations[Index];
			Feet[Index].Ground.Point = Base;
		}
		BaseGround.Point = Base;
		BodyCm = Base.Z;
		BodyBlend = FSLHeightBlend();
		bStarted = true;
	}

	// In der Luft und beim Aufkommen bewegt sich alles mit der Kapsel. Am Boden folgen Füße und Körper dem Hang.
	const bool bStaysOnGround = bOnGround && bWasOnGround;
	const double FallCm = bStaysOnGround ? BaseStep.Z : Base.Z - BaseGround.Point.Z;
	const double SlopeCm = bStaysOnGround ? BaseGround.GetHeightCm(Base) - BaseGround.Point.Z : 0.0;
	const double ExpectedBodyCm = BodyCm + SlopeCm + FallCm;
	BodyCm = Base.Z;
	BaseGround.Point = Base;
	BaseGround.Normal = bOnGround ? GetGroundNormal(Movement.CurrentFloor.HitResult.ImpactNormal) : FVector::UpVector;

	for (int32 Index = 0; Index < FSLFootPlacement::FootCount; ++Index)
	{
		const double SoleCm = UpdateFoot(*Character, Feet[Index], Locations[Index], FVector(BaseStep.X, BaseStep.Y, FallCm), DeltaTime);
		Placement.GroundCm[Index] = SoleCm - Base.Z;
		Placement.Normal[Index] = Feet[Index].Normal;
		BodyCm = FMath::Min(BodyCm, SoleCm);
	}
	// Das Becken richtet sich nach dem tieferen Fuß. Steigt die Kapsel in einem Bild auf eine Stufe, folgt es mit etwas Verzögerung.
	const double SmoothCm = BodyBlend.Update(DeltaTime, BodyCm, ExpectedBodyCm, Settings->FootBlendSec * BodyBlendFactor);
	Placement.PelvisCm = FMath::Clamp(SmoothCm - Base.Z, -static_cast<double>(Settings->PelvisDropCm), static_cast<double>(Settings->StepHeightCm));
	bWasOnGround = bOnGround;
	return Placement;
}

void USLFootIKComponent::LeavePrints(const FSLFootContact (&Contacts)[FSLFootPlacement::FootCount])
{
	const ACharacter* const Character = Cast<ACharacter>(GetOwner());
	const USLCharacterMovement* const Movement = Character != nullptr ? Cast<USLCharacterMovement>(Character->GetCharacterMovement()) : nullptr;
	for (int32 Index = 0; Index < FSLFootPlacement::FootCount; ++Index)
	{
		const FSLFootContact& Contact = Contacts[Index];
		if (Contact.bPlanted && !bWasPlanted[Index] && Movement != nullptr)
		{
			constexpr float SoleCm = 30.0f;
			FSLFootprint Print;
			Print.Place = Contact.Location;
			Print.Forward = FRotator(0.0, Contact.YawDeg, 0.0).Vector();
			Print.LengthCm = SoleCm;
			Print.SinkCm = Movement->GetSinkCm();
			Print.bLeft = Index == 0;
			Print.Owner = GetOwner();
			USLServices::Find<ISLGroundTracks>(this)->AddFootprint(Print, Movement->GetSurface());
		}
		bWasPlanted[Index] = Contact.bPlanted;
	}
}

double USLFootIKComponent::UpdateFoot(const ACharacter& Character, FFoot& Foot, const FVector& Location, const FVector& BodyStep, double DeltaTime)
{
	const bool bOnGround = Character.GetCharacterMovement()->IsMovingOnGround();
	FGround Ground = FindGround(Character, Location);
	double HeightCm = Ground.GetHeightCm(Location);

	// Ein schwingender Fuß richtet sich nach dem höheren Boden vor ihm, sonst fährt er durch die Kante der Stufe.
	// Seine Bewegung wird zum Aufsetzen hin langsamer, deshalb zählt am Ende nur noch der Boden unter ihm.
	const FVector Step = Location - Foot.Location - BodyStep;
	const FVector LookAhead = FVector(Step.X, Step.Y, 0.0) * (Settings->FootLookAheadSec / DeltaTime);
	if (bOnGround && LookAhead.SizeSquared() > FMath::Square(MinLookAheadCm))
	{
		const FGround Next = FindGround(Character, Location + LookAhead);
		const double NextCm = Next.GetHeightCm(Location);
		if (NextCm > HeightCm)
		{
			Ground = Next;
			HeightCm = NextCm;
		}
	}

	const double ExpectedCm = Foot.Ground.GetHeightCm(Location) + BodyStep.Z;
	const double SoleCm = Foot.Blend.Update(DeltaTime, HeightCm, ExpectedCm, Settings->FootBlendSec);
	const double Follow01 = 1.0 - FMath::Exp(-DeltaTime / Settings->FootBlendSec);
	Foot.Normal = FMath::Lerp(Foot.Normal, Ground.Normal, Follow01).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	Foot.Ground = Ground;
	Foot.Location = Location;
	return SoleCm;
}

USLFootIKComponent::FGround USLFootIKComponent::FindGround(const ACharacter& Character, const FVector& Location) const
{
	const UCharacterMovementComponent& Movement = *Character.GetCharacterMovement();
	FGround Ground;
	Ground.Point = Movement.GetActorFeetLocation();
	const UWorld* const World = Character.GetWorld();
	if (!Movement.IsMovingOnGround() || World == nullptr)
	{
		return Ground;
	}

	static const FCollisionResponseParams Responses = MakeFloorResponses();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLFootIK), /*bTraceComplex*/ false, &Character);
	const FVector Start(Location.X, Location.Y, Ground.Point.Z + Settings->StepHeightCm);
	const FVector End(Location.X, Location.Y, Ground.Point.Z - Settings->PelvisDropCm - LegReserveCm);
	FHitResult Hit;
	// Beginnt der Strahl in einer Wand, steckt der Fuß darin. Dann ist die Höhe der Kapsel die bessere Antwort.
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Pawn, Params, Responses) && !Hit.bStartPenetrating)
	{
		Ground.Point = Hit.ImpactPoint;
		Ground.Normal = GetGroundNormal(Hit.ImpactNormal);
	}
#if ENABLE_DRAW_DEBUG
	if (CVarDebug.GetValueOnGameThread())
	{
		DrawDebugLine(World, Ground.Point, Ground.Point + Ground.Normal * 20.0, Hit.bBlockingHit ? FColor::Green : FColor::Red, false, -1.0f, 0, 1.0f);
	}
#endif
	return Ground;
}
