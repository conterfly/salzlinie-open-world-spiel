// Konsolenbefehle sl.Fx.Play, sl.Fx.Fill, sl.Fx.List und sl.Fx.Status.

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "SLFxDef.h"
#include "SLFxSettings.h"
#include "SLFxSubsystem.h"
#include "SLLog.h"

namespace
{
	USLFxSubsystem* FindFx(UWorld* World)
	{
		USLFxSubsystem* const Fx = World != nullptr ? World->GetSubsystem<USLFxSubsystem>() : nullptr;
		if (Fx == nullptr)
		{
			UE_LOG(LogSLRender, Error, TEXT("Partikel gibt es nur im Spiel. Zuerst Play druecken"));
		}
		return Fx;
	}

	/** Sucht nach dem Ende des Tags: Tire.Smoke, Smoke.White oder SL.Fx.Fire.Car. */
	const USLFxDef* FindByName(const USLFxSubsystem& Fx, const FString& Name)
	{
		for (const USLFxDef* const Def : Fx.GetSettings().Effects)
		{
			if (Def != nullptr && Def->Effect.ToString().EndsWith(Name, ESearchCase::IgnoreCase))
			{
				return Def;
			}
		}
		return nullptr;
	}

	void RunFxPlay(const TArray<FString>& Args, UWorld* World)
	{
		USLFxSubsystem* const Fx = FindFx(World);
		const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		if (Fx == nullptr || Player == nullptr)
		{
			return;
		}
		const USLFxDef* const Def = Args.Num() >= 1 && Args.Num() <= 2 ? FindByName(*Fx, Args[0]) : nullptr;
		if (Def == nullptr || (Args.Num() == 2 && !Args[1].IsNumeric()))
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Fx.Play <Name> [Staerke 0 bis 1], z. B. sl.Fx.Play Tire.Dust 1.0. Alle Namen: sl.Fx.List"));
			return;
		}
		constexpr double ReachCm = 5000.0;
		constexpr double AirCm = 500.0;
		FVector View;
		FRotator Rotation;
		Player->GetPlayerViewPoint(View, Rotation);
		const FVector Ahead = Rotation.Vector();
		FHitResult Hit;
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(SLFxPlay), /*bTraceComplex*/ false, Player->GetPawn());
		const bool bHit = World->LineTraceSingleByChannel(Hit, View, View + Ahead * ReachCm, ECC_Visibility, Query);
		const float Strength01 = Args.Num() == 2 ? FCString::Atof(*Args[1]) : 1.0f;
		const bool bPlayed = Fx->Play(Def->Effect, bHit ? Hit.ImpactPoint : View + Ahead * AirCm, bHit ? Hit.ImpactNormal : FVector::UpVector, Strength01);
		UE_LOG(LogSLRender, Display, TEXT("%s: %s"), *Def->Effect.ToString(), bPlayed ? TEXT("gespielt") : TEXT("zu weit weg oder Budget voll"));
	}

	/** Viele laufende Effekte vor der Kamera, um Budget und Grafikkarte zu prüfen. Sie enden mit dem Spiel. */
	void RunFxFill(const TArray<FString>& Args, UWorld* World)
	{
		constexpr int32 MaxFill = 1000;
		USLFxSubsystem* const Fx = FindFx(World);
		const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		const int32 Count = Args.Num() == 1 && Args[0].IsNumeric() ? FCString::Atoi(*Args[0]) : 0;
		if (Fx == nullptr || Player == nullptr)
		{
			return;
		}
		const TArray<TObjectPtr<USLFxDef>>& Effects = Fx->GetSettings().Effects;
		if (Count < 1 || Count > MaxFill || Effects.IsEmpty())
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Fx.Fill 200, hoechstens %d. Braucht DA_FxSettings"), MaxFill);
			return;
		}
		FVector View;
		FRotator Rotation;
		Player->GetPlayerViewPoint(View, Rotation);
		constexpr double StepCm = 400.0;
		constexpr double DownCm = 150.0;
		const int32 ColumnCount = FMath::CeilToInt32(FMath::Sqrt(static_cast<double>(Count)));
		const FTransform Front(FRotator(0.0, Rotation.Yaw, 0.0), View);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FVector Place((1.0 + Index / ColumnCount) * StepCm, (Index % ColumnCount - ColumnCount / 2.0) * StepCm, -DownCm);
			Fx->Start(Effects[Index % Effects.Num()]->Effect, Front.TransformPosition(Place), FVector::UpVector);
		}
		UE_LOG(LogSLRender, Display, TEXT("%d Effekte vor der Kamera"), Count);
	}

	void RunFxList(UWorld* World)
	{
		if (const USLFxSubsystem* const Fx = FindFx(World))
		{
			for (const USLFxDef* const Def : Fx->GetSettings().Effects)
			{
				if (Def != nullptr)
				{
					UE_LOG(LogSLRender, Display, TEXT("%s: bis %.0f m, hoechstens %d gleichzeitig, jetzt %d"),
						*Def->Effect.ToString(), Def->RangeM, Def->MaxCount, Fx->GetActiveCount(Def->Effect));
				}
			}
		}
	}

	void RunFxStatus(UWorld* World)
	{
		if (const USLFxSubsystem* const Fx = FindFx(World))
		{
			UE_LOG(LogSLRender, Display, TEXT("%d Effekte, %d Teilchen, geschaetzt %.2f von %.2f ms, Menge %.0f %%, %d Bauteile angelegt"), Fx->GetActiveCount(),
				Fx->GetBudget().GetParticleCount(), Fx->GetBudget().GetCostMs(), Fx->GetSettings().BudgetMs, Fx->GetBudget().GetAmount01() * 100.0, Fx->GetCreatedCount());
		}
	}

	const FAutoConsoleCommandWithWorldAndArgs FxPlayCommand(
		TEXT("sl.Fx.Play"),
		TEXT("Spielt einen Effekt dort, wohin die Kamera schaut, z. B. sl.Fx.Play Tire.Dust 1.0"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunFxPlay));

	const FAutoConsoleCommandWithWorldAndArgs FxFillCommand(
		TEXT("sl.Fx.Fill"),
		TEXT("Startet so viele Effekte vor der Kamera, um das Budget zu pruefen, z. B. sl.Fx.Fill 200"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunFxFill));

	const FAutoConsoleCommandWithWorld FxListCommand(
		TEXT("sl.Fx.List"),
		TEXT("Schreibt alle Effekte mit Reichweite und Anzahl ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunFxList));

	const FAutoConsoleCommandWithWorld FxStatusCommand(
		TEXT("sl.Fx.Status"),
		TEXT("Schreibt Zahl, Kosten und Drosselung der Partikel ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunFxStatus));
}

#endif
