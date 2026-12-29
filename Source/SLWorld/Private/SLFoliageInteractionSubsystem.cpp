#include "SLFoliageInteractionSubsystem.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLBushComponent.h"
#include "SLLog.h"
#include "SLMapUpload.h"
#include "SLServices.h"
#include "SLTree.h"
#include "SLTreeComponent.h"
#include "SLVegetationSettings.h"
#include "SLWorldCsv.h"
#include "Stats/Stats.h"

namespace
{
	/** Höhe des Suchquaders über und unter der Kamera. Weiter entfernt sieht niemand einen Halm. */
	constexpr double SearchHalfHeightCm = 3000.0;

	/** Ein Mensch ist ein Körper, ein Auto sind zwei: einer vorn, einer hinten. */
	void AddPushers(const UPrimitiveComponent& Mover, const FBox& Local, TArray<FSLPlantPusher>& OutPushers)
	{
		const FTransform& Frame = Mover.GetComponentTransform();
		const FVector Half = Local.GetExtent() * Frame.GetScale3D().GetAbs();
		const double RadiusCm = FMath::Min(Half.X, Half.Y);
		const double OffsetCm = FMath::Max(Half.X, Half.Y) - RadiusCm;
		const FVector Middle = Frame.TransformPosition(Local.GetCenter());
		const FVector Axis = Half.X >= Half.Y ? Frame.GetUnitAxis(EAxis::X) : Frame.GetUnitAxis(EAxis::Y);
		constexpr double LongCm = 30.0;
		const uint64 Key = static_cast<uint64>(Mover.GetUniqueID()) * 2;
		if (OffsetCm < LongCm)
		{
			OutPushers.Add({ Key, Middle, RadiusCm });
			return;
		}
		OutPushers.Add({ Key, Middle + Axis * OffsetCm, RadiusCm });
		OutPushers.Add({ Key + 1, Middle - Axis * OffsetCm, RadiusCm });
	}
}

void USLFoliageInteractionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Settings = &LoadSettings();
	Tracks = MakeUnique<FSLTrackMap>(Settings->TrackSizeM * 100.0, Settings->RecoverSec);
	RegisterService();
}

void USLFoliageInteractionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// Je nach Startweg (z. B. PIE) kennt die Welt ihre Spielinstanz in Initialize noch nicht.
	RegisterService();
}

void USLFoliageInteractionSubsystem::Deinitialize()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Unregister<ISLPlantTouch>(this);
	}
	Super::Deinitialize();
}

void USLFoliageInteractionSubsystem::RegisterService()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Register<ISLPlantTouch>(this);
	}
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
	TArray<FSLPlantPusher> Pushers;
	for (const FOverlapResult& Overlap : Found)
	{
		if (const UPrimitiveComponent* const Mover = Overlap.GetComponent())
		{
			const FBox Body = Mover->CalcBounds(FTransform::Identity).GetBox();
			Tracks->PressBox(Mover->GetComponentTransform(), Body, RadiusCm, GetNowSec());
			AddPushers(*Mover, Body, Pushers);
		}
	}
	const double PassedSec = FMath::Max(GetNowSec() - LastSec, 0.0);
	LastSec = GetNowSec();
	Motion.Advance(PassedSec, ViewLocation, MoveTemp(Pushers));
	Upload();
}

void USLFoliageInteractionSubsystem::Press(const FVector& Location, double RadiusCm)
{
	if (Tracks.IsValid())
	{
		Tracks->Press(FVector2D(Location), RadiusCm, GetNowSec());
	}
}

float USLFoliageInteractionSubsystem::GetThicket01(const UPrimitiveComponent& Plant, int32 BodyIndex, const FVector& Place) const
{
	const USLBushComponent* const Bushes = Cast<USLBushComponent>(&Plant);
	FTransform Instance;
	if (Bushes == nullptr || Bushes->IsA<USLTreeComponent>() || Bushes->GetStaticMesh() == nullptr || !Bushes->GetInstanceTransform(BodyIndex, Instance, /*bWorldSpace*/ true))
	{
		return 0.0f;
	}
	const FBox Shape = Bushes->GetStaticMesh()->GetBoundingBox();
	const FVector Offset = Instance.InverseTransformPosition(Place) - Shape.GetCenter();
	const FVector Half = Shape.GetExtent();
	if (Half.X <= 0.0 || Half.Y <= 0.0)
	{
		return 0.0f;
	}
	const double Edge = FVector2D(Offset.X / Half.X, Offset.Y / Half.Y).Size();
	const USLVegetationSettings& Values = GetSettings();
	// Im inneren Drittel sitzen die dicken Äste.
	constexpr double Core = 0.33;
	return static_cast<float>(FMath::Lerp(static_cast<double>(Values.BushCoreSlow01), static_cast<double>(Values.BushEdgeSlow01), FMath::SmoothStep(Core, 1.0, Edge)));
}

void USLFoliageInteractionSubsystem::Bump(const UPrimitiveComponent& Plant, int32 BodyIndex, const FVector& Velocity, double MassKg)
{
	const USLBushComponent* const Plants = Cast<USLBushComponent>(&Plant);
	FTransform Instance = Plant.GetComponentTransform();
	const bool bIsPlant = Plants != nullptr ? Plants->GetInstanceTransform(BodyIndex, Instance, /*bWorldSpace*/ true) : Cast<ASLTree>(Plant.GetOwner()) != nullptr;
	if (bIsPlant)
	{
		constexpr double CmPerM = 100.0;
		Motion.Bump(FVector2D(Instance.GetLocation()), FVector2D(Velocity), MassKg * Velocity.Size2D() / CmPerM);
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
			for (int32 Index = 0; Index < FSLPlantMotion::PushCount; ++Index)
			{
				Params->SetVectorParameterValue(FName(*FString::Printf(TEXT("%s%d"), *Values.PushParameter.ToString(), Index)), Motion.GetPush(Index));
			}
			Params->SetVectorParameterValue(Values.ShakeParameter, Motion.GetShake());
			Params->SetVectorParameterValue(Values.TrackParameter,
				FLinearColor(static_cast<float>(Center.X), static_cast<float>(Center.Y), static_cast<float>(Tracks->GetClock(GetNowSec())), static_cast<float>(Tracks->GetMap().GetSizeCm())));
		}
	}

	FSLMapUpload::Send(Values.TrackTexture, Tracks->GetMap(), Tracks->TakeChanges());
}
