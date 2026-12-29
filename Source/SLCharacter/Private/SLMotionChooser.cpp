#include "SLMotionChooser.h"

#include "SLLocomotionStyleDef.h"
#include "SLMotionDatabase.h"
#include "SLMotionSchema.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const USLMotionDatabase* USLMotionChooser::GetDatabase(ESLMotionLabel Label) const
{
	const TObjectPtr<const USLMotionDatabase>* const Found = Databases.FindByPredicate([Label](const USLMotionDatabase* Database)
	{
		return Database != nullptr && Database->Label == Label;
	});
	return Found != nullptr ? Found->Get() : nullptr;
}

USLMotionChooser::FResult USLMotionChooser::Choose(ESLMotionState State, FName Style, const FGameplayTag& Surface) const
{
	FResult Result;
	for (const FSLMotionChoice& Choice : Choices)
	{
		if (Choice.State != State || (!Choice.Style.IsNone() && Choice.Style != Style) || (Choice.Surface.IsValid() && Choice.Surface != Surface))
		{
			continue;
		}
		Result.ClipStyle = Choice.ClipStyle.IsNone() ? Style : Choice.ClipStyle;
		for (const ESLMotionLabel Label : Choice.Labels)
		{
			const USLMotionDatabase* const Database = GetDatabase(Label);
			if (Database != nullptr && Database->HasStyle(Result.ClipStyle))
			{
				Result.Databases.Add(Database);
			}
		}
		if (!Result.Databases.IsEmpty())
		{
			break;
		}
	}
	return Result;
}

const USLLocomotionStyleDef* USLMotionChooser::FindStyle(FName Id) const
{
	const FName FullId(*(TEXT("MotionStyle.") + Id.ToString()));
	const TObjectPtr<const USLLocomotionStyleDef>* const Found = Styles.FindByPredicate([Id, FullId](const USLLocomotionStyleDef* Style)
	{
		return Style != nullptr && (Style->Id == Id || Style->Id == FullId);
	});
	return Found != nullptr ? Found->Get() : nullptr;
}

int64 USLMotionChooser::GetSizeBytes() const
{
	int64 Bytes = Clips != nullptr ? Clips->GetSizeBytes() : 0;
	for (const USLMotionDatabase* const Database : Databases)
	{
		Bytes += Database != nullptr ? Database->GetSizeBytes() : 0;
	}
	return Bytes;
}

bool USLMotionChooser::IsReady() const
{
	return Clips != nullptr && Clips->GetFrameCount() > 0 && Schema != nullptr && Schema->IsFitted() && !Styles.IsEmpty() && Styles[0] != nullptr
		&& !Databases.IsEmpty() && !Databases.ContainsByPredicate([this](const USLMotionDatabase* Database)
		{
			return Database == nullptr || Database->GetClips() != Clips || Database->GetEntryCount() == 0;
		});
}

#if WITH_EDITOR
EDataValidationResult USLMotionChooser::IsDataValid(FDataValidationContext& Context) const
{
	// Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};
	if (!IsReady())
	{
		AddProblem(TEXT("Aufnahmen, Schema und Datenbanken passen nicht zusammen. PSD_*, PSS_* und CHT_* loeschen und Tools/CreateAssets.ps1 ausfuehren"));
		return Result;
	}
	for (const USLLocomotionStyleDef* const Style : Styles)
	{
		for (int32 State = 0; Style != nullptr && State <= static_cast<int32>(ESLMotionState::RunTurn); ++State)
		{
			if (Choose(static_cast<ESLMotionState>(State), Style->ClipStyle, FGameplayTag()).Databases.IsEmpty())
			{
				AddProblem(FString::Printf(TEXT("%s hat im Zustand %d keine Aufnahmen, siehe Choices"), *Style->Id.ToString(), State));
			}
		}
		if (Style != nullptr && !Style->ArmsClip.IsNone()
			&& !Clips->Clips.ContainsByPredicate([Style](const FSLMotionClip& Clip) { return Clip.Name == Style->ArmsClip; }))
		{
			AddProblem(FString::Printf(TEXT("%s: Aufnahme %s gibt es nicht"), *Style->Id.ToString(), *Style->ArmsClip.ToString()));
		}
	}
	return Result;
}
#endif
