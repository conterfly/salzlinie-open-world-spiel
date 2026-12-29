#include "SLNightLightSubsystem.h"

#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interfaces/SLLitHouse.h"
#include "Interfaces/SLWorldClock.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "Save/SLSaveSubsystem.h"
#include "SLHeadlightComponent.h"
#include "SLLampComponent.h"
#include "SLLog.h"
#include "SLNightLightSettings.h"
#include "SLPowerGrid.h"
#include "SLRenderCsv.h"
#include "SLServices.h"
#include "SLSkyRig.h"
#include "SLWindowLightComponent.h"
#include "Stats/Stats.h"

const USLNightLightSettings& USLNightLightSubsystem::LoadSettings()
{
	const TSoftObjectPtr<USLNightLightSettings>& Asset = GetDefault<USLNightLightSubsystem>()->SettingsAsset;
	const USLNightLightSettings* Loaded = Asset.Get();
	if (Loaded == nullptr && !Asset.IsNull() && FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: nur Zahlen und kleine Meshes, geladen während der Ladeanzeige.
		Loaded = Asset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		static bool bIsReported = false;
		UE_CLOG(!bIsReported, LogSLRender, Warning, TEXT("DA_NightLightSettings fehlt (%s), es gelten die Standardwerte. Tools/CreateAssets.ps1 legt es an"), *Asset.ToString());
		bIsReported = true;
		Loaded = GetDefault<USLNightLightSettings>();
	}
	return *Loaded;
}

void USLNightLightSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Settings = &LoadSettings();
	SetGrid(nullptr);
	RegisterServices();
}

void USLNightLightSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Je nach Startweg (z. B. PIE) kennt die Welt ihre Spielinstanz in Initialize noch nicht.
	RegisterServices();
}

void USLNightLightSubsystem::Deinitialize()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Unregister<ISLNightLights>(this);
	}
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->UnregisterSaveable(*this);
	}
	Super::Deinitialize();
}

bool USLNightLightSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USLNightLightSubsystem::RegisterServices()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Register<ISLNightLights>(this);
	}
	if (USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this))
	{
		Save->RegisterSaveable(*this);
	}
}

TStatId USLNightLightSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLNightLightSubsystem, STATGROUP_Tickables);
}

void USLNightLightSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SL_TIMING_SCOPE(SLRender, NightLight, Gameplay);
	// Das Tageslicht ändert sich langsam, und die Abfrage geht durch Atmosphäre und Wolken.
	constexpr double DaylightStepSec = 0.5;
	DaylightWaitSec -= DeltaTime;
	if (DaylightWaitSec <= 0.0)
	{
		DaylightWaitSec = DaylightStepSec;
		DaylightLx = ReadDaylightLx();
	}
	const ISLWorldClock* const Clock = USLServices::Find<ISLWorldClock>(this);
	constexpr double DayLengthHours = 24.0;
	const double TotalHours = Clock->GetGameDay() * DayLengthHours + Clock->GetGameHour();
	if (LastTotalHours >= 0.0 && FMath::Abs(TotalHours - LastTotalHours) > Settings->JumpHours)
	{
		// Nach einem Zeitsprung stimmt der alte Messwert nicht mehr.
		DaylightLx = ReadDaylightLx();
	}
	Update(DaylightLx, TotalHours, DeltaTime);
}

double USLNightLightSubsystem::ReadDaylightLx()
{
	if (!SkyRig.IsValid())
	{
		const TActorIterator<ASLSkyRig> Found(GetWorld());
		SkyRig = Found ? *Found : nullptr;
	}
	// Ohne Himmel ist es Tag, dann bleiben die Lampen aus.
	return SkyRig.IsValid() ? SkyRig->GetGroundLux() : UE_BIG_NUMBER;
}

double USLNightLightSubsystem::GetOpenSky01(const FVector& Place, const AActor* Ignored) const
{
	constexpr double RayCm = 15000.0;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLOpenSky), /*bTraceComplex*/ false, Ignored);
	const auto IsFree = [&](const FVector& Direction)
	{
		return !GetWorld()->LineTraceTestByChannel(Place, Place + Direction * RayCm, ECC_Visibility, Params);
	};
	// Fast immer ist über einem nichts, dann genügt ein Strahl.
	if (IsFree(FVector::UpVector))
	{
		return 1.0;
	}
	// Unter einer Brücke kommt das Licht von der Seite, im Tunnel nicht.
	constexpr int32 SideCount = 4;
	int32 FreeCount = 0;
	for (int32 Index = 0; Index < SideCount; ++Index)
	{
		const double Angle = UE_DOUBLE_TWO_PI * (Index + 0.5) / SideCount;
		FreeCount += IsFree(FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.5).GetSafeNormal()) ? 1 : 0;
	}
	return static_cast<double>(FreeCount) / (SideCount + 1);
}

