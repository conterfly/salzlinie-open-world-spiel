// Sitze und Türen eines Fahrzeugs: wer sitzt wo, wie weit steht welche Tür offen, wem gehört das Auto.
// Alle Orte in cm vom Nullpunkt des Fahrzeugs aus.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "UObject/ObjectPtr.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "SLVehicleSeatComponent.generated.h"

class USkeletalMeshComponent;
class USLSeatLayout;

/** Eine Tür steht in einem neuen Winkel. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FSLDoorMoved, int32 /*Door*/, double /*AngleDeg*/);

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLVehicleSeatComponent final : public UActorComponent
{
	GENERATED_BODY()

public:
	USLVehicleSeatComponent();

	/** Mesh darf nullptr sein, dann gelten nur die Orte aus dem Layout. */
	void Setup(const USLSeatLayout& NewLayout, const USkeletalMeshComponent* NewMesh);

	const USLSeatLayout& GetLayout() const { return *Layout; }

	// ---- Orte, mit Sockets im Skeletal Mesh aus diesen, sonst aus dem Layout ----

	/** Türgriff bei geschlossener Tür. */
	FVector GetHandleCm(int32 Door) const;

	/** Mitte zwischen den Hüftgelenken der sitzenden Figur. */
	FVector GetHipsCm(int32 Seat) const;

	/** Mitte zwischen beiden Sohlen. */
	FVector GetFeetCm(int32 Seat) const;

	/** Hand am Lenkrad, wenn es um diesen Winkel nach rechts gedreht ist. Seite 0 ist links. */
	FVector GetSteeringHandCm(int32 Side, double WheelDeg) const;

	/** Lenkrad in Geradeausstellung: X zeigt entlang der Lenksäule nach vorn, Y nach rechts. */
	FTransform GetSteeringWheelCm() const;

	// ---- Türen ----

	/** 0 ist zu. Für ABP_Vehicle, das damit den Türknochen dreht. */
	UFUNCTION(BlueprintPure, Category = "SL|Seats")
	float GetDoorDeg(int32 Door) const;

	/** Stellt die Tür in diesen Winkel. Ein laufendes Zufallen endet. */
	void SetDoorDeg(int32 Door, double AngleDeg);

	/** Lässt die Tür von selbst zufallen. */
	void ShutDoor(int32 Door);

	FSLDoorMoved OnDoorMoved;

	// ---- Insassen ----

	/** nullptr, wenn der Platz frei ist. */
	AActor* GetOccupant(int32 Seat) const;

	/** false, wenn dort schon jemand anderes sitzt. */
	bool Occupy(int32 Seat, AActor& Occupant);

	/** Gibt alle Plätze dieser Figur frei. */
	void Vacate(const AActor& Occupant);

	// ---- Besitz ----

	/** Verkehr (094) und Händler (046) melden hier Autos an, die der Spielfigur nicht gehören. Danach sind sie verschlossen. */
	void SetForeign(bool bNewForeign);
	bool IsForeign() const { return bForeign; }

	/** true, bis jemand das fremde Auto aufbricht. */
	bool IsLocked() const { return bForeign && !bForced; }
	void ForceOpen() { bForced = true; }

	/** Zustand aus einem Spielstand. */
	void RestoreOwnership(bool bNewForeign, bool bNewForced)
	{
		bForeign = bNewForeign;
		bForced = bNewForced;
	}

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Ort des Sockets, sonst Fallback. */
	FVector GetSocketCm(FName Socket, const FVector& Fallback) const;

	struct FDoor
	{
		double AngleDeg = 0.0;
		bool bShutting = false;
	};

	UPROPERTY(Transient)
	TObjectPtr<const USLSeatLayout> Layout;

	UPROPERTY(Transient)
	TObjectPtr<const USkeletalMeshComponent> Mesh;

	/** Gehört dieses Auto schon beim Laden des Levels jemand anderem? */
	UPROPERTY(EditAnywhere, Category = "SL|Seats")
	bool bForeign = false;

	bool bForced = false;

	TArray<FDoor, TInlineAllocator<4>> Doors;
	TArray<TWeakObjectPtr<AActor>, TInlineAllocator<4>> Occupants;
};
