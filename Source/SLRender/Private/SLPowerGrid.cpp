#include "SLPowerGrid.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "SLMaterialParams.h"
#include "SLNightLight.h"
#include "SLNightLightSettings.h"
#include "SLNightLightSubsystem.h"

namespace
{
	struct FPowerArea
	{
		TArray<FVector2D> Places;
		FVector2D Min;
		FVector2D Max;
	};

	/** Teilt am mittleren Licht der längeren Seite. */
	void SplitArea(FPowerArea&& Area, int32 MaxCount, TArray<FPowerArea>& OutAreas)
	{
		const FBox2D Bounds(Area.Places);
		const FVector2D Size = Area.Places.IsEmpty() ? FVector2D::ZeroVector : Bounds.GetSize();
		if (Area.Places.Num() <= MaxCount || Size.IsNearlyZero())
		{
			OutAreas.Add(MoveTemp(Area));
			return;
		}
		const bool bAlongX = Size.X >= Size.Y;
		Area.Places.Sort([bAlongX](const FVector2D& Left, const FVector2D& Right) { return bAlongX ? Left.X < Right.X : Left.Y < Right.Y; });
		const auto Read = [bAlongX](const FVector2D& Place) { return bAlongX ? Place.X : Place.Y; };
		// Gleiche Koordinaten bleiben zusammen, sonst läge die Grenze mitten in einer Reihe.
		int32 Middle = Area.Places.Num() / 2;
		while (Middle < Area.Places.Num() && Read(Area.Places[Middle]) == Read(Area.Places[Middle - 1]))
		{
			++Middle;
		}
		if (Middle == Area.Places.Num())
		{
			Middle = Area.Places.IndexOfByPredicate([&](const FVector2D& Place) { return Read(Place) == Read(Area.Places.Last()); });
		}
		const double Border = (Read(Area.Places[Middle - 1]) + Read(Area.Places[Middle])) / 2.0;
		FPowerArea Low{ TArray<FVector2D>(Area.Places.GetData(), Middle), Area.Min, Area.Max };
		FPowerArea High{ TArray<FVector2D>(Area.Places.GetData() + Middle, Area.Places.Num() - Middle), Area.Min, Area.Max };
		(bAlongX ? Low.Max.X : Low.Max.Y) = Border;
		(bAlongX ? High.Min.X : High.Min.Y) = Border;
		SplitArea(MoveTemp(Low), MaxCount, OutAreas);
		SplitArea(MoveTemp(High), MaxCount, OutAreas);
	}
}

TArray<FSLPowerGroup> FSLPowerPlan::Split(TConstArrayView<FVector2D> Places, int32 MaxCount, const FString& Prefix)
{
	TArray<FPowerArea> Areas;
	SplitArea({ TArray<FVector2D>(Places.GetData(), Places.Num()), FVector2D(-FarAwayCm, -FarAwayCm), FVector2D(FarAwayCm, FarAwayCm) }, FMath::Max(MaxCount, 2), Areas);
	// Von Nord nach Süd und dort von West nach Ost, so findet man die Nummern auf der Karte.
	const auto GetCenter = [](const FPowerArea& Area) { return Area.Places.IsEmpty() ? FVector2D::ZeroVector : FBox2D(Area.Places).GetCenter(); };
	Areas.Sort([&GetCenter](const FPowerArea& Left, const FPowerArea& Right)
	{
		const FVector2D A = GetCenter(Left);
		const FVector2D B = GetCenter(Right);
		return A.Y != B.Y ? A.Y < B.Y : A.X < B.X;
	});
	TArray<FSLPowerGroup> Groups;
	for (int32 Index = 0; Index < Areas.Num(); ++Index)
	{
		FSLPowerGroup& Group = Groups.AddDefaulted_GetRef();
		Group.Name = FName(*FString::Printf(TEXT("%s_%02d"), *Prefix, Index + 1));
		Group.Min = Areas[Index].Min;
		Group.Max = Areas[Index].Max;
		Group.LightCount = Areas[Index].Places.Num();
	}
	return Groups;
}

int32 FSLPowerPlan::Find(TConstArrayView<FSLPowerGroup> Groups, const FVector& Place)
{
	const FVector2D Flat(FMath::Clamp(Place.X, -FarAwayCm, FarAwayCm - 1.0), FMath::Clamp(Place.Y, -FarAwayCm, FarAwayCm - 1.0));
	return Groups.IndexOfByPredicate([&Flat](const FSLPowerGroup& Group) { return Group.Contains(Flat); });
}