double USLNightLightSubsystem::GetDaylightLx(const FVector& Place, const AActor* Ignored) const
{
	// Ohne Himmel ist es Tag, wie in ReadDaylightLx.
	const double SkyLx = SkyRig.IsValid() ? SkyRig->GetGroundLuxAt(Place) : UE_BIG_NUMBER;
	return SkyLx * GetOpenSky01(Place, Ignored);
}

void USLNightLightSubsystem::Update(double InDaylightLx, double TotalHours, double DeltaTime)
{
	constexpr double DayLengthHours = 24.0;
	const bool bJump = LastTotalHours < 0.0 || FMath::Abs(TotalHours - LastTotalHours) > Settings->JumpHours;
	LastTotalHours = TotalHours;
	NowSec += DeltaTime;
	World.Hour = TotalHours - DayLengthHours * FMath::FloorToDouble(TotalHours / DayLengthHours);
	World.Night = FMath::FloorToInt32((TotalHours - DayLengthHours / 2.0) / DayLengthHours);

	const bool bDark = InDaylightLx < (World.bDark ? Settings->SwitchOffLx : Settings->SwitchOnLx);
	if (bDark != World.bDark || bJump)
	{
		DarkAtSec = bJump ? NowSec - FSLLightWorld::LongAgoSec : NowSec;
		World.bDark = bDark;
		AskAgain(INDEX_NONE);
	}
	for (FLight& Item : Lights)
	{
		if (Item.AskAtSec <= NowSec)
		{
			Item.AskAtSec = NowSec + Item.Light->ShowWorld(MakeWorld(Groups[Item.Group]));
		}
	}
	ShowFarLights();
}

void USLNightLightSubsystem::ShowFarLights()
{
	ASLPowerGrid* const Shown = Grid.Get();
	if (Shown == nullptr)
	{
		return;
	}
	for (int32 Group = 0; Group < Groups.Num(); ++Group)
	{
		const FSLLightWorld View = MakeWorld(Groups[Group]);
		const double Spread01 = Settings->SwitchSpreadSec > 0.0f ? FMath::Clamp(View.DarkSec / Settings->SwitchSpreadSec, 0.0, 1.0) : 1.0;
		const double Power01 = View.bPowered ? 1.0 : FMath::Clamp(1.0 - View.PowerSec / FSLLampSwitch::PowerFadeSec, 0.0, 1.0);
		// Wer abends zuerst angeht, geht morgens zuerst aus.
		Shown->ShowFarLights(Group, View.bDark ? 0.0 : Spread01, View.bDark ? Spread01 : 1.0, Power01);
	}
}

FSLLightWorld USLNightLightSubsystem::MakeWorld(const FGroup& Group) const
{
	FSLLightWorld View = World;
	View.DarkSec = FMath::Min(NowSec - DarkAtSec, FSLLightWorld::LongAgoSec);
	View.bPowered = Group.bPowered;
	View.PowerSec = FMath::Min(NowSec - Group.ChangedAtSec, FSLLightWorld::LongAgoSec);
	return View;
}

void USLNightLightSubsystem::AskAgain(int32 Group)
{
	for (FLight& Item : Lights)
	{
		if (Group == INDEX_NONE || Item.Group == Group)
		{
			Item.AskAtSec = NowSec;
		}
	}
}

void USLNightLightSubsystem::AddLight(ISLNightLight& Light)
{
	if (Lights.ContainsByPredicate([&Light](const FLight& Item) { return Item.Light == &Light; }))
	{
		return;
	}
	FLight& Item = Lights.AddDefaulted_GetRef();
	Item.Light = &Light;
	Item.Group = FindGroup(Light.GetLightPlace());
	// Sofort zeigen, sonst brennt eine frisch geladene Laterne ein Bild lang am hellen Tag.
	Item.AskAtSec = NowSec + Light.ShowWorld(MakeWorld(Groups[Item.Group]));
}

void USLNightLightSubsystem::RemoveLight(const ISLNightLight& Light)
{
	const int32 Index = Lights.IndexOfByPredicate([&Light](const FLight& Item) { return Item.Light == &Light; });
	if (Index != INDEX_NONE)
	{
		Lights.RemoveAtSwap(Index);
	}
}

void USLNightLightSubsystem::SetGrid(ASLPowerGrid* InGrid)
{
	Grid = InGrid;
	// Ein ausgefallenes Viertel bleibt dunkel, auch wenn sein Netz erst nach dem Spielstand geladen wird.
	const TArray<FGroup> Old = MoveTemp(Groups);
	Groups.Reset();
	if (InGrid != nullptr)
	{
		for (const FSLPowerGroup& Source : InGrid->GetGroups())
		{
			Groups.AddDefaulted_GetRef().Name = Source.Name;
		}
	}
	if (Groups.IsEmpty())
	{
		Groups.AddDefaulted_GetRef().Name = FName(*FString::Printf(TEXT("%s_01"), *Settings->GroupPrefix));
	}
	for (FGroup& Group : Groups)
	{
		if (const FGroup* const Known = Old.FindByPredicate([&Group](const FGroup& Item) { return Item.Name == Group.Name; }))
		{
			Group = *Known;
		}
	}
	for (FLight& Item : Lights)
	{
		Item.Group = FindGroup(Item.Light->GetLightPlace());
	}
	AskAgain(INDEX_NONE);
}

