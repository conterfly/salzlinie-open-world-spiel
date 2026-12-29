#include "SLSurfaceSubsystem.h"

#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Data/SLSurfaceTable.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLLog.h"
#include "SLServices.h"
#include "SLSurfaceTypes.h"
#include "SLWorldCsv.h"

namespace
{
	/** Ersatz, wenn dem Boden das Physical Material fehlt (Modul 009, Sonderfälle). */
	constexpr EPhysicalSurface FallbackSurface = SurfaceType1;

	/** Weiter außen passen die Zellen nicht mehr in int32. Dort gibt es ohnehin keine Welt. */
	constexpr double MaxCellCoordinate = 2.0e9;

	/** Nur fester Boden: unbewegliche und bewegliche Weltteile, keine Personen, Fahrzeuge oder losen Gegenstände. */
	FCollisionResponseParams MakeGroundResponses()
	{
		FCollisionResponseParams Responses(ECR_Ignore);
		Responses.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
		Responses.CollisionResponse.SetResponse(ECC_WorldDynamic, ECR_Block);
		return Responses;
	}
}

void USLSurfaceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const USLSurfaceTable* Loaded = nullptr;
	if (!TableAsset.IsNull() && FPackageName::DoesPackageExist(TableAsset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: winziges Asset, wird vor dem ersten Frame gebraucht.
		Loaded = TableAsset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("DA_SurfaceTable fehlt (%s), ueberall gilt Reibwert 1,0. Tools/CreateAssets.ps1 legt sie an"), *TableAsset.ToString());
		Loaded = GetDefault<USLSurfaceTable>();
	}
	ApplyTable(*Loaded);

	RegisterService();
}

void USLSurfaceSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Je nach Startweg (z. B. PIE) kennt die Welt ihre Spielinstanz in Initialize noch nicht.
	RegisterService();
}

void USLSurfaceSubsystem::Deinitialize()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Unregister<ISLSurfaceQuery>(this);
	}
	Super::Deinitialize();
}

bool USLSurfaceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USLSurfaceSubsystem::RegisterService()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Register<ISLSurfaceQuery>(this);
	}
}

void USLSurfaceSubsystem::ApplyTable(const USLSurfaceTable& NewTable)
{
	Table = &NewTable;

	States.Reset();
	for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
	{
		FSLSurfaceState& State = States.AddDefaulted_GetRef();
		State.Type = Type.Tag;
		if (const FSLSurfaceRow* const Row = NewTable.FindRow(Type.Tag))
		{
			State.Friction = Row->FrictionFactor;
			State.RollingResistance = Row->RollingResistanceFactor;
		}
		else if (!NewTable.HasAnyFlags(RF_ClassDefaultObject))
		{
			UE_LOG(LogSLWorld, Warning, TEXT("DA_SurfaceTable hat keine Zeile fuer %s, dort gilt Reibwert 1,0"), *Type.Tag.ToString());
		}
	}
	States.AddDefaulted();

	NewCells.Reset();
	OldCells.Reset();
	NextSwapTimeSec = 0.0;
}

FSLSurfaceState USLSurfaceSubsystem::QuerySurface(FVector Location) const
{
	SL_TIMING_SCOPE(SLWorld, SurfaceQuery, Gameplay);
	checkSlow(IsInGameThread());

	const UWorld* const World = GetWorld();
	const FVector Scaled = Location / Table->CellSizeCm;
	if (World == nullptr || Scaled.ContainsNaN() || Scaled.GetAbsMax() > MaxCellCoordinate)
	{
		return FSLSurfaceState();
	}
	const FIntVector Key(FMath::FloorToInt32(Scaled.X), FMath::FloorToInt32(Scaled.Y), FMath::FloorToInt32(Scaled.Z));

	const double NowSec = World->GetTimeSeconds();
	if (NowSec >= NextSwapTimeSec)
	{
		Swap(NewCells, OldCells);
		NewCells.Reset();
		NextSwapTimeSec = NowSec + Table->CacheTimeSec;
	}

	const FCell* Known = NewCells.Find(Key);
	if (Known == nullptr)
	{
		Known = OldCells.Find(Key);
	}
	if (Known != nullptr && NowSec < Known->ExpiryTimeSec)
	{
		return MakeState(*Known);
	}

	FVector Normal = FVector::UpVector;
	const int32 StateIndex = TraceState(Location, Normal);
	return MakeState(NewCells.Add(Key, FCell{ NowSec + Table->CacheTimeSec, StateIndex, FVector3f(Normal) }));
}

FSLSurfaceState USLSurfaceSubsystem::MakeState(const FCell& Cell) const
{
	FSLSurfaceState State = States[Cell.StateIndex];
	State.Normal = FVector(Cell.Normal);
	return State;
}

bool USLSurfaceSubsystem::FindGround(const FVector& Location, double UpCm, double DownCm, FHitResult& OutHit) const
{
	static const FCollisionResponseParams GroundResponses = MakeGroundResponses();

	// Einfache Kollision genügt für den Boden und ist billiger als einzelne Dreiecke.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SLSurface), /*bTraceComplex*/ false);
	Params.bReturnPhysicalMaterial = true;

	// Kanal Visibility: Auslöser und unsichtbare Wände lassen ihn durch.
	const UWorld* const World = GetWorld();
	return World != nullptr && World->LineTraceSingleByChannel(
		OutHit, Location + FVector(0.0, 0.0, UpCm), Location - FVector(0.0, 0.0, DownCm), ECC_Visibility, Params, GroundResponses);
}

int32 USLSurfaceSubsystem::TraceState(const FVector& Location, FVector& OutNormal) const
{
	FHitResult Hit;
	if (!FindGround(Location, Table->TraceUpCm, Table->TraceDownCm, Hit))
	{
		return FSLSurfaceTypes::Count;
	}
	OutNormal = Hit.ImpactNormal;

	const UPhysicalMaterial* const Material = Hit.PhysMaterial.Get();
	const int32 TypeIndex = Material != nullptr ? FSLSurfaceTypes::FindIndex(Material->SurfaceType) : INDEX_NONE;
	if (TypeIndex != INDEX_NONE)
	{
		return TypeIndex;
	}
	WarnMissingMaterial(Hit);
	return FSLSurfaceTypes::FindIndex(FallbackSurface);
}

void USLSurfaceSubsystem::WarnMissingMaterial(const FHitResult& Hit) const
{
	// Bei Meshes das Asset melden, sonst käme je platziertem Exemplar eine eigene Warnung.
	const UObject* Source = Hit.GetComponent();
	const UStaticMeshComponent* const MeshComponent = Cast<UStaticMeshComponent>(Source);
	if (MeshComponent != nullptr && MeshComponent->GetStaticMesh() != nullptr)
	{
		Source = MeshComponent->GetStaticMesh();
	}

	bool bAlreadyWarned = false;
	WarnedObjects.Add(FObjectKey(Source), &bAlreadyWarned);
	if (!bAlreadyWarned)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("Physical Material mit SL-Oberflaeche fehlt auf %s, dort gilt Asphalt"), *GetPathNameSafe(Source));
	}
}
