#include "SLRoadAssets.h"

#include "Engine/Blueprint.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceConstant.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLAssetWriter.h"
#include "SLBuildingAssets.h"
#include "SLJunction.h"
#include "SLLog.h"
#include "SLMaterialAssets.h"
#include "SLMaterialParams.h"
#include "SLMeshShape.h"
#include "SLRoadMeshBuilder.h"
#include "SLRoadSettings.h"
#include "SLRoadSpline.h"
#include "SLRoadType.h"
#include "SLStaticMeshWriter.h"
#include "SLTerrainAssets.h"
#include "SLTrafficLight.h"

namespace
{
	// Mast und Gehäuse der Ampel
	constexpr double PoleRadiusCm = 6.0;
	constexpr double PoleBuriedCm = 10.0;
	constexpr double BoxHalfWidthCm = 16.0;
	constexpr double BoxBackCm = 10.0;
	constexpr double BoxMarginCm = 18.0;
	constexpr double LensRadiusCm = 10.5;
	constexpr double LensDepthCm = 2.0;
	constexpr int32 PoleCornerCount = 8;
	constexpr int32 LensCornerCount = 16;

	const TCHAR* const PoleSlot = TEXT("Metal");
	const TCHAR* const DarkSlot = TEXT("Lamp_Off");
	const TCHAR* const RedSlot = TEXT("Lamp_Red");

	/** Farbe und Leuchtdichte einer Lampe. */
	struct FLamp
	{
		const TCHAR* Slot;
		FColor Color;

		/** In cd/m². Eine Linse von 20 cm mit 250 cd hat rund 8000. */
		float Brightness;
	};

	// Kein Kanal unter 45 oder über 240, das ist der erlaubte Bereich für Grundfarben (SL.Render.025.AlbedoRange).
	const FLamp LampLooks[] =
	{
		{ RedSlot, FColor(240, 52, 45), 8000.0f }, { TEXT("Lamp_Yellow"), FColor(240, 165, 45), 8000.0f },
		{ TEXT("Lamp_Green"), FColor(45, 230, 130), 8000.0f }, { DarkSlot, FColor(45, 48, 48), 0.0f }
	};

	/** Materialplatz der Straßen und die Instanz von Modul 013, die dort liegt. */
	const TPair<const TCHAR*, const TCHAR*> SharedMaterials[] =
	{
		{ TEXT("Asphalt"), TEXT("MI_Asphalt") }, { TEXT("Paving"), TEXT("MI_Yard") }, { TEXT("Marking"), TEXT("MI_Marking") },
		{ TEXT("Curb"), TEXT("MI_Curb") }, { TEXT("Sidewalk"), TEXT("MI_Sidewalk") }, { TEXT("Rail"), TEXT("MI_Metal") }, { PoleSlot, TEXT("MI_Metal") }
	};

	/** Belag und Physical Material von Modul 009. */
	const TPair<const TCHAR*, const TCHAR*> SharedSurfaces[] =
	{
		{ TEXT("Asphalt"), TEXT("PM_Asphalt") }, { TEXT("Paving"), TEXT("PM_Cobble") }, { TEXT("Dirt"), TEXT("PM_Dirt") }, { TEXT("Sidewalk"), TEXT("PM_Concrete") }
	};

	using FMaterialMap = TMap<FName, TObjectPtr<UMaterialInterface>>;

	UPhysicalMaterial* LoadPhysicalMaterial(const TCHAR* Name)
	{
		return Cast<UPhysicalMaterial>(FSLAssetWriter::Load(FSLTerrainAssets::GetFolder() / Name, UPhysicalMaterial::StaticClass()));
	}

