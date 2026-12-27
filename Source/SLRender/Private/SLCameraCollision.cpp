#include "SLCameraCollision.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "SLCameraMath.h"
#include "SLCameraPose.h"
#include "SLCameraSettings.h"

namespace
{
#if ENABLE_DRAW_DEBUG
	TAutoConsoleVariable<bool> CVarDebug(TEXT("sl.Camera.Debug"), false, TEXT("Zeichnet Kollisionskugel und Vorhersage-Strahlen: gruen frei, rot getroffen"));
#endif

	/** Abstand zur getroffenen Fläche, damit Rundungsfehler die Kugel nicht hineinschieben. */
	constexpr double SkinCm = 1.0;

	/** So viele schmale Dinge darf ein Weg kreuzen. Beim nächsten hält die Kamera an. */
	constexpr int32 MaxThinObjects = 8;

	/** Mittlere Kante des Objekts. Ein Pfosten ist lang und in zwei Richtungen schmal, eine Wand nur in einer. */
	double GetWidthCm(const FHitResult& Hit)
	{
		const UPrimitiveComponent* const Component = Hit.GetComponent();
		if (Component == nullptr)
		{
			return TNumericLimits<double>::Max();
		}
		FVector Size;
		const UStaticMeshComponent* const MeshComponent = Cast<UStaticMeshComponent>(Component);
		if (MeshComponent != nullptr && MeshComponent->GetStaticMesh() != nullptr)
		{
			// Bei Instanzen umschließen die Bounds der Komponente alle zusammen, deshalb zählen Mesh und Maßstab der einen.
			FTransform Transform = MeshComponent->GetComponentTransform();
			if (const UInstancedStaticMeshComponent* const Instances = Cast<UInstancedStaticMeshComponent>(Component))
			{
				Instances->GetInstanceTransform(Hit.Item, Transform, /*bWorldSpace*/ true);
			}
			Size = MeshComponent->GetStaticMesh()->GetBoundingBox().GetSize() * Transform.GetScale3D().GetAbs();
		}
		else
		{
			// Ungedreht, sonst wäre ein schräger Pfosten breit.
			Size = Component->CalcBounds(FTransform(FQuat::Identity, FVector::ZeroVector, Component->GetComponentScale())).BoxExtent * 2.0;
		}
		return FMath::Max(FMath::Min(Size.X, Size.Y), FMath::Min(FMath::Max(Size.X, Size.Y), Size.Z));
	}

	/** Freier Teil eines Wegs. */
	struct FFreePath
	{
		/** Anteil bis zur ersten Wand. */
		double Share01 = 1.0;

		/** Anteile, bei denen die Kugel schmale Dinge gerade noch nicht berührt, aufsteigend. */
		TArray<double, TInlineAllocator<MaxThinObjects>> ThinShares01;
	};

	class FSweeper
	{
	public:
		FSweeper(const UWorld& InWorld, const AActor& Target, const USLCameraSettings& InSettings)
			: World(InWorld)
			, Settings(InSettings)
			, Params(SCENE_QUERY_STAT(SLCamera), /*bTraceComplex*/ false, &Target)
		{
			TArray<AActor*> Attached;
			Target.GetAttachedActors(Attached, /*bResetArray*/ true, /*bRecursivelyIncludeAttachedActors*/ true);
			Params.AddIgnoredActors(Attached);
			// Beim Einsteigen hängt die Figur am Auto. Dann steht die Kamera sonst sofort vor seinem Blech.
			Params.AddIgnoredActor(Target.GetAttachParentActor());
			// Passanten schieben die Kamera nicht vor sich her.
			Response.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);
		}

