#include "SLInteractionComponent.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/SLInteractable.h"
#include "Perf/SLTimingScope.h"
#include "SLCharacterCsv.h"
#include "SLMovementSettings.h"

namespace
{
	/** Mögliches Ziel in Reichweite. */
	struct FSLInteractCandidate
	{
		UObject* Object = nullptr;
		const AActor* Actor = nullptr;

		/** Nächster Punkt der Kollision */
		FVector Point = FVector::ZeroVector;
		double DistanceCm = 0.0;
	};

	/** Objekttypen, die benutzbar sein können. */
	FCollisionObjectQueryParams MakeTargetTypes()
	{
		FCollisionObjectQueryParams Types;
		Types.AddObjectTypesToQuery(ECC_WorldDynamic);
		Types.AddObjectTypesToQuery(ECC_PhysicsBody);
		Types.AddObjectTypesToQuery(ECC_Vehicle);
		Types.AddObjectTypesToQuery(ECC_Destructible);
		Types.AddObjectTypesToQuery(ECC_Pawn);
		return Types;
	}

	/** Actor oder Komponente mit der Schnittstelle, die gerade bereit ist. Sonst nullptr. */
	UObject* GetInteractable(const FOverlapResult& Overlap, AActor& User)
	{
		for (UObject* const Object : { static_cast<UObject*>(Overlap.GetComponent()), static_cast<UObject*>(Overlap.GetActor()) })
		{
			const ISLInteractable* const Interactable = Cast<ISLInteractable>(Object);
			if (Interactable != nullptr && Interactable->CanInteract(&User))
			{
				return Object;
			}
		}
		return nullptr;
	}

	/** Waagerechter Winkel zwischen Blick und Ort. */
	double GetAngleDeg(const FVector& Eye, double LookYawDeg, const FVector& Location)
	{
		const FVector Way = Location - Eye;
		return Way.SizeSquared2D() > 1.0 ? FMath::Abs(FMath::FindDeltaAngleDegrees(LookYawDeg, Way.Rotation().Yaw)) : 0.0;
	}
}

USLInteractionComponent::USLInteractionComponent()
{
	// Tick, weil das HUD den Hinweis zeigt, bevor jemand eine Taste drückt. Er läuft nur alle 0,1 s.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	Settings = GetDefault<USLMovementSettings>();
}

void USLInteractionComponent::ApplySettings(const USLMovementSettings& NewSettings)
{
	Settings = &NewSettings;
	SetComponentTickInterval(NewSettings.InteractCheckSec);
}

void USLInteractionComponent::SetSearching(bool bSearch)
{
	SetComponentTickEnabled(bSearch);
	if (!bSearch)
	{
		SetTarget(nullptr);
	}
}

void USLInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateTarget();
}

bool USLInteractionComponent::Interact()
{
	// Zwischen zwei Suchen kann sich die Figur gedreht haben.
	UpdateTarget();
	ISLInteractable* const Interactable = Cast<ISLInteractable>(Target.Get());
	if (Interactable == nullptr)
	{
		return false;
	}
	Interactable->BeginInteract(GetOwner());
	return true;
}

FText USLInteractionComponent::GetPrompt() const
{
	const ISLInteractable* const Interactable = Cast<ISLInteractable>(Target.Get());
	return Interactable != nullptr ? Interactable->GetPrompt() : FText::GetEmpty();
}

void USLInteractionComponent::UpdateTarget()
{
	SL_TIMING_SCOPE(SLCharacter, Interaction, Gameplay);
	SetTarget(FindTarget());
}

void USLInteractionComponent::SetTarget(UObject* NewTarget)
{
	// Ein zerstörtes Ziel gilt ebenfalls als Wechsel, sonst bliebe sein Hinweis stehen.
	if (Target.HasSameIndexAndSerialNumber(TWeakObjectPtr<UObject>(NewTarget)))
	{
		return;
	}
	Target = NewTarget;
	OnTargetChanged.Broadcast(NewTarget);
}

UObject* USLInteractionComponent::FindTarget() const
{
	APawn* const Pawn = Cast<APawn>(GetOwner());
	const UWorld* const World = GetWorld();
	if (Pawn == nullptr || World == nullptr)
	{
		return nullptr;
	}

	static const FCollisionObjectQueryParams TargetTypes = MakeTargetTypes();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLInteraction), /*bTraceComplex*/ false, Pawn);
	const FVector Center = Pawn->GetActorLocation();
	const double RangeCm = Settings->InteractRangeM * 100.0;
	const double VehicleRangeCm = Settings->VehicleRangeM * 100.0;
	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, TargetTypes, FCollisionShape::MakeSphere(static_cast<float>(FMath::Max(RangeCm, VehicleRangeCm))), Params);

	const double LookYawDeg = Pawn->GetControlRotation().Yaw;
	TArray<FSLInteractCandidate, TInlineAllocator<8>> Candidates;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		FSLInteractCandidate Candidate;
		Candidate.Object = Overlap.GetComponent() != nullptr ? GetInteractable(Overlap, *Pawn) : nullptr;
		if (Candidate.Object == nullptr)
		{
			continue;
		}
		const UPrimitiveComponent& Component = *Overlap.GetComponent();
		const FVector Middle = Component.Bounds.Origin;
		const double LimitCm = Component.GetCollisionObjectType() == ECC_Vehicle ? VehicleRangeCm : RangeCm;
		Candidate.Actor = Overlap.GetActor();
		Candidate.DistanceCm = Component.GetClosestPointOnCollision(Center, Candidate.Point);
		if (Candidate.DistanceCm <= 0.0)
		{
			// Die Figur steht im Objekt, oder seine Form kennt keinen nächsten Punkt.
			Candidate.Point = Middle;
			Candidate.DistanceCm = FMath::Min(FVector::Dist(Center, Middle), LimitCm);
		}
		// Neben einem langen Objekt liegt der nächste Punkt seitlich, obwohl die Figur auf seine Mitte schaut.
		const double AngleDeg = FMath::Min(GetAngleDeg(Center, LookYawDeg, Candidate.Point), GetAngleDeg(Center, LookYawDeg, Middle));
		if (Candidate.DistanceCm <= LimitCm && AngleDeg <= Settings->InteractAngleDeg / 2.0)
		{
			Candidates.Add(Candidate);
		}
	}
	Candidates.Sort([](const FSLInteractCandidate& Left, const FSLInteractCandidate& Right) { return Left.DistanceCm < Right.DistanceCm; });

	const FVector Eye = Pawn->GetPawnViewLocation();
	for (const FSLInteractCandidate& Candidate : Candidates)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, Eye, Candidate.Point, ECC_Visibility, Params) || Hit.GetActor() == Candidate.Actor)
		{
			return Candidate.Object;
		}
	}
	return nullptr;
}
