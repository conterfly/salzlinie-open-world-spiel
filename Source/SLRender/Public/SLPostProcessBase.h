// Grundeinstellung von Lumen und Belichtung für die ganze Karte. Genau einmal je Karte.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "SLPostProcessBase.generated.h"

class UPostProcessComponent;

/**
 * Setzt nur die Werte aus DA_LightSettings. Alle anderen Einstellungen der Komponente bleiben, wie sie sind,
 * z. B. Speed Up und Speed Down aus Modul 029.
 */
UCLASS()
class SLRENDER_API ASLPostProcessBase : public AActor
{
	GENERATED_BODY()

public:
	ASLPostProcessBase();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPostProcessComponent& GetPostProcess() const { return *PostProcess; }

protected:
	virtual void BeginPlay() override;

private:
	void ApplySettings();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPostProcessComponent> PostProcess;
};
