// Bewegliche Teile eines Autos: Haube, Kofferraum und Scheiben. Die Türen stellt USLVehicleSeatComponent.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SLCarAnimInstance.h"
#include "SLCarNames.h"
#include "SLCarPartsComponent.generated.h"

class USLCarModel;
class USLVehicleMovement;
class USLVehicleSeatComponent;

UENUM(BlueprintType)
enum class ESLCarLid : uint8
{
	Hood,
	Trunk
};

UENUM(BlueprintType)
enum class ESLCarWindow : uint8
{
	Closed,
	Open,
	/** Gesprungen, hält aber noch. */
	Cracked,
	/** Weg. Kommt erst in der Werkstatt wieder. */
	Broken
};

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLCarPartsComponent final : public UActorComponent
{
	GENERATED_BODY()

public:
	USLCarPartsComponent();

	void Setup(const USLCarModel& NewModel, const FSLCarBones& NewBones, const USLVehicleSeatComponent& NewSeats, const USLVehicleMovement& NewMovement);

	void Step(double DeltaSec);

	/** Öffnet oder schließt. Die Klappe braucht dafür knapp eine Sekunde. */
	void SetLidOpen(ESLCarLid Lid, bool bOpen);
	bool IsLidOpen(ESLCarLid Lid) const { return GetLid(Lid).bOpen; }

	/** 0 = zu, 1 = ganz offen. */
	double GetLid01(ESLCarLid Lid) const { return GetLid(Lid).Open01; }

	/** Scheibe in der Tür mit dieser Nummer im Sitzplan. Eine zerbrochene Scheibe wird nur mit RepairWindows wieder heil. */
	void SetWindow(int32 Door, ESLCarWindow State);
	ESLCarWindow GetWindow(int32 Door) const { return Windows[Door].State; }
	int32 GetWindowCount() const { return Windows.Num(); }
	void RepairWindows();

	/** Alle Teile samt Rädern und Lenkrad, in den Achsen des Skeletal Mesh. Ohne passenden Knochen fehlt das Teil. */
	void AddMoves(TArray<FSLBoneMove>& OutMoves) const;

	/** Dreht eine Nadel vor dem Fahrer nach rechts. */
	void AddNeedle(FName Bone, double AngleDeg, TArray<FSLBoneMove>& OutMoves) const;

private:
	struct FLid
	{
		bool bOpen = false;
		double Open01 = 0.0;
	};

	struct FWindow
	{
		ESLCarWindow State = ESLCarWindow::Closed;
		double Down01 = 0.0;
	};

	const FLid& GetLid(ESLCarLid Lid) const { return Lids[static_cast<int32>(Lid)]; }

	/** Rechnet Achsen des Fahrzeugs in die des Mesh um. */
	void AddMove(FName Bone, const FQuat& Turn, const FVector& ShiftCm, bool bHidden, TArray<FSLBoneMove>& OutMoves) const;

	UPROPERTY(Transient)
	TObjectPtr<const USLCarModel> Model;

	UPROPERTY(Transient)
	TObjectPtr<const USLVehicleSeatComponent> Seats;

	UPROPERTY(Transient)
	TObjectPtr<const USLVehicleMovement> Movement;

	FSLCarBones Bones;
	FLid Lids[2];
	TArray<FWindow, TInlineAllocator<4>> Windows;
};