		/** Mit Radius 0 ein Strahl. */
		FFreePath Sweep(const FVector& From, const FVector& To, double RadiusCm) const
		{
			FFreePath Path;
			const double LengthCm = FVector::Dist(From, To);
			if (LengthCm < UE_KINDA_SMALL_NUMBER)
			{
				return Path;
			}
			FCollisionQueryParams PathParams = Params;
			FHitResult Hit;
			while (World.SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(static_cast<float>(RadiusCm)), PathParams, Response))
			{
				const double HitShare01 = FMath::Max(Hit.Time - SkinCm / LengthCm, 0.0);
				if (Path.ThinShares01.Num() == MaxThinObjects || GetWidthCm(Hit) >= Settings.ThinObjectCm)
				{
					Path.Share01 = HitShare01;
					break;
				}
				Path.ThinShares01.Add(HitShare01);
				PathParams.AddIgnoredComponent(Hit.GetComponent());
			}
			Draw(From, FMath::Lerp(From, To, Path.Share01), RadiusCm, Path.Share01 < 1.0);
			return Path;
		}

		/** Größter Anteil bis Share01, bei dem die Kugel in keinem schmalen Ding steckt. */
		double AvoidThinObjects(const FVector& From, const FVector& To, const FFreePath& Path, double Share01) const
		{
			for (int32 Index = Path.ThinShares01.Num() - 1; Index >= 0 && IsBlocked(FMath::Lerp(From, To, Share01)); --Index)
			{
				Share01 = FMath::Min(Share01, Path.ThinShares01[Index]);
			}
			return Share01;
		}

	private:
		bool IsBlocked(const FVector& Location) const
		{
			return World.OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(Settings.RadiusCm), Params, Response);
		}

		void Draw(const FVector& From, const FVector& To, double RadiusCm, bool bHit) const
		{
#if ENABLE_DRAW_DEBUG
			if (CVarDebug.GetValueOnGameThread())
			{
				const FColor Color = bHit ? FColor::Red : FColor::Green;
				DrawDebugLine(&World, From, To, Color);
				DrawDebugSphere(&World, To, static_cast<float>(FMath::Max(RadiusCm, 2.0)), /*Segments*/ 8, Color);
			}
#endif
		}

		const UWorld& World;
		const USLCameraSettings& Settings;
		FCollisionQueryParams Params;
		FCollisionResponseParams Response;
	};

	/** Anteil, auf den die Kamera schon vor der Berührung heranrücken soll. Je weiter ein Strahl daneben liegt, desto weniger zählt er. */
	double PredictShare01(const FSweeper& Sweeper, const FVector& Pivot, const FVector& Arm, double AngleDeg)
	{
		double Predicted01 = 1.0;
		for (const double Side : { -1.0, -0.5, 0.5, 1.0 })
		{
			const FVector End = Pivot + Arm.RotateAngleAxis(Side * AngleDeg, FVector::UpVector);
			Predicted01 = FMath::Min(Predicted01, FMath::Lerp(Sweeper.Sweep(Pivot, End, 0.0).Share01, 1.0, FMath::Abs(Side) / 2.0));
		}
		return Predicted01;
	}
}

void FSLCameraCollision::Reset()
{
	ShoulderShare01 = 1.0;
	DistanceShare01 = 1.0;
}

FVector FSLCameraCollision::Resolve(const UWorld& World, const AActor& Target, const FVector& Center, const FSLCameraPose& Pose, const USLCameraSettings& Settings, double DeltaTime)
{
	const FSweeper Sweeper(World, Target, Settings);
	const double ReturnShare01 = FSLCameraMath::GetFollowShare01(DeltaTime, Settings.ReturnSec);

	const FVector Shoulder = Pose.GetShoulderLocation();
	const double FreeShoulder01 = Sweeper.Sweep(Center, Shoulder, Settings.RadiusCm).Share01;
	ShoulderShare01 = FMath::Min(ShoulderShare01 + (1.0 - ShoulderShare01) * ReturnShare01, FreeShoulder01);
	const FVector Pivot = FMath::Lerp(Center, Shoulder, ShoulderShare01);

	const FVector Arm = Pose.GetLocation() - Shoulder;
	const FFreePath Path = Sweeper.Sweep(Pivot, Pivot + Arm, Settings.RadiusCm);
	const double Wanted01 = FMath::Min(Path.Share01, PredictShare01(Sweeper, Pivot, Arm, Settings.PredictAngleDeg));
	const double MoveShare01 = Wanted01 < DistanceShare01 ? FSLCameraMath::GetFollowShare01(DeltaTime, Settings.PredictSec) : ReturnShare01;
	DistanceShare01 = FMath::Min(DistanceShare01 + (Wanted01 - DistanceShare01) * MoveShare01, Path.Share01);

	return Pivot + Arm * Sweeper.AvoidThinObjects(Pivot, Pivot + Arm, Path, DistanceShare01);
}