ASLPowerGrid::ASLPowerGrid()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	GetRootComponent()->SetMobility(EComponentMobility::Static);
#if WITH_EDITORONLY_DATA
	// Muss auch da sein, wenn alle Zellen entladen sind.
	bIsSpatiallyLoaded = false;
#endif
}

void ASLPowerGrid::BeginPlay()
{
	Super::BeginPlay();
	if (USLNightLightSubsystem* const Lights = GetWorld()->GetSubsystem<USLNightLightSubsystem>())
	{
		Lights->SetGrid(this);
	}
}

void ASLPowerGrid::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	USLNightLightSubsystem* const Lights = GetWorld() != nullptr ? GetWorld()->GetSubsystem<USLNightLightSubsystem>() : nullptr;
	if (Lights != nullptr && Lights->GetGrid() == this)
	{
		Lights->SetGrid(nullptr);
	}
	Super::EndPlay(EndPlayReason);
}

#if WITH_EDITOR
void ASLPowerGrid::SetUp(const TArray<FSLPowerGroup>& InGroups, const TArray<FSLFarLamp>& Lamps, const USLNightLightSettings& Settings)
{
	Modify();
	for (UInstancedStaticMeshComponent* const Old : FarLights)
	{
		if (Old != nullptr)
		{
			Old->DestroyComponent();
		}
	}
	FarLights.Reset();
	Groups = InGroups;

	TArray<TArray<const FSLFarLamp*>> LampsByGroup;
	LampsByGroup.SetNum(Groups.Num());
	for (const FSLFarLamp& Lamp : Lamps)
	{
		const int32 Group = FSLPowerPlan::Find(Groups, Lamp.Place);
		if (LampsByGroup.IsValidIndex(Group))
		{
			LampsByGroup[Group].Add(&Lamp);
		}
	}
	for (int32 Group = 0; Group < Groups.Num(); ++Group)
	{
		if (LampsByGroup[Group].IsEmpty() || Settings.FarMesh == nullptr)
		{
			FarLights.Add(nullptr);
			continue;
		}
		const FName Name = MakeUniqueObjectName(this, UInstancedStaticMeshComponent::StaticClass(), FName(*(TEXT("Far_") + Groups[Group].Name.ToString())));
		UInstancedStaticMeshComponent* const Component = NewObject<UInstancedStaticMeshComponent>(this, Name, RF_Transactional);
		Component->CreationMethod = EComponentCreationMethod::Instance;
		Component->SetMobility(EComponentMobility::Static);
		Component->SetupAttachment(GetRootComponent());
		Component->SetStaticMesh(Settings.FarMesh);
		Component->SetNumCustomDataFloats(FarDataCount);
		Component->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Component->SetCastShadow(false);
		// Zwei Dreiecke je Lampe, dafür lohnt sich keine eigene Beleuchtung.
		Component->bAffectDynamicIndirectLighting = false;
		Component->bAffectDistanceFieldLighting = false;
		Component->SetVisibleInRayTracing(false);
		TArray<FTransform> Places;
		for (const FSLFarLamp* const Lamp : LampsByGroup[Group])
		{
			Places.Add(FTransform(Lamp->Place));
		}
		Component->AddInstances(Places, /*bShouldReturnIndices*/ false, /*bWorldSpace*/ true);
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			const FSLFarLamp& Lamp = *LampsByGroup[Group][Index];
			// Der vierte Wert ist die Reihenfolge, in der die Lampen angehen.
			const float Data[FarDataCount] = { Lamp.ColorCd.R, Lamp.ColorCd.G, Lamp.ColorCd.B, static_cast<float>(FSLLampSwitch::GetDelay01(FSLLampSwitch::MakeSeed(Lamp.Place))) };
			Component->SetCustomData(Index, MakeArrayView(Data));
		}
		AddInstanceComponent(Component);
		Component->RegisterComponent();
		FarLights.Add(Component);
	}
}
#endif

void ASLPowerGrid::ShowFarLights(int32 Group, double FirstOrder01, double LastOrder01, double Level01)
{
	if (FarLights.IsValidIndex(Group) && FarLights[Group] != nullptr)
	{
		const bool bAny = LastOrder01 > FirstOrder01 && Level01 > 0.0;
		FarLights[Group]->SetVisibility(bAny);
		if (bAny)
		{
			FarLights[Group]->SetCustomPrimitiveDataFloat(SLGlowData::Off01, static_cast<float>(1.0 - Level01));
			FarLights[Group]->SetCustomPrimitiveDataFloat(SLGlowData::Waiting01, static_cast<float>(1.0 - LastOrder01));
			FarLights[Group]->SetCustomPrimitiveDataFloat(SLGlowData::Gone01, static_cast<float>(FirstOrder01));
		}
	}
}
