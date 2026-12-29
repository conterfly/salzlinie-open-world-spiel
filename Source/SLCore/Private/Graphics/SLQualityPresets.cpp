#include "Graphics/SLQualityPresets.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FSLGraphicsOption* USLQualityPresets::FindOption(FName Option) const
{
	return Options.FindByPredicate([Option](const FSLGraphicsOption& Item) { return Item.Id == Option; });
}

const FSLGraphicsOption* USLQualityPresets::FindOption(ESLGraphicsKind Kind) const
{
	return Options.FindByPredicate([Kind](const FSLGraphicsOption& Item) { return Item.Kind == Kind; });
}

const FSLGraphicsStep* USLQualityPresets::FindStep(FName Option, FName Step) const
{
	return Steps.FindByPredicate([Option, Step](const FSLGraphicsStep& Item) { return Item.Option == Option && Item.Step == Step; });
}

TArray<const FSLGraphicsStep*> USLQualityPresets::GetSteps(FName Option) const
{
	TArray<const FSLGraphicsStep*> Found;
	for (const FSLGraphicsStep& Step : Steps)
	{
		if (Step.Option == Option)
		{
			Found.Add(&Step);
		}
	}
	return Found;
}

bool USLQualityPresets::NeedsRestart(FName Option) const
{
	for (const FSLGraphicsStep* const Step : GetSteps(Option))
	{
		if (Step->Variables.ContainsByPredicate([](const FString& Variable) { return !Variable.IsEmpty() && Variable[0] == FSLGraphicsStep::RestartMark; }))
		{
			return true;
		}
	}
	return false;
}

int32 USLQualityPresets::Repair(FChoices& Choices) const
{
	int32 FixCount = 0;
	for (auto It = Choices.CreateIterator(); It; ++It)
	{
		if (FindOption(It.Key()) == nullptr)
		{
			It.RemoveCurrent();
			++FixCount;
		}
	}
	for (const FSLGraphicsOption& Option : Options)
	{
		const FName* const Chosen = Choices.Find(Option.Id);
		if (Option.Kind != ESLGraphicsKind::Resolution && (Chosen == nullptr || FindStep(Option.Id, *Chosen) == nullptr))
		{
			Choices.Add(Option.Id, Option.DefaultStep);
			++FixCount;
		}
	}
	return FixCount;
}

void USLQualityPresets::SetPreset(ESLGraphicsPreset Preset, FChoices& Choices) const
{
	const int32 Index = static_cast<int32>(Preset);
	for (const FSLGraphicsOption& Option : Options)
	{
		if (Option.PresetSteps.IsValidIndex(Index))
		{
			Choices.Add(Option.Id, Option.PresetSteps[Index]);
		}
	}
}

ESLGraphicsPreset USLQualityPresets::FindPreset(const FChoices& Choices) const
{
	for (int32 Index = 0; Index < PresetCount && !Options.IsEmpty(); ++Index)
	{
		const bool bFits = !Options.ContainsByPredicate([&Choices, Index](const FSLGraphicsOption& Option)
		{
			const FName* const Chosen = Choices.Find(Option.Id);
			return Option.PresetSteps.IsValidIndex(Index) && (Chosen == nullptr || *Chosen != Option.PresetSteps[Index]);
		});
		if (bFits)
		{
			return static_cast<ESLGraphicsPreset>(Index);
		}
	}
	return ESLGraphicsPreset::Custom;
}

double USLQualityPresets::GetPixelFactor(const FChoices& Choices, double ScreenPixelCount) const
{
	const FSLGraphicsOption* const Scale = FindOption(ESLGraphicsKind::RenderScale);
	const FName* const Chosen = Scale != nullptr ? Choices.Find(Scale->Id) : nullptr;
	const FSLGraphicsStep* const Step = Chosen != nullptr ? FindStep(Scale->Id, *Chosen) : nullptr;
	const double ScaleFactor = Step != nullptr ? Step->SettingNumber / ReferenceScalePct : 1.0;
	return ScreenPixelCount / ReferencePixelCount * FMath::Square(ScaleFactor);
}

double USLQualityPresets::GetGpuMs(const FChoices& Choices, double ScreenPixelCount) const
{
	const double RenderFactor = GetPixelFactor(Choices, ScreenPixelCount);
	const double ScreenFactor = ScreenPixelCount / ReferencePixelCount;
	double SumMs = BaseGpuMs;
	for (const FSLGraphicsOption& Option : Options)
	{
		const FName* const Chosen = Choices.Find(Option.Id);
		if (const FSLGraphicsStep* const Step = Chosen != nullptr ? FindStep(Option.Id, *Chosen) : nullptr)
		{
			SumMs += Step->GpuMs * FMath::Lerp(1.0, Option.bScreenPixels ? ScreenFactor : RenderFactor, static_cast<double>(Option.PixelShare01));
		}
	}
	return SumMs;
}

double USLQualityPresets::GetMemoryMB(const FChoices& Choices, double ScreenPixelCount) const
{
	constexpr double PixelsPerMegapixel = 1.0e6;
	double SumMB = BaseMemoryMB + MegapixelMB * ScreenPixelCount / PixelsPerMegapixel;
	for (const TPair<FName, FName>& Choice : Choices)
	{
		const FSLGraphicsStep* const Step = FindStep(Choice.Key, Choice.Value);
		SumMB += Step != nullptr ? Step->MemoryMB : 0.0;
	}
	return SumMB;
}

