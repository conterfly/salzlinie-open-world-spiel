#include "SLFoliageInteractionSubsystem.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLLog.h"
#include "SLMapUpload.h"
#include "SLVegetationSettings.h"
#include "SLWorldCsv.h"
#include "Stats/Stats.h"

namespace
{
	/** Höhe des Suchquaders über und unter der Kamera. Weiter entfernt sieht niemand einen Halm. */
	constexpr double SearchHalfHeightCm = 3000.0;
}

void USLFoliageInteractionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Settings = &LoadSettings();
	Tracks = MakeUnique<FSLTrackMap>(Settings->TrackSizeM * 100.0, Settings->RecoverSec);
}

bool USLFoliageInteractionSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

const USLVegetationSettings& USLFoliageInteractionSubsystem::LoadSettings()
{
	const TSoftObjectPtr<USLVegetationSettings>& Asset = GetDefault<USLFoliageInteractionSubsystem>()->SettingsAsset;
	const USLVegetationSettings* Loaded = nullptr;
	if (!Asset.IsNull() && FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: nur Zahlen und Verweise, geladen während der Ladeanzeige.
		Loaded = Asset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("DA_VegetationSettings fehlt (%s), es gelten die Standardwerte. Tools/CreateAssets.ps1 legt es an"), *Asset.ToString());
		return *GetDefault<USLVegetationSettings>();
	}
	return *Loaded;
}

const USLVegetationSettings& USLFoliageInteractionSubsystem::GetSettings() const
{
	return Settings != nullptr ? *Settings : *GetDefault<USLVegetationSettings>();
}

TStatId USLFoliageInteractionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLFoliageInteractionSubsystem, STATGROUP_Tickables);
}

void USLFoliageInteractionSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* const World = GetWorld();
	const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	if (Player == nullptr)
	{
		return;
	}
	FVector ViewLocation;
	FRotator ViewRotation;
	Player->GetPlayerViewPoint(ViewLocation, ViewRotation);
	Update(ViewLocation);
}

void USLFoliageInteractionSubsystem::Update(const FVector& ViewLocation)
{
	SL_TIMING_SCOPE(SLWorld, GrassTracks, Gameplay);
	const UWorld* const World = GetWorld();
	if (World == nullptr || !Tracks.IsValid())
	{
		return;
	}
	Tracks->MoveTo(FVector2D(ViewLocation));

	const double HalfCm = Tracks->GetMap().GetSizeCm() / 2.0;
	const FCollisionObjectQueryParams Movers(ECC_TO_BITFIELD(ECC_Pawn) | ECC_TO_BITFIELD(ECC_Vehicle));
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLGrassTracks), /*bTraceComplex*/ false);
	TArray<FOverlapResult> Found;
	World->OverlapMultiByObjectType(Found, ViewLocation, FQuat::Identity, Movers, FCollisionShape::MakeBox(FVector(HalfCm, HalfCm, SearchHalfHeightCm)), Params);
	const double RadiusCm = GetSettings().PressRadiusM * 100.0;
	for (const FOverlapResult& Overlap : Found)
	{
		if (const UPrimitiveComponent* const Mover = Overlap.GetComponent())
		{
			Tracks->PressBox(Mover->GetComponentTransform(), Mover->CalcBounds(FTransform::Identity).GetBox(), RadiusCm, GetNowSec());
		}
	}
	Upload();
}

void USLFoliageInteractionSubsystem::Press(const FVector& Location, double RadiusCm)
{
	if (Tracks.IsValid())
	{
		Tracks->Press(FVector2D(Location), RadiusCm, GetNowSec());
	}
}

double USLFoliageInteractionSubsystem::GetBend01(const FVector& Location) const
{
	return Tracks.IsValid() ? Tracks->GetShare01(FVector2D(Location), GetNowSec()) : 0.0;
}

double USLFoliageInteractionSubsystem::GetNowSec() const
{
	const UWorld* const World = GetWorld();
	return World != nullptr ? World->GetTimeSeconds() : 0.0;
}

void USLFoliageInteractionSubsystem::Upload()
{
	const USLVegetationSettings& Values = GetSettings();
	if (Values.WorldParams != nullptr)
	{
		if (UMaterialParameterCollectionInstance* const Params = GetWorld()->GetParameterCollectionInstance(Values.WorldParams))
		{
			const FVector2D Center = Tracks->GetMap().GetCenter();
			Params->SetVectorParameterValue(Values.TrackParameter,
				FLinearColor(static_cast<float>(Center.X), static_cast<float>(Center.Y), static_cast<float>(Tracks->GetClock(GetNowSec())), static_cast<float>(Tracks->GetMap().GetSizeCm())));
		}
	}

	FSLMapUpload::Send(Values.TrackTexture, Tracks->GetMap(), Tracks->TakeChanges());
}
