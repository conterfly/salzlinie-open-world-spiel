#include "Events/SLEventPolicy.h"

#include "SLGameplayTags.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace
{
	FSLEventRule MakeRule(const FGameplayTag& Tag, ESLEventPriority Priority)
	{
		FSLEventRule Rule;
		Rule.Tag = Tag;
		Rule.Priority = Priority;
		return Rule;
	}
}

TArray<FSLEventRule> USLEventPolicy::GetDefaultRules()
{
	// Sofort kommt, was der Spieler im selben Bild sehen muss. Niedrig ist, was nur eine Anzeige betrifft.
	TArray<FSLEventRule> Result =
	{
		MakeRule(SLTags::Event_Time_HourChanged, ESLEventPriority::Normal),
		MakeRule(SLTags::Event_Weather_Changed, ESLEventPriority::Normal),
		MakeRule(SLTags::Event_Weather_Thunder, ESLEventPriority::Normal),
		MakeRule(SLTags::Event_Character_Switched, ESLEventPriority::Immediate),
		MakeRule(SLTags::Event_Vehicle_Entered, ESLEventPriority::Immediate),
		MakeRule(SLTags::Event_Vehicle_Exited, ESLEventPriority::Immediate),
		MakeRule(SLTags::Event_Vehicle_Impact, ESLEventPriority::Normal),
		MakeRule(SLTags::Event_Damage_Applied, ESLEventPriority::Immediate),
		MakeRule(SLTags::Event_Crime_Committed, ESLEventPriority::Normal),
		MakeRule(SLTags::Event_Crime_Witnessed, ESLEventPriority::Normal),
		MakeRule(SLTags::Event_Wanted_LevelChanged, ESLEventPriority::Normal),
		MakeRule(SLTags::Event_Law_Arrested, ESLEventPriority::Immediate),
		MakeRule(SLTags::Event_Money_Changed, ESLEventPriority::Normal),
		MakeRule(SLTags::Event_Mission_StateChanged, ESLEventPriority::Normal),
		MakeRule(SLTags::Event_Save_Completed, ESLEventPriority::Low),
		MakeRule(SLTags::Event_UI_Message, ESLEventPriority::Normal)
	};

	// Ein Auto an der Leitplanke meldet viele Aufpralle. Es zählt der schlimmste aus 0,1 s.
	for (FSLEventRule& Rule : Result)
	{
		if (Rule.Tag == SLTags::Event_Vehicle_Impact)
		{
			Rule.CoalesceSec = 0.1f;
			Rule.KeyField = TEXT("Instigator");
			Rule.RankFields = { TEXT("Damage"), TEXT("SpeedKmh") };
		}
	}
	return Result;
}

bool USLEventPolicy::IsCrime(const FGameplayTag& Tag)
{
	return Tag.MatchesTag(SLTags::Event_Crime);
}

#if WITH_EDITOR
EDataValidationResult USLEventPolicy::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FSLEventRule& Rule, const TCHAR* Problem)
	{
		Context.AddError(FText::FromString(FString::Printf(TEXT("%s: %s"), *Rule.Tag.ToString(), Problem)));
		Result = EDataValidationResult::Invalid;
	};

	for (const FSLEventRule& Rule : Rules)
	{
		if (Rule.Tag.IsValid() && Rules.FindByPredicate([&Rule](const FSLEventRule& Other) { return Other.Tag == Rule.Tag; }) != &Rule)
		{
			AddProblem(Rule, TEXT("kommt mehrfach vor"));
		}
		if (Rule.CoalesceSec > 0.0f && IsCrime(Rule.Tag))
		{
			AddProblem(Rule, TEXT("Taten duerfen nie zusammengefasst werden, CoalesceSec muss 0 sein"));
		}
		if (Rule.CoalesceSec > 0.0f && Rule.Priority == ESLEventPriority::Immediate)
		{
			AddProblem(Rule, TEXT("Immediate und Zusammenfassen schliessen sich aus"));
		}
	}
	return Result;
}
#endif