int32 USLQualityPresets::FitMemory(FChoices& Choices, double ScreenPixelCount, double LimitMB) const
{
	int32 StepCount = 0;
	while (GetMemoryMB(Choices, ScreenPixelCount) > LimitMB)
	{
		const FSLGraphicsStep* Best = nullptr;
		double BestSavedMB = 0.0;
		for (const FSLGraphicsOption& Option : Options)
		{
			const FName* const Chosen = Choices.Find(Option.Id);
			const TArray<const FSLGraphicsStep*> OptionSteps = GetSteps(Option.Id);
			const int32 Index = Chosen != nullptr ? OptionSteps.IndexOfByPredicate([Chosen](const FSLGraphicsStep* Item) { return Item->Step == *Chosen; }) : INDEX_NONE;
			if (Index > 0 && !Option.PresetSteps.IsEmpty() && OptionSteps[Index]->MemoryMB - OptionSteps[Index - 1]->MemoryMB > BestSavedMB)
			{
				Best = OptionSteps[Index - 1];
				BestSavedMB = OptionSteps[Index]->MemoryMB - Best->MemoryMB;
			}
		}
		if (Best == nullptr)
		{
			break;
		}
		Choices.Add(Best->Option, Best->Step);
		++StepCount;
	}
	return StepCount;
}

#if WITH_EDITOR
EDataValidationResult USLQualityPresets::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};
	if (Options.Num() != OptionCount || Scenes.Num() != SceneCount)
	{
		AddProblem(FString::Printf(TEXT("%d Optionen statt %d, %d Szenen statt %d"), Options.Num(), OptionCount, Scenes.Num(), SceneCount));
	}

	const auto GetNames = [&AddProblem](const FSLGraphicsStep& Step)
	{
		TArray<FString> Names;
		for (const FString& Variable : Step.Variables)
		{
			FString Name;
			FString Value;
			bool bRestart = false;
			if (!FSLGraphicsStep::SplitVariable(Variable, Name, Value, bRestart))
			{
				AddProblem(FString::Printf(TEXT("%s, %s: %s ist nicht Name=Wert"), *Step.Option.ToString(), *Step.Step.ToString(), *Variable));
			}
			Names.Add(bRestart ? FString::Printf(TEXT("%c%s"), FSLGraphicsStep::RestartMark, *Name) : Name);
		}
		Names.Sort();
		return Names;
	};
	TSet<FString> Used;
	int32 RestartCount = 0;
	for (int32 Index = 0; Index < Options.Num(); ++Index)
	{
		const FSLGraphicsOption& Option = Options[Index];
		const FString Name = Option.Id.ToString();
		if (FindOption(Option.Id) != &Option)
		{
			AddProblem(FString::Printf(TEXT("%s steht zweimal in Options"), *Name));
		}
		if (Option.Kind == ESLGraphicsKind::Resolution)
		{
			continue;
		}
		RestartCount += NeedsRestart(Option.Id) ? 1 : 0;
		const TArray<const FSLGraphicsStep*> OptionSteps = GetSteps(Option.Id);
		if (OptionSteps.Num() < 2 || FindStep(Option.Id, Option.DefaultStep) == nullptr)
		{
			AddProblem(FString::Printf(TEXT("%s braucht mindestens zwei Stufen, darunter %s"), *Name, *Option.DefaultStep.ToString()));
			continue;
		}
		if (!Option.PresetSteps.IsEmpty() && Option.PresetSteps.Num() != PresetCount)
		{
			AddProblem(FString::Printf(TEXT("%s: PresetSteps braucht %d Eintraege oder keinen"), *Name, PresetCount));
		}
		for (const FName Step : Option.PresetSteps)
		{
			if (FindStep(Option.Id, Step) == nullptr)
			{
				AddProblem(FString::Printf(TEXT("%s hat keine Stufe %s"), *Name, *Step.ToString()));
			}
		}
		const TArray<FString> Names = GetNames(*OptionSteps[0]);
		if (Option.Kind == ESLGraphicsKind::Variables && Names.IsEmpty())
		{
			AddProblem(FString::Printf(TEXT("%s aendert nichts"), *Name));
		}
		for (const FString& Variable : Names)
		{
			if (Used.Contains(Variable))
			{
				AddProblem(FString::Printf(TEXT("%s: Eine andere Option setzt %s schon"), *Name, *Variable));
			}
			Used.Add(Variable);
		}
		for (const FSLGraphicsStep* const Step : OptionSteps)
		{
			if (GetNames(*Step) != Names)
			{
				AddProblem(FString::Printf(TEXT("%s, %s: Alle Stufen muessen dieselben Variablen setzen"), *Name, *Step->Step.ToString()));
			}
			if (FindStep(Option.Id, Step->Step) != Step)
			{
				AddProblem(FString::Printf(TEXT("%s, %s steht zweimal in Steps"), *Name, *Step->Step.ToString()));
			}
		}
	}
	if (RestartCount > MaxRestartCount)
	{
		AddProblem(FString::Printf(TEXT("%d Optionen brauchen einen Neustart, erlaubt sind %d"), RestartCount, MaxRestartCount));
	}
	for (const FSLGraphicsStep& Step : Steps)
	{
		if (FindOption(Step.Option) == nullptr)
		{
			AddProblem(FString::Printf(TEXT("Stufe %s gehoert zu %s, die Option gibt es nicht"), *Step.Step.ToString(), *Step.Option.ToString()));
		}
	}
	if ((SceneSec + SceneWarmUpSec) * Scenes.Num() > MaxBenchmarkSec)
	{
		AddProblem(TEXT("Die Szenen dauern zusammen laenger als MaxBenchmarkSec"));
	}
	return Result;
}
#endif
