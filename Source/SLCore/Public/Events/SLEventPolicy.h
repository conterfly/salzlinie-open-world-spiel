// Regeln für eingereihte Ereignisse. Asset: /Game/SL/Core/005_Ereignisse/DA_EventPolicy

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Events/SLEventRule.h"

#include "SLEventPolicy.generated.h"

UCLASS(BlueprintType)
class SLCORE_API USLEventPolicy : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Eine Zeile je Ereignis aus Master 4.3 und je weiterem Tag aus SLGameplayTags.h. */
	static TArray<FSLEventRule> GetDefaultRules();

	/** true für alles unter SL.Event.Crime. Taten werden nie zusammengefasst, auch wenn es in einer Zeile steht. */
	static bool IsCrime(const FGameplayTag& Tag);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** Tags ohne Zeile gelten als Normal und werden nicht zusammengefasst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event", meta = (SLRequired, TitleProperty = "Tag"))
	TArray<FSLEventRule> Rules;

	/** Rechenzeit zum Zustellen je Bild. Der Rest wartet auf das nächste Bild. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event", meta = (ClampMin = "0.01", ClampMax = "2", Units = "ms"))
	float FrameBudgetMs = 0.15f;

	/** Länger wartet ein Ereignis der Stufe Low nicht. Danach geht es vor Normal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event", meta = (ClampMin = "1", ClampMax = "60"))
	int32 LowMaxFrameCount = 10;

	/** So viele Ereignisse dürfen einander auslösen. Mehr ist eine Endlosschleife und wird gemeldet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event", meta = (ClampMin = "2", ClampMax = "64"))
	int32 MaxChainCount = 8;

	/** So viele Ereignisse merkt sich das Protokoll. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event", meta = (ClampMin = "100", ClampMax = "50000"))
	int32 LogEntryCount = 10000;
};