int32 USLNightLightSubsystem::FindGroup(const FVector& Place) const
{
	const ASLPowerGrid* const Known = Grid.Get();
	return Known != nullptr ? FMath::Max(FSLPowerPlan::Find(Known->GetGroups(), Place), 0) : 0;
}

USLNightLightSubsystem::FGroup* USLNightLightSubsystem::FindGroupByName(FName Name)
{
	return Groups.FindByPredicate([Name](const FGroup& Group) { return Group.Name == Name; });
}

FName USLNightLightSubsystem::GetPowerGroup(const FVector& Place) const
{
	return Groups[FindGroup(Place)].Name;
}

bool USLNightLightSubsystem::HasPower(const FVector& Place) const
{
	return Groups[FindGroup(Place)].bPowered;
}

bool USLNightLightSubsystem::SetPower(FName Group, bool bOn)
{
	FGroup* const Found = FindGroupByName(Group);
	if (Found == nullptr)
	{
		return false;
	}
	if (Found->bPowered != bOn)
	{
		Found->bPowered = bOn;
		Found->ChangedAtSec = NowSec;
		AskAgain(static_cast<int32>(Found - Groups.GetData()));
	}
	return true;
}

double USLNightLightSubsystem::GetLampLx(const FVector& Place, const FVector& Normal) const
{
	double Lx = 0.0;
	for (const FLight& Item : Lights)
	{
		// Fenster zählen nicht mit, ihr Licht ist auf der Straße kaum zu messen.
		if (const USLLampComponent* const Lamp = Item.Light->AsLamp())
		{
			Lx += Lamp->GetLx(Place, Normal);
		}
	}
	for (const TWeakObjectPtr<USLHeadlightComponent>& Item : Headlights)
	{
		Lx += Item.IsValid() ? Item->GetLx(Place, Normal) : 0.0;
	}
	return Lx;
}

void USLNightLightSubsystem::AddHouse(AActor& House)
{
	if (!ensureMsgf(Cast<ISLLitHouse>(&House) != nullptr, TEXT("%s hat keine Fenster (ISLLitHouse)"), *House.GetName()) || House.FindComponentByClass<USLWindowLightComponent>() != nullptr)
	{
		return;
	}
	NewObject<USLWindowLightComponent>(&House)->RegisterComponent();
}

void USLNightLightSubsystem::SetHeadlights(AActor& Vehicle, ESLHeadlights Mode)
{
	USLHeadlightComponent* Component = Vehicle.FindComponentByClass<USLHeadlightComponent>();
	if (Component == nullptr)
	{
		if (Mode == ESLHeadlights::Off)
		{
			return;
		}
		Component = NewObject<USLHeadlightComponent>(&Vehicle);
		Component->SetupAttachment(Vehicle.GetRootComponent());
		Component->RegisterComponent();
		Headlights.RemoveAll([](const TWeakObjectPtr<USLHeadlightComponent>& Item) { return !Item.IsValid(); });
		Headlights.Add(Component);
	}
	Component->SetMode(Mode);
}

ESLHeadlights USLNightLightSubsystem::GetHeadlights(const AActor& Vehicle) const
{
	const USLHeadlightComponent* const Component = Vehicle.FindComponentByClass<USLHeadlightComponent>();
	return Component != nullptr ? Component->GetMode() : ESLHeadlights::Off;
}

TArray<FName> USLNightLightSubsystem::GetGroupNames() const
{
	TArray<FName> Names;
	for (const FGroup& Group : Groups)
	{
		Names.Add(Group.Name);
	}
	return Names;
}

bool USLNightLightSubsystem::IsGroupPowered(FName Group) const
{
	return Groups.ContainsByPredicate([Group](const FGroup& Item) { return Item.Name == Group && Item.bPowered; });
}

int32 USLNightLightSubsystem::GetLightCount(FName Group) const
{
	int32 Count = 0;
	for (const FLight& Item : Lights)
	{
		Count += Groups[Item.Group].Name == Group ? 1 : 0;
	}
	return Count;
}

void USLNightLightSubsystem::WriteSave(FArchive& Ar)
{
	TArray<FName> DarkGroups;
	for (const FGroup& Group : Groups)
	{
		if (!Group.bPowered)
		{
			DarkGroups.Add(Group.Name);
		}
	}
	Ar << DarkGroups;
}

void USLNightLightSubsystem::ReadSave(FArchive& Ar, int32 Version)
{
	TArray<FName> DarkGroups;
	Ar << DarkGroups;
	for (FGroup& Group : Groups)
	{
		Group.bPowered = !DarkGroups.Contains(Group.Name);
		Group.ChangedAtSec = NowSec - FSLLightWorld::LongAgoSec;
	}
	AskAgain(INDEX_NONE);
}
