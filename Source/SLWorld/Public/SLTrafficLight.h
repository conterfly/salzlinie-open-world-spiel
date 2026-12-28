// Ampel an einem Arm einer Kreuzung. Zeigt, was das Straßennetz sagt, und rechnet selbst nichts.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "SLRoadTypes.h"

#include "SLTrafficLight.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;
class USLRoadSettings;

/** Kein Tick: Ein Timer weckt die Ampel genau beim nächsten Wechsel. Pivot ist der Fuß des Masts, +X zeigt zu den wartenden Autos. */
UCLASS()
class SLWORLD_API ASLTrafficLight : public AActor
{
	GENERATED_BODY()

public:
	/** Lampen von oben nach unten: Rot, Gelb, Grün. */
	static constexpr int32 LampCount = 3;

	/** Mitte einer Lampe, vom Fuß des Masts aus. Das Gehäuse in SM_TrafficLight ist danach gebaut. */
	static FVector GetLampPlace(int32 Lamp) { return FVector(16.0, 0.0, 330.0 - 30.0 * Lamp); }

	ASLTrafficLight();

	virtual void BeginPlay() override;

	/** Aussehen und Zuordnung, nur im Editor beim Bau der Kreuzung. */
	void SetUp(const FGuid& InJunctionId, int32 InArm, const USLRoadSettings& Settings);

	int32 GetArm() const { return Arm; }
	const FGuid& GetJunctionId() const { return JunctionId; }

	/** Was die Lampen gerade zeigen. */
	ESLSignal GetShownSignal() const { return Shown; }

private:
	/** Fragt das Netz und stellt den Timer auf den nächsten Wechsel. */
	void Refresh();
	void Show(ESLSignal Signal);

	UPROPERTY(VisibleAnywhere, Category = "SL|Light")
	TObjectPtr<UStaticMeshComponent> Pole;

	/** Rot, Gelb, Grün. */
	UPROPERTY(VisibleAnywhere, Category = "SL|Light")
	TArray<TObjectPtr<UStaticMeshComponent>> Lamps;

	UPROPERTY(VisibleAnywhere, Category = "SL|Light")
	FGuid JunctionId;

	/** Stelle in FSLJunctionRecord::Arms. */
	UPROPERTY(VisibleAnywhere, Category = "SL|Light")
	int32 Arm = 0;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> LitMaterials;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DarkMaterial;

	FTimerHandle ChangeTimer;
	ESLSignal Shown = ESLSignal::None;
};
