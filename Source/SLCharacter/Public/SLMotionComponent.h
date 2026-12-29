// Gangart einer Figur und Zugang zu den Aufnahmen aus CHT_Locomotion. Lädt sie im Hintergrund und rechnet entfernte Figuren seltener.
// Abgespielt wird in USLMotionMatchingAnimInstance oder, ohne Skelett, in USLPlaceholderBody.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SLMovementTypes.h"
#include "UObject/SoftObjectPtr.h"

#include "SLMotionComponent.generated.h"

class ACharacter;
class USLLocomotionStyleDef;
class USLMotionChooser;
class USLTrajectoryComponent;
struct FSLMotionInput;
struct FStreamableHandle;

UCLASS(Config = Game, ClassGroup = "SL")
class SLCHARACTER_API USLMotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USLMotionComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** NewTrajectory liefert den Weg der Figur. Alles in NewParts rechnet in der Ferne seltener. */
	void Setup(USLTrajectoryComponent& NewTrajectory, const TArray<UActorComponent*>& NewParts);

	/** Wartet auf die Aufnahmen, z. B. in Tests. Im Spiel laufen die Figuren bis dahin mit FSLStepCycle. */
	void FinishLoading();

	/** true, sobald sich die Figur nach den Aufnahmen bewegen kann. */
	bool IsReady() const;

	const USLMotionChooser* GetMotion() const { return Motion; }

	/** Name wie in SLLocomotionStyleDef.csv, z. B. Drunk. false, wenn es ihn nicht gibt. Vor dem Laden merkt sie sich ihn. */
	bool SetStyle(FName Id);

	/** nullptr, solange nichts geladen ist. */
	const USLLocomotionStyleDef* GetStyle() const { return Style; }

	/** Faktor der Gangart auf das Tempo. */
	float GetSpeedFactor(ESLGait Gait) const;

	/** Füllt alles für ein Bild und schreibt den Weg fort. Nur im Game Thread und höchstens einmal je Bild. */
	void MakeInput(double DeltaTime, double LegFactor, FSLMotionInput& OutInput);

	/** So oft je Sekunde rechnet die Figur gerade. 0 = in jedem Bild. */
	float GetRateHz() const { return RateHz; }

private:
	void HandleLoaded();
	void SetMotion(const USLMotionChooser* NewMotion);

	/** Entfernung zur nächsten Kamera eines Spielers. */
	double GetCameraDistanceCm(const ACharacter& Character) const;

	void SetRate(float NewRateHz);

	/** Aus DefaultGame.ini: CHT_Locomotion. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "SL|Motion")
	TSoftObjectPtr<USLMotionChooser> MotionAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLMotionChooser> Motion;

	UPROPERTY(Transient)
	TObjectPtr<const USLLocomotionStyleDef> Style;

	UPROPERTY(Transient)
	TObjectPtr<USLTrajectoryComponent> Trajectory;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UActorComponent>> Parts;

	TSharedPtr<FStreamableHandle> LoadHandle;

	/** Gewünschte Gangart. Leer = die erste aus Motion. */
	FName StyleId;

	float RateHz = 0.0f;
};
