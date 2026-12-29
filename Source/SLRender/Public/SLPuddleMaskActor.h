// Trägt eine Senkenkarte in der Karte, damit sie mit ihrer Zelle geladen und entladen wird.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "SLPuddleMaskActor.generated.h"

class USLPuddleMask;

/** Steht in der Mitte seiner Kachel. Legt USLPuddleTool an, nicht von Hand setzen. */
UCLASS(NotBlueprintable)
class SLRENDER_API ASLPuddleMaskActor final : public AActor
{
	GENERATED_BODY()

public:
	ASLPuddleMaskActor();

	USLPuddleMask& GetMask() const { return *Mask; }

#if WITH_EDITOR
	/** Die ganze Kachel, damit World Partition sie so früh lädt, wie die Karte der Pfützen sie braucht. */
	virtual void GetStreamingBounds(FBox& OutRuntimeBounds, FBox& OutEditorBounds) const override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	TObjectPtr<USLPuddleMask> Mask;
};
