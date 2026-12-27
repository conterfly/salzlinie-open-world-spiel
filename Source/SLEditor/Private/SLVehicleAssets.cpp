#include "SLVehicleAssets.h"

#include "SLTireCurve.h"
#include "SLVehicle.h"
#include "SLVehiclePhys.h"

bool FSLVehicleAssets::Build(FObjectSource Source, FBlueprintSource BlueprintSource)
{
	// Die Standardwerte beider Klassen sind die Referenz-Limousine, hier fehlt nur der Verweis auf den Reifen.
	bool bIsNew = false;
	const USLTireCurve* const TireCurve = Cast<USLTireCurve>(Source(USLTireCurve::StaticClass(), TEXT("DA_TireCurve_Road"), bIsNew));
	USLVehiclePhys* const Phys = Cast<USLVehiclePhys>(Source(USLVehiclePhys::StaticClass(), TEXT("DA_VehiclePhys_Limousine"), bIsNew));
	if (TireCurve == nullptr || Phys == nullptr)
	{
		return false;
	}
	if (bIsNew)
	{
		Phys->TireCurve = TireCurve;
	}
	return BlueprintSource(ASLVehicle::StaticClass(), TEXT("BP_Vehicle_Limousine")) != nullptr;
}
