// Wählt nach Zustand, Gangart und Untergrund, in welchen Datenbanken gesucht wird. CHT_Locomotion hält damit alles zusammen,
// was eine Figur zum Laufen braucht.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SLMotionClips.h"

#include "SLMotionChooser.generated.h"

class USLLocomotionStyleDef;
class USLMotionDatabase;
class USLMotionSchema;

/** Was die Figur gleich tun wird. */
UENUM(BlueprintType)
enum class ESLMotionState : uint8
{
	/** Ruhig stehen */
	Stand,
	/** Anhalten */
	Stop,
	Walk,
	Jog,
	Sprint,
	/** Deutliche Drehung in der nächsten Sekunde, im Stand oder Gehen */
	Turn,
	/** Dasselbe im Lauf */
	RunTurn
};

/** Zeile der Auswahl. Die erste passende gilt. */
USTRUCT(BlueprintType)
struct FSLMotionChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion")
	ESLMotionState State = ESLMotionState::Walk;

	/** ClipStyle der Gangart. Leer = jede. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion")
	FName Style;

	/** Leer = jeder Untergrund. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (Categories = "SL.Surface"))
	FGameplayTag Surface;

	/** Datenbanken, in denen gesucht wird. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion")
	TArray<ESLMotionLabel> Labels;

	/** Aufnahmen einer anderen Gangart. Leer = die eigenen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion")
	FName ClipStyle;
};

UCLASS(BlueprintType)
class SLCHARACTER_API USLMotionChooser : public UDataAsset
{
	GENERATED_BODY()

public:
	struct FResult
	{
		TArray<const USLMotionDatabase*, TInlineAllocator<4>> Databases;
		FName ClipStyle;
	};

	/** Ohne passende Zeile bleibt die Liste leer. Zeilen ohne Aufnahmen für diese Gangart werden übersprungen. */
	FResult Choose(ESLMotionState State, FName Style, const FGameplayTag& Surface) const;

	const USLMotionDatabase* GetDatabase(ESLMotionLabel Label) const;

	/** Id wie MotionStyle.Drunk oder nur Drunk. nullptr, wenn es sie nicht gibt. */
	const USLLocomotionStyleDef* FindStyle(FName Id) const;

	/** Bilder und Merkmale im Arbeitsspeicher. */
	int64 GetSizeBytes() const;

	/** true, wenn Aufnahmen, Schema und Datenbanken zusammenpassen. */
	bool IsReady() const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (SLRequired))
	TObjectPtr<const USLMotionClips> Clips;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (SLRequired))
	TObjectPtr<const USLMotionSchema> Schema;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (SLRequired))
	TArray<TObjectPtr<const USLMotionDatabase>> Databases;

	/** Die erste gilt für alle Figuren ohne eigene Gangart. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (SLRequired))
	TArray<TObjectPtr<const USLLocomotionStyleDef>> Styles;

	/** Aus SourceData/034_Motion-Matching/SLMotionChoices.csv. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Motion", meta = (SLRequired))
	TArray<FSLMotionChoice> Choices;
};