	bool AddDirtMaterial(FSLRoadAssets::FObjectSource Source, FMaterialMap& OutMaterials)
	{
		bool bIsNew = false;
		auto* const Instance = Cast<UMaterialInstanceConstant>(Source(UMaterialInstanceConstant::StaticClass(), TEXT("MI_DirtRoad"), bIsNew));
		UMaterialInterface* const Master = FSLMaterialAssets::LoadMaterial(TEXT("M_Opaque"));
		if (Instance == nullptr || Master == nullptr)
		{
			return false;
		}
		if (bIsNew)
		{
			const FLinearColor Color = FLinearColor::FromSRGBColor(FColor(122, 90, 60));
			Instance->SetParentEditorOnly(Master);
			Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::Color), Color);
			Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::SecondColor), Color);
			Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::PuddleShare01), 1.0f);
			Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::PrintShare01), 1.0f);
			if (!FSLMaterialAssets::SetTextures(*Instance, TEXT("Dirt")))
			{
				return false;
			}
			Instance->PostEditChange();
		}
		OutMaterials.Add(TEXT("Dirt"), Instance);
		return true;
	}

	bool AddLampMaterials(FSLRoadAssets::FObjectSource Source, FMaterialMap& OutMaterials)
	{
		UMaterialInterface* const Master = FSLMaterialAssets::LoadMaterial(TEXT("M_Emissive"));
		if (Master == nullptr)
		{
			return false;
		}
		for (const FLamp& Lamp : LampLooks)
		{
			bool bIsNew = false;
			auto* const Instance = Cast<UMaterialInstanceConstant>(Source(UMaterialInstanceConstant::StaticClass(), FString(TEXT("MI_")) + Lamp.Slot, bIsNew));
			if (Instance == nullptr)
			{
				return false;
			}
			if (bIsNew)
			{
				const FLinearColor Color = FLinearColor::FromSRGBColor(Lamp.Color);
				Instance->SetParentEditorOnly(Master);
				Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::Color), Color);
				Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::SecondColor), Color);
				Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::LitBrightness), Lamp.Brightness);
				Instance->PostEditChange();
			}
			OutMaterials.Add(Lamp.Slot, Instance);
		}
		return true;
	}

	bool CollectMaterials(FSLRoadAssets::FObjectSource Source, FMaterialMap& OutMaterials)
	{
		for (const TPair<const TCHAR*, const TCHAR*>& Entry : SharedMaterials)
		{
			auto* const Material = Cast<UMaterialInterface>(FSLAssetWriter::Load(FSLBuildingAssets::GetFolder() / Entry.Value, UMaterialInterface::StaticClass()));
			if (Material == nullptr)
			{
				return false;
			}
			OutMaterials.Add(Entry.Key, Material);
		}
		return AddDirtMaterial(Source, OutMaterials) && AddLampMaterials(Source, OutMaterials);
	}

	/** Regelmäßiges Vieleck. AxisX und AxisY spannen seine Ebene auf. */
	TArray<FVector> MakeRing(const FVector& Center, const FVector& AxisX, const FVector& AxisY, double RadiusCm, int32 CornerCount)
	{
		TArray<FVector> Ring;
		for (int32 Corner = 0; Corner < CornerCount; ++Corner)
		{
			const double AngleRad = UE_DOUBLE_TWO_PI * Corner / CornerCount;
			Ring.Add(Center + AxisX * (RadiusCm * FMath::Cos(AngleRad)) + AxisY * (RadiusCm * FMath::Sin(AngleRad)));
		}
		return Ring;
	}

	/** Mast und Gehäuse, die Lampen sitzen davor. */
	FSLMeshShape MakeLightShape()
	{
		const FVector Top = ASLTrafficLight::GetLampPlace(0);
		const FVector Bottom = ASLTrafficLight::GetLampPlace(ASLTrafficLight::LampCount - 1);
		const FBox Housing(FVector(-BoxBackCm, -BoxHalfWidthCm, Bottom.Z - BoxMarginCm), FVector(Top.X - LensDepthCm / 2.0, BoxHalfWidthCm, Top.Z + BoxMarginCm));
		FSLMeshShape Shape;
		Shape.AddLoft(MakeRing(FVector(0.0, 0.0, -PoleBuriedCm), FVector::ForwardVector, FVector::RightVector, PoleRadiusCm, PoleCornerCount),
			MakeRing(FVector(0.0, 0.0, Housing.Min.Z), FVector::ForwardVector, FVector::RightVector, PoleRadiusCm, PoleCornerCount), PoleSlot);
		Shape.AddBox(Housing, DarkSlot);
		Shape.AddHull(FBox(FVector(-PoleRadiusCm, -PoleRadiusCm, -PoleBuriedCm), FVector(PoleRadiusCm, PoleRadiusCm, Housing.Min.Z)));
		Shape.AddHull(Housing);
		return Shape;
	}

	/** Eine Linse, vorn ist +X. */
	FSLMeshShape MakeLampShape()
	{
		const FVector Half(LensDepthCm / 2.0, 0.0, 0.0);
		FSLMeshShape Shape;
		Shape.AddLoft(MakeRing(-Half, FVector::RightVector, FVector::UpVector, LensRadiusCm, LensCornerCount),
			MakeRing(Half, FVector::RightVector, FVector::UpVector, LensRadiusCm, LensCornerCount), RedSlot);
		return Shape;
	}

	UStaticMesh* BuildMesh(FSLRoadAssets::FObjectSource Source, const TCHAR* Name, const FSLMeshShape& Shape, const FMaterialMap& Materials, UPhysicalMaterial* Surface)
	{
		bool bIsNew = false;
		UStaticMesh* const Mesh = Cast<UStaticMesh>(Source(UStaticMesh::StaticClass(), Name, bIsNew));
		if (Mesh == nullptr || !bIsNew)
		{
			return Mesh;
		}
		const auto FindMaterial = [&Materials](FName Slot) -> UMaterialInterface*
		{
			const TObjectPtr<UMaterialInterface>* const Found = Materials.Find(Slot);
			return Found != nullptr ? Found->Get() : nullptr;
		};
		return FSLStaticMeshWriter::Write(*Mesh, Shape, FindMaterial, Surface) ? Mesh : nullptr;
	}
}

