#include "SLRoadSettings.h"

#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLLog.h"
#include "SLTrafficLight.h"

FSLRoadRules USLRoadSettings::MakeRules() const
{
	FSLRoadRules Rules;
	Rules.CornerRadiusCm = CornerRadiusM * 100.0;
	Rules.MinTurnRadiusCm = MinTurnRadiusM * 100.0;
	Rules.ThroatCm = ThroatLengthM * 100.0;
	Rules.RowCm = RowLengthM * 100.0;
	Rules.ChordErrorCm = ChordErrorCm;
	Rules.LaneErrorCm = LaneErrorCm;
	Rules.GreenSec = GreenSec;
	Rules.YellowSec = YellowSec;
	Rules.AllRedSec = AllRedSec;
	Rules.LightDelaySec = LightDelaySec;
	Rules.TurnDelaySec = TurnDelaySec;
	Rules.TurnSpeedKmh = TurnSpeedKmh;
	return Rules;
}

UMaterialInterface* USLRoadSettings::FindMaterial(FName Slot) const
{
	const TObjectPtr<UMaterialInterface>* const Found = Materials.Find(Slot);
	if (Found == nullptr || *Found == nullptr)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("DA_RoadSettings hat kein Material fuer %s"), *Slot.ToString());
		return nullptr;
	}
	return *Found;
}

UPhysicalMaterial* USLRoadSettings::FindPhysicalMaterial(FName Surface) const
{
	const TObjectPtr<UPhysicalMaterial>* const Found = PhysicalMaterials.Find(Surface);
	if (Found == nullptr || *Found == nullptr)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("DA_RoadSettings hat kein Physikmaterial fuer %s"), *Surface.ToString());
		return nullptr;
	}
	return *Found;
}
