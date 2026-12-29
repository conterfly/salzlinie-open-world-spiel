#include "SLCarAssets.h"
#include "Engine/Blueprint.h"
#include "Misc/Paths.h"
#include "SLAssetWriter.h"
#include "SLCar.h"
#include "SLCarModel.h"
#include "SLCarPaintSet.h"
#include "SLCsvObjects.h"
#include "SLCsvStructList.h"
#include "SLLog.h"
#include "SLTireCurve.h"
#include "SLVehicleAssets.h"
#include "SLVehiclePhys.h"

namespace
{
	/** Reifen einer Fahrzeugklasse. Limousinen fahren auf DA_TireCurve_Road aus Modul 041. */
	const TCHAR* GetCarTireName(ESLCarClass CarClass)
	{
		switch (CarClass)
		{
		case ESLCarClass::Compact:
			return TEXT("Compact");
		case ESLCarClass::OffRoad:
			return TEXT("Terrain");
		case ESLCarClass::Van:
			return TEXT("Van");
		case ESLCarClass::Sports:
			return TEXT("Sport");
		default:
			return TEXT("Road");
		}
	}

	FString GetCarTable(const UClass& Class)
	{
		return FPaths::ProjectDir() / FSLCarAssets::GetSourceFolder() / Class.GetName() + TEXT(".csv");
	}
}

bool FSLCarAssets::Build(FObjectSource Source, FBlueprintSource BlueprintSource)
{
	FSLCsvObjects PhysTable;
	FSLCsvObjects TireTable;
	FSLCsvObjects ModelTable;
	if (!PhysTable.Read(GetCarTable(*USLVehiclePhys::StaticClass()), *USLVehiclePhys::StaticClass())
		|| !TireTable.Read(GetCarTable(*USLTireCurve::StaticClass()), *USLTireCurve::StaticClass())
		|| !ModelTable.Read(GetCarTable(*USLCarModel::StaticClass()), *USLCarModel::StaticClass()))
	{
		return false;
	}

	bool bIsNew = false;
	auto* const PaintSet = Cast<USLCarPaintSet>(Source(USLCarPaintSet::StaticClass(), TEXT("DA_CarPaints"), bIsNew));
	if (PaintSet == nullptr || (bIsNew && !FSLCsvStructList::ReadFile(GetCarTable(*USLCarPaintSet::StaticClass()), *PaintSet, GET_MEMBER_NAME_CHECKED(USLCarPaintSet, Paints))))
	{
		return false;
	}

	TMap<FString, const USLTireCurve*> Tires;
	Tires.Add(TEXT("Road"), Cast<USLTireCurve>(FSLAssetWriter::Load(FSLVehicleAssets::GetFolder() / TEXT("DA_TireCurve_Road"), USLTireCurve::StaticClass())));
	for (const FString& Name : TireTable.GetNames())
	{
		auto* const Tire = Cast<USLTireCurve>(Source(USLTireCurve::StaticClass(), TEXT("DA_TireCurve_") + Name, bIsNew));
		if (Tire == nullptr || (bIsNew && !TireTable.Fill(Name, *Tire)))
		{
			return false;
		}
		Tires.Add(Name, Tire);
	}

	for (const FString& Name : ModelTable.GetNames())
	{
		bool bIsNewPhys = false;
		auto* const Phys = Cast<USLVehiclePhys>(Source(USLVehiclePhys::StaticClass(), TEXT("DA_VehiclePhys_") + Name, bIsNewPhys));
		auto* const Model = Cast<USLCarModel>(Source(USLCarModel::StaticClass(), TEXT("DA_Car_") + Name, bIsNew));
		auto* const Blueprint = Cast<UBlueprint>(BlueprintSource(ASLCar::StaticClass(), TEXT("BP_Car_") + Name));
		if (Phys == nullptr || Model == nullptr || Blueprint == nullptr || Blueprint->GeneratedClass == nullptr)
		{
			return false;
		}
		if (bIsNew)
		{
			if (!ModelTable.Fill(Name, *Model))
			{
				return false;
			}
			Model->VehicleId = FName(TEXT("Vehicle.") + Name);
			Model->Phys = Phys;
			Model->Paints = PaintSet;
		}
		if (bIsNewPhys)
		{
			const USLTireCurve* const Tire = Tires.FindRef(GetCarTireName(Model->CarClass));
			if (Tire == nullptr || !PhysTable.Fill(Name, *Phys))
			{
				UE_LOG(LogSLEditor, Error, TEXT("DA_VehiclePhys_%s laesst sich nicht fuellen, Reifen: %s"), *Name, GetCarTireName(Model->CarClass));
				return false;
			}
			Phys->TireCurve = Tire;
		}
		// Nur einen leeren Blueprint füllen, eigene Änderungen bleiben.
		auto* const Defaults = CastChecked<ASLCar>(Blueprint->GeneratedClass->GetDefaultObject());
		if (Defaults->GetModel() == nullptr)
		{
			Defaults->SetModel(Model);
			Blueprint->MarkPackageDirty();
		}
	}
	return true;
}
