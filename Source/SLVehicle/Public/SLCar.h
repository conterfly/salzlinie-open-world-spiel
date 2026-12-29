// Auto mit Türen, Klappen, Licht, Tank und Anzeigen. Welches Modell es ist, steht in USLCarModel.

#pragma once

#include "CoreMinimal.h"
#include "SLCarAnimInstance.h"
#include "SLCarNames.h"
#include "SLCarPartsComponent.h"
#include "SLVehicle.h"
#include "SLCar.generated.h"

class USLCarDashboard;
class USLCarLightsComponent;
class USLCarLookComponent;
class USLCarModel;
class USLFuelComponent;

/** Zustand für den Spielstand. Ort und Besitzer speichert USLPlaceSaveSubsystem. */
struct FSLCarSave
{
	friend FArchive& operator<<(FArchive& Ar, FSLCarSave& Save);

	double Liters = 0.0;
	double Dirt01 = 0.0;
	int32 Paint = INDEX_NONE;
	TArray<uint8> Windows;
};

UCLASS()
class SLVEHICLE_API ASLCar : public ASLVehicle
{
	GENERATED_BODY()

public:
	explicit ASLCar(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Nur für Klassenvorgaben eines Blueprints. Im Level ist es zu spät, dann stehen Räder und Körper schon. */
	void SetModel(const USLCarModel* NewModel) { Model = NewModel; }
	const USLCarModel* GetModel() const { return Model; }

	virtual void PreRegisterAllComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Kofferraum und Haube gehen vor, wenn die Figur direkt davor steht. */
	virtual bool CanInteract(AActor* Actor) const override;
	virtual void BeginInteract(AActor* Actor) override;
	virtual FText GetPrompt() const override;

	virtual FName GetDefinitionId() const override;
	virtual void AddDebugLines(TArray<FString>& OutLines) const override;

	/** Ein Schritt aller Teile, siehe USLCarSubsystem. CameraCm ist die Entfernung zur Kamera. */
	void Step(double DeltaSec, double CameraCm);

	USLCarPartsComponent& GetParts() const { return *Parts; }
	USLCarLightsComponent& GetLights() const { return *Lights; }
	USLFuelComponent& GetFuel() const { return *Fuel; }
	USLCarDashboard& GetDashboard() const { return *Dashboard; }
	USLCarLookComponent& GetLook() const { return *Look; }

	/** Bewegungen für USLCarAnimInstance. Leer ohne Automodell. */
	const TArray<FSLBoneMove>& GetBoneMoves() const { return BoneMoves; }

	/** Erkannte Knochen und Parameter des Automodells. */
	const FSLCarBones& GetBones() const { return Bones; }
	const FSLCarParams& GetParams() const { return Params; }

	FSLCarSave MakeSave() const;
	void ApplySave(const FSLCarSave& Save);

protected:
	virtual const USLVehiclePhys* FindPhys() override;
	virtual const USLSeatLayout* FindSeatLayout() override;

private:
	/** Setzt das Skeletal Mesh ein, erkennt seine Teile und passt Fahrwerte und Türen daran an. */
	void FitMesh();

	/** Klappe, vor der die Figur steht. Leer, wenn sie woanders steht oder das Auto verschlossen ist. */
	TOptional<ESLCarLid> FindLid(const AActor& Actor) const;

	UPROPERTY(EditDefaultsOnly, Category = "SL|Car")
	TObjectPtr<const USLCarModel> Model;

	UPROPERTY(VisibleAnywhere, Category = "SL|Car")
	TObjectPtr<USkeletalMeshComponent> Interior;

	UPROPERTY(VisibleAnywhere, Category = "SL|Car")
	TObjectPtr<USLCarPartsComponent> Parts;

	UPROPERTY(VisibleAnywhere, Category = "SL|Car")
	TObjectPtr<USLCarLightsComponent> Lights;

	UPROPERTY(VisibleAnywhere, Category = "SL|Car")
	TObjectPtr<USLFuelComponent> Fuel;

	UPROPERTY(VisibleAnywhere, Category = "SL|Car")
	TObjectPtr<USLCarDashboard> Dashboard;

	UPROPERTY(VisibleAnywhere, Category = "SL|Car")
	TObjectPtr<USLCarLookComponent> Look;

	/** An das Automodell angepasste Kopien. */
	UPROPERTY(Transient)
	TObjectPtr<USLVehiclePhys> FittedPhys;

	UPROPERTY(Transient)
	TObjectPtr<USLSeatLayout> FittedSeats;

	FSLCarBones Bones;
	FSLCarParams Params;
	TArray<FSLBoneMove> BoneMoves;
};
