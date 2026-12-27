#include "SLTestTrack.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "SLLog.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Der Würfel der Engine ist 100 cm groß. */
	constexpr double CubeCm = 100.0;

	constexpr double StraightCm = 100000.0;
	constexpr double StraightWidthCm = 1200.0;
	constexpr double SlabCm = 50.0;

	/** Auslauf vor dem Start und hinter dem Ziel */
	constexpr double RunOutCm = 5000.0;

	constexpr double CircleRadiusCm = 5000.0;
	constexpr double PadCm = 14000.0;

	/** Die Fläche liegt links neben dem Start der Geraden, bündig mit ihr. */
	const FVector PadCenter(PadCm / 2.0, -(StraightWidthCm + PadCm) / 2.0, 0.0);

	constexpr double MarkStepCm = 10000.0;
	constexpr double MarkHeightCm = 0.5;
	constexpr int32 CircleMarkCount = 48;
}

ASLTestTrack::ASLTestTrack()
	: Surface(FSoftObjectPath(TEXT("/Game/SL/World/009_Terrain/PM_Asphalt.PM_Asphalt")))
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	GetRootComponent()->SetMobility(EComponentMobility::Static);

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CubeMesh = Cube.Object;
}

void ASLTestTrack::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	for (UStaticMeshComponent* const Block : Blocks)
	{
		if (Block != nullptr)
		{
			Block->DestroyComponent();
		}
	}
	Blocks.Reset();

	LoadedSurface = FPackageName::DoesPackageExist(Surface.GetLongPackageName()) ? Surface.LoadSynchronous() : nullptr;
	if (LoadedSurface == nullptr)
	{
		UE_LOG(LogSLVehicle, Warning, TEXT("Untergrund der Pruefstrecke fehlt (%s), dort gilt Asphalt. Tools/CreateAssets.ps1 legt ihn an"), *Surface.ToString());
	}

	AddBlock(FVector(StraightCm / 2.0, 0.0, 0.0), FRotator::ZeroRotator, FVector(StraightCm + 2.0 * RunOutCm, StraightWidthCm, SlabCm), /*bSolid*/ true);
	AddBlock(PadCenter, FRotator::ZeroRotator, FVector(PadCm, PadCm, SlabCm), /*bSolid*/ true);

	for (double Distance = 0.0; Distance <= StraightCm; Distance += MarkStepCm)
	{
		AddBlock(FVector(Distance, 0.0, MarkHeightCm), FRotator::ZeroRotator, FVector(30.0, StraightWidthCm, SlabCm), /*bSolid*/ false);
	}
	for (int32 Index = 0; Index < CircleMarkCount; ++Index)
	{
		const FRotator Rotation(0.0, 360.0 * Index / CircleMarkCount, 0.0);
		const FVector Spot = PadCenter + Rotation.RotateVector(FVector(CircleRadiusCm, 0.0, MarkHeightCm));
		AddBlock(Spot, Rotation, FVector(20.0, 200.0, SlabCm), /*bSolid*/ false);
	}
}

void ASLTestTrack::AddBlock(const FVector& Top, const FRotator& Rotation, const FVector& SizeCm, bool bSolid)
{
	UStaticMeshComponent* const Block = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
	Block->SetStaticMesh(CubeMesh);
	Block->SetMobility(EComponentMobility::Static);
	if (bSolid)
	{
		Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Block->SetPhysMaterialOverride(LoadedSurface);
	}
	else
	{
		Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Block->SetupAttachment(GetRootComponent());
	Block->SetRelativeLocationAndRotation(Top - FVector(0.0, 0.0, SizeCm.Z / 2.0), Rotation);
	Block->SetRelativeScale3D(SizeCm / CubeCm);
	Block->RegisterComponent();
	Blocks.Add(Block);
}

FTransform ASLTestTrack::GetStraightStart() const
{
	return GetActorTransform();
}

FTransform ASLTestTrack::GetCircleStart() const
{
	return FTransform(FRotator(0.0, 90.0, 0.0), PadCenter + FVector(CircleRadiusCm, 0.0, 0.0)) * GetActorTransform();
}