bool FSLRoadAssets::Build(FObjectSource Source, FBlueprintSource BlueprintSource)
{
	bool bIsNew = false;
	USLRoadSettings* const Settings = Cast<USLRoadSettings>(Source(USLRoadSettings::StaticClass(), TEXT("DA_RoadSettings"), bIsNew));
	USLRoadType* const DefaultType = LoadType(TEXT("Side"));
	FMaterialMap Materials;
	if (Settings == nullptr || DefaultType == nullptr || !CollectMaterials(Source, Materials))
	{
		return false;
	}

	TMap<FName, TObjectPtr<UPhysicalMaterial>> Surfaces;
	for (const TPair<const TCHAR*, const TCHAR*>& Entry : SharedSurfaces)
	{
		UPhysicalMaterial* const Surface = LoadPhysicalMaterial(Entry.Value);
		if (Surface == nullptr)
		{
			return false;
		}
		Surfaces.Add(Entry.Key, Surface);
	}

	UStaticMesh* const LightMesh = BuildMesh(Source, TEXT("SM_TrafficLight"), MakeLightShape(), Materials, Surfaces[TEXT("Sidewalk")]);
	UStaticMesh* const LampMesh = BuildMesh(Source, TEXT("SM_TrafficLamp"), MakeLampShape(), Materials, /*Surface*/ nullptr);
	const UBlueprint* const Light = Cast<UBlueprint>(BlueprintSource(ASLTrafficLight::StaticClass(), TEXT("BP_TrafficLight")));
	if (LightMesh == nullptr || LampMesh == nullptr || Light == nullptr)
	{
		return false;
	}
	if (bIsNew)
	{
		Settings->DefaultType = DefaultType;
		Settings->Materials = MoveTemp(Materials);
		Settings->PhysicalMaterials = MoveTemp(Surfaces);
		Settings->LightMesh = LightMesh;
		Settings->LampMesh = LampMesh;
		Settings->LightClass = Light->GeneratedClass.Get();
	}
	return BlueprintSource(ASLRoadSpline::StaticClass(), TEXT("BP_RoadSpline")) != nullptr
		&& BlueprintSource(ASLJunction::StaticClass(), TEXT("BP_Junction")) != nullptr;
}

UClass* FSLRoadAssets::LoadClass(const TCHAR* Name)
{
	const UBlueprint* const Blueprint = Cast<UBlueprint>(FSLAssetWriter::Load(GetFolder() / Name, UBlueprint::StaticClass()));
	return Blueprint != nullptr ? Blueprint->GeneratedClass.Get() : nullptr;
}

USLRoadType* FSLRoadAssets::LoadType(const FString& Name)
{
	return Cast<USLRoadType>(FSLAssetWriter::Load(GetFolder() / (TEXT("DA_RoadType_") + Name), USLRoadType::StaticClass()));
}
