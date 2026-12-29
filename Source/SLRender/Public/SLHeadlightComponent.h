// Scheinwerfer eines Fahrzeugs: je zwei Lampen für Abblendlicht und Fernlicht.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Interfaces/SLNightLights.h"

#include "SLHeadlightComponent.generated.h"

class USLLampComponent;

/** Entsteht im Spiel, sobald ein Fahrzeug zum ersten Mal Licht macht, siehe USLNightLightSubsystem::SetHeadlights. */
UCLASS(NotBlueprintable)
class SLRENDER_API USLHeadlightComponent final : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Sockets am Mesh des Fahrzeugs, X zeigt nach vorn. Fehlen sie, sitzen die Lampen vorn an den Ecken des Fahrzeugs. */
	static const FName LeftSocket;
	static const FName RightSocket;

	USLHeadlightComponent();

	virtual void BeginPlay() override;

	void SetMode(ESLHeadlights InMode);

	ESLHeadlights GetMode() const { return Mode; }

	/** Licht beider Scheinwerfer an einer Stelle in Lux. */
	double GetLx(const FVector& Place, const FVector& Normal) const;

	const TArray<TObjectPtr<USLLampComponent>>& GetLowBeams() const { return LowBeams; }
	const TArray<TObjectPtr<USLLampComponent>>& GetHighBeams() const { return HighBeams; }

private:
	/** Lage eines Scheinwerfers im Fahrzeug, X nach vorn. */
	FTransform FindPlace(bool bLeft) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USLLampComponent>> LowBeams;

	/** Brennt zusätzlich zum Abblendlicht. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USLLampComponent>> HighBeams;

	ESLHeadlights Mode = ESLHeadlights::Off;
};
