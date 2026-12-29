#include "SLCarDashboard.h"
#include "Components/MeshComponent.h"
#include "SLCarModel.h"
#include "SLCarPartsComponent.h"
#include "SLTypes.h"

namespace
{
	/** Trägheit der Nadeln. Der Tacho hat keine, er soll auf 1 km/h stimmen. */
	constexpr double RpmNeedleSec = 0.05;
	constexpr double FuelNeedleSec = 0.6;

	double Follow(double Shown, double Target, double DeltaSec, double ResponseSec)
	{
		return FMath::Lerp(Shown, Target, 1.0 - FMath::Exp(-DeltaSec / ResponseSec));
	}
}

USLCarDashboard::USLCarDashboard()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USLCarDashboard::Setup(const USLCarModel& NewModel, const FSLCarBones& NewBones, const FSLCarParams& NewParams, UMeshComponent& NewMesh)
{
	Model = &NewModel;
	Bones = NewBones;
	Params = NewParams;
	Mesh = &NewMesh;
}

void USLCarDashboard::Step(double DeltaSec, const FSLVehicleState& State, bool bIgnition)
{
	if (Model == nullptr)
	{
		return;
	}
	ShownKmh = State.SpeedKmh;
	ShownRpm = Follow(ShownRpm, bIgnition ? State.EngineRpm : 0.0, DeltaSec, RpmNeedleSec);
	ShownFuel01 = Follow(ShownFuel01, bIgnition ? State.Fuel01 : 0.0, DeltaSec, FuelNeedleSec);

	const auto Show = [this](const TArray<FName>& Names, double Value)
	{
		for (const FName Name : Names)
		{
			Mesh->SetScalarParameterValueOnMaterials(Name, static_cast<float>(Value));
		}
	};
	Show(Params.Speed, ShownKmh * Model->SpeedParamPerKmh);
	Show(Params.Rpm, ShownRpm * Model->RpmParamPerRpm);
	Show(Params.Fuel, ShownFuel01);
}

void USLCarDashboard::AddMoves(const USLCarPartsComponent& Parts, TArray<FSLBoneMove>& OutMoves) const
{
	Parts.AddNeedle(Bones.SpeedNeedle, ShownKmh * Model->SpeedDegPerKmh, OutMoves);
	Parts.AddNeedle(Bones.RpmNeedle, ShownRpm * Model->RpmDegPerRpm, OutMoves);
	Parts.AddNeedle(Bones.FuelNeedle, ShownFuel01 * Model->FuelFullDeg, OutMoves);
}
