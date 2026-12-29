#include "SLCarLookComponent.h"
#include "Components/MeshComponent.h"
#include "GameFramework/Actor.h"
#include "Interfaces/SLWeather.h"
#include "Math/RandomStream.h"
#include "SLCarModel.h"
#include "SLCarPaintSet.h"
#include "SLServices.h"
#include "SLTypes.h"
#include "SLVehicleMovement.h"
#include "SLVehicleUnits.h"

namespace
{
	/** Schmutz je Kilometer, 1 = ganz verdreckt. Sauberer Asphalt braucht Wochen, eine Matschpiste wenige Kilometer. */
	constexpr double AsphaltPerKm = 0.004;
	constexpr double DustPerKm = 0.08;
	constexpr double MudPerKm = 0.25;
	/** Nasser Boden ab dieser Feuchte ist Matsch, wenn er nachgibt. */
	constexpr double MudMoisturePct = 60.0;

	/** Sandsturm: nach so vielen Minuten ist das ganze Auto staubig. */
	constexpr double SandstormMin = 6.0;

	/** Regen wäscht den losen Schmutz ab, ein Rest bleibt. Starker Regen braucht dafür so viele Minuten. */
	constexpr double RainRest01 = 0.25;
	constexpr double HeavyRainMmH = 10.0;
	constexpr double HeavyRainMin = 8.0;

	/** Kleinere Änderungen sieht niemand. */
	constexpr double DirtStep01 = 0.01;
	constexpr double SecPerMin = 60.0;
	constexpr double MPerKm = 1000.0;
}

USLCarLookComponent::USLCarLookComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USLCarLookComponent::Setup(const USLCarModel& NewModel, const FSLCarParams& NewParams, const USLVehicleMovement& NewMovement, UMeshComponent& NewMesh, uint32 Seed)
{
	Model = &NewModel;
	Params = NewParams;
	Movement = &NewMovement;
	Mesh = &NewMesh;

	const FRandomStream Random(static_cast<int32>(Seed));
	const double Roll01 = Random.FRand();
	SetPaint(Model->Paints != nullptr ? Model->Paints->Choose(Model->CarClass, Roll01) : INDEX_NONE);
	// Die meisten Autos sind fast sauber, wenige richtig dreckig.
	constexpr double MostDirt01 = 0.7;
	SetDirt01(FMath::Cube(Random.FRand()) * MostDirt01);
}

void USLCarLookComponent::SetPaint(int32 NewPaint)
{
	Paint = INDEX_NONE;
	if (Model->Paints != nullptr && Model->Paints->Paints.IsValidIndex(NewPaint))
	{
		Paint = NewPaint;
		for (const FName Name : Params.Paint)
		{
			Mesh->SetColorParameterValueOnMaterials(Name, Model->Paints->Paints[Paint].Color);
		}
	}
}

void USLCarLookComponent::SetDirt01(double NewDirt01)
{
	Dirt01 = FMath::Clamp(NewDirt01, 0.0, 1.0);
	if (FMath::Abs(Dirt01 - ShownDirt01) >= DirtStep01)
	{
		ShownDirt01 = Dirt01;
		for (const FName Name : Params.Dirt)
		{
			Mesh->SetScalarParameterValueOnMaterials(Name, static_cast<float>(Dirt01));
		}
	}
}

void USLCarLookComponent::Step(double DeltaSec)
{
	if (Movement == nullptr)
	{
		return;
	}
	const double Km = GetOwner()->GetVelocity().Size() / SLVehicleUnits::CmPerM / MPerKm * DeltaSec;
	const FSLSurfaceState& Ground = Movement->GetSurface(0);
	const double Mud01 = Ground.SoftDepthCm > 0.0f && Ground.MoisturePct > MudMoisturePct ? 1.0 : 0.0;
	double NewDirt01 = Dirt01 + Km * (AsphaltPerKm + DustPerKm * Ground.Dust01 + MudPerKm * Mud01);

	const FSLWeatherState Weather = USLServices::Find<ISLWeather>(this)->GetWeather();
	if (Weather.Current == ESLWeather::Sandstorm)
	{
		NewDirt01 += DeltaSec / (SandstormMin * SecPerMin);
	}
	if (Weather.RainMmH > 0.0f && NewDirt01 > RainRest01)
	{
		const double Wash01 = FMath::Min(Weather.RainMmH / HeavyRainMmH, 1.0) * DeltaSec / (HeavyRainMin * SecPerMin);
		NewDirt01 = FMath::Max(NewDirt01 - Wash01, RainRest01);
	}
	SetDirt01(NewDirt01);
}
