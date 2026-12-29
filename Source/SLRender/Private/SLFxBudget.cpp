#include "SLFxBudget.h"

#include "SLFxBurst.h"
#include "SLFxSettings.h"

void USLFxBudget::SetUp(const USLFxSettings& InSettings)
{
	Settings = &InSettings;
}

double USLFxBudget::Estimate(const FSLFxBurst& Burst, const FVector& Place, double PassedSec, bool bLit, const FSLFxView& View, int32& OutParticleCount) const
{
	const double Age01 = FMath::Clamp(PassedSec / FMath::Max(FSLFxFlight::GetLengthSec(Burst), UE_DOUBLE_SMALL_NUMBER), 0.0, 1.0);
	// Laufende Effekte haben immer alte und junge Teilchen, da zählt die Mitte.
	const double Growth = 1.0 - FMath::Square(1.0 - (Burst.StopSec < 0.0f ? Age01 : 0.5));
	const double SizeCm = FMath::Lerp(static_cast<double>(Burst.StartSize), static_cast<double>(Burst.EndSize), Growth);
	constexpr double NearCm = 50.0;
	const double DistanceCm = FMath::Max(FVector::Dist(Place, View.Place), NearCm);
	const double PixelsAcross = SizeCm * View.PixelScale / DistanceCm;
	OutParticleCount = FMath::RoundToInt32(Burst.Count);
	const double Pixels = OutParticleCount * FMath::Min(FMath::Square(PixelsAcross), View.ScreenPixels);
	constexpr double Million = 1.0e6;
	return (OutParticleCount * Settings->MillionParticlesMs + Pixels * (bLit ? Settings->LitMegapixelMs : Settings->PlainMegapixelMs)) / Million;
}

TArray<FSLFxCut> USLFxBudget::Update(TConstArrayView<FSLFxLoad> Loads, double DeltaTime)
{
	// Anteil am Budget, den ein Effekt allein braucht. Zeit und Zahl der Teilchen haben jeweils ihre eigene Grenze.
	const auto GetNeed01 = [this](const FSLFxLoad& Load)
	{
		return FMath::Max(Load.CostMs / Settings->BudgetMs, static_cast<double>(Load.ParticleCount) / Settings->MaxParticleCount);
	};
	const auto GetRank = [this](const FSLFxLoad& Load)
	{
		constexpr int32 FarStep = 100;
		return static_cast<int32>(Load.Priority) - (Load.DistanceM > Settings->DropFromM ? FarStep : 0);
	};
	const double OneEffect01 = Settings->OneEffect01;
	double Wanted01 = 0.0;
	TArray<int32> Order;
	for (int32 Index = 0; Index < Loads.Num(); ++Index)
	{
		Order.Add(Index);
		Wanted01 += FMath::Min(GetNeed01(Loads[Index]), OneEffect01);
	}
	SetAmount(Wanted01, DeltaTime);

	// Das Wichtige zuerst, bei gleichem Rang das Genügsame.
	Order.Sort([&](int32 Left, int32 Right)
	{
		const int32 LeftRank = GetRank(Loads[Left]);
		const int32 RightRank = GetRank(Loads[Right]);
		return LeftRank != RightRank ? LeftRank > RightRank : GetNeed01(Loads[Left]) < GetNeed01(Loads[Right]);
	});
	TArray<FSLFxCut> Cuts;
	Cuts.Reserve(Loads.Num());
	CostMs = 0.0;
	double Exact = 0.0;
	double Left01 = 1.0;
	for (int32 First = 0; First < Order.Num();)
	{
		int32 End = First;
		while (End < Order.Num() && GetRank(Loads[Order[End]]) == GetRank(Loads[Order[First]]))
		{
			++End;
		}
		for (int32 Place = First; Place < End; ++Place)
		{
			// Was die Genügsamen nicht brauchen, teilen sich die anderen desselben Rangs.
			const FSLFxLoad& Load = Loads[Order[Place]];
			const double Need01 = GetNeed01(Load);
			const double Share01 = FMath::Min(Left01 / (End - Place), OneEffect01);
			const double Keep01 = Need01 > Share01 ? Share01 / Need01 : 1.0;
			// Ein kümmerlicher Rest sähe schlechter aus als gar nichts. Eine Explosion direkt vor der Kamera bleibt trotzdem.
			constexpr double LeastKeep01 = 0.1;
			constexpr double LeastShare01 = 0.1;
			FSLFxCut& Cut = Cuts.AddDefaulted_GetRef();
			Cut.Id = Load.Id;
			Cut.Keep01 = Keep01 < LeastKeep01 && Share01 < LeastShare01 ? 0.0 : Keep01;
			Left01 = FMath::Max(Left01 - Need01 * Cut.Keep01, 0.0);
			CostMs += Load.CostMs * Cut.Keep01;
			Exact += Load.ParticleCount * Cut.Keep01;
		}
		First = End;
	}
	ParticleCount = FMath::RoundToInt32(Exact);
	return Cuts;
}

void USLFxBudget::SetAmount(double Wanted01, double DeltaTime)
{
	WaitSec -= DeltaTime;
	if (WaitSec > 0.0)
	{
		return;
	}
	// Dazwischen bleibt alles, wie es ist. Sonst pumpt die Menge hin und her.
	constexpr double RelaxShare = 0.75;
	constexpr double MinAmount01 = 0.1;
	if (Wanted01 >= Settings->SlowFrom01)
	{
		Amount01 = FMath::Max(Amount01 * (1.0 - Settings->SlowStep01), MinAmount01);
		WaitSec = Settings->SlowStepSec;
	}
	else if (Wanted01 < Settings->SlowFrom01 * RelaxShare && Amount01 < 1.0)
	{
		constexpr double RecoverStep = 0.05;
		Amount01 = FMath::Min(Amount01 + RecoverStep, 1.0);
		WaitSec = Settings->SlowStepSec;
	}
}
