#include "SLSurfaceDebugSubsystem.h"

#include "Data/SLSurfaceTable.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "SLSurfaceSubsystem.h"
#include "Stats/Stats.h"

namespace
{
#if WITH_SL_DEBUG
	TAutoConsoleVariable<int32> CVarSurfaceDebug(
		TEXT("sl.Surface.Debug"),
		0,
		TEXT("1 zeigt den Untergrund als Farbfelder rund um den Spieler"),
		ECVF_Cheat);
#endif

	/** Felder je Richtung vom Spieler aus, also 21 x 21 Felder im Abstand von 1 m. */
	constexpr int32 FieldRadius = 10;
	constexpr double FieldSpacingCm = 100.0;
	constexpr double FieldHalfSizeCm = 45.0;

	/** Abstand zum Boden gegen Flackern. */
	constexpr double FieldLiftCm = 3.0;

	/** Suche unter dem Spieler, reicht auch für eine Kamera im Flug. */
	constexpr double SearchDownCm = 10000.0;

	/** Höhenunterschied zwischen Spieler und Feldrand. */
	constexpr double FieldSearchCm = 1000.0;
}

bool USLSurfaceDebugSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return WITH_SL_DEBUG && ENABLE_DRAW_DEBUG && Super::ShouldCreateSubsystem(Outer);
}

bool USLSurfaceDebugSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool USLSurfaceDebugSubsystem::IsTickable() const
{
#if WITH_SL_DEBUG
	return CVarSurfaceDebug.GetValueOnGameThread() > 0;
#else
	return false;
#endif
}

TStatId USLSurfaceDebugSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLSurfaceDebugSubsystem, STATGROUP_Tickables);
}

void USLSurfaceDebugSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UWorld* const World = GetWorld();
	const USLSurfaceSubsystem* const Surfaces = World->GetSubsystem<USLSurfaceSubsystem>();
	const APlayerController* const Player = World->GetFirstPlayerController();
	if (Surfaces == nullptr || Player == nullptr)
	{
		return;
	}

	FVector Focus;
	FRotator ViewRotation;
	Player->GetPlayerViewPoint(Focus, ViewRotation);
	if (const APawn* const Pawn = Player->GetPawn())
	{
		Focus = Pawn->GetActorLocation();
	}

	const uint64 MessageKey = GetUniqueID();
	FHitResult Below;
	if (!Surfaces->FindGround(Focus, 0.0, SearchDownCm, Below))
	{
		GEngine->AddOnScreenDebugMessage(MessageKey, 0.0f, FColor::White, TEXT("Untergrund: kein Boden unter dem Spieler"));
		return;
	}

	const auto GetColor = [Surfaces](const FGameplayTag& Type)
	{
		const FSLSurfaceRow* const Row = Surfaces->GetTable()->FindRow(Type);
		return Row != nullptr ? Row->DebugColor.ToFColor(/*bSRGB*/ true) : FColor::Black;
	};

	const FSLSurfaceState State = Surfaces->QuerySurface(Below.ImpactPoint);
	GEngine->AddOnScreenDebugMessage(MessageKey, 0.0f, GetColor(State.Type),
		FString::Printf(TEXT("Untergrund: %s, Reibwert %.2f"), *State.Type.ToString(), State.Friction));

	// Am Raster der Welt ausrichten, damit die Felder beim Gehen stehen bleiben.
	const double CenterX = FMath::GridSnap(Below.ImpactPoint.X, FieldSpacingCm);
	const double CenterY = FMath::GridSnap(Below.ImpactPoint.Y, FieldSpacingCm);
	for (int32 StepX = -FieldRadius; StepX <= FieldRadius; ++StepX)
	{
		for (int32 StepY = -FieldRadius; StepY <= FieldRadius; ++StepY)
		{
			const FVector Location(CenterX + StepX * FieldSpacingCm, CenterY + StepY * FieldSpacingCm, Below.ImpactPoint.Z);
			FHitResult Hit;
			if (Surfaces->FindGround(Location, FieldSearchCm, FieldSearchCm, Hit))
			{
				const FVector Center = Hit.ImpactPoint + Hit.ImpactNormal * FieldLiftCm;
				DrawDebugSolidPlane(World, FPlane(Center, Hit.ImpactNormal), Center, FVector2D(FieldHalfSizeCm, FieldHalfSizeCm),
					GetColor(Surfaces->QuerySurface(Hit.ImpactPoint).Type));
			}
		}
	}
}
