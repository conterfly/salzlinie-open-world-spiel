#include "SLFxSubsystem.h"

#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/PointLightComponent.h"
#include "Data/SLSurfaceTable.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/SLGroundTracks.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "Interfaces/SLWeather.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/PackageName.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Perf/SLTimingScope.h"
#include "SLEventBus.h"
#include "SLFxBurstComponent.h"
#include "SLFxDef.h"
#include "SLFxSettings.h"
#include "SLFxTags.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLMaterialParameterSubsystem.h"
#include "SLRainSplashComponent.h"
#include "SLRenderCsv.h"
#include "SLServices.h"
#include "SLWeatherSubsystem.h"
#include "Stats/Stats.h"

namespace
{
	constexpr double FxCmPerM = 100.0;

	/** Boden, der so steil ist, gilt als Wand. Darunter wird der echte Boden gesucht. */
	constexpr double WallNormalZ = 0.5;

	/** Stellt die Option Effekte aus DA_QualityPresets (Modul 030). */
	TAutoConsoleVariable<float> CVarAmount(TEXT("sl.Fx.Amount"), 1.0f, TEXT("Menge der Teilchen, 0.1 bis 2, 1 = Grundeinstellung"));

	/** Weit unter der Quelle: Hier prallt nichts mehr auf. */
	constexpr double NoGroundCm = 100000.0;

	/** Steigt von 0 bei From auf 1 bei To. */
	float GetShare(double Value, double From, double To)
	{
		return static_cast<float>(FMath::Clamp((Value - From) / FMath::Max(To - From, UE_DOUBLE_SMALL_NUMBER), 0.0, 1.0));
	}
}

const USLFxSettings& USLFxSubsystem::LoadSettings()
{
	const TSoftObjectPtr<USLFxSettings>& Asset = GetDefault<USLFxSubsystem>()->SettingsAsset;
	const USLFxSettings* Loaded = Asset.Get();
	if (Loaded == nullptr && !Asset.IsNull() && FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: Der ganze Katalog passt in 20 MB und wird während der Ladeanzeige geladen.
		Loaded = Asset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		static bool bIsReported = false;
		UE_CLOG(!bIsReported, LogSLRender, Warning, TEXT("DA_FxSettings fehlt (%s), es gibt keine Partikel. Tools/CreateAssets.ps1 legt es an"), *Asset.ToString());
		bIsReported = true;
		Loaded = GetDefault<USLFxSettings>();
	}
	return *Loaded;
}

void USLFxSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Settings = &LoadSettings();
	Budget = NewObject<USLFxBudget>(this);
	Budget->SetUp(*Settings);
	for (const USLFxDef* const Def : Settings->Effects)
	{
		if (Def != nullptr)
		{
			Defs.Add(Def->Effect, Def);
			// Gekaufte Effekte gleich mitladen, sonst ruckelt es beim ersten Mal.
			if (!Def->System.IsNull())
			{
				Def->System.LoadSynchronous();
			}
		}
	}
	RegisterServices();
}

void USLFxSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Je nach Startweg (z. B. PIE) kennt die Welt ihre Spielinstanz in Initialize noch nicht.
	RegisterServices();
	if (USLEventBus* const Bus = USLEventBus::Get(this); Bus != nullptr && !WeatherHandle.IsValid())
	{
		WeatherHandle = Bus->Subscribe(SLTags::Event_Weather_Changed, FSLEventDelegate::CreateUObject(this, &USLFxSubsystem::HandleWeatherChanged));
	}
	RainMmH = USLServices::Find<ISLWeather>(this)->GetWeather().RainMmH;
}

void USLFxSubsystem::Deinitialize()
{
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		Bus->Unsubscribe(WeatherHandle);
	}
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Unregister<ISLEffects>(this);
	}
	Effects.Reset();
	FreeBursts.Reset();
	Super::Deinitialize();
}

bool USLFxSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USLFxSubsystem::RegisterServices()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Register<ISLEffects>(this);
	}
}

TStatId USLFxSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLFxSubsystem, STATGROUP_Tickables);
}

void USLFxSubsystem::HandleWeatherChanged(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	// Den Ablauf dazwischen liest Tick, hier zählt nur, dass sofort etwas geschieht.
	RainMmH = USLServices::Find<ISLWeather>(this)->GetWeather().RainMmH;
	GustWaitSec = 0.0;
}

void USLFxSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SL_TIMING_SCOPE(SLRender, Fx, Gameplay);
	FSLFxView Seen = View;
	const APlayerController* const Player = GetWorld()->GetFirstPlayerController();
	if (Player != nullptr && Player->PlayerCameraManager != nullptr)
	{
		int32 Width = 0;
		int32 Height = 0;
		Player->GetViewportSize(Width, Height);
		Seen.Place = Player->PlayerCameraManager->GetCameraLocation();
		if (Width > 0 && Height > 0)
		{
			const double HalfAngle = FMath::DegreesToRadians(FMath::Clamp(static_cast<double>(Player->PlayerCameraManager->GetFOVAngle()), 5.0, 170.0) / 2.0);
			Seen.PixelScale = Width / 2.0 / FMath::Tan(HalfAngle);
			Seen.ScreenPixels = static_cast<double>(Width) * Height;
		}
	}
	Update(Seen, DeltaTime);
}

void USLFxSubsystem::Update(const FSLFxView& InView, double DeltaTime)
{
	View = InView;
	NowSec += DeltaTime;
	const USLWeatherSubsystem* const Sky = GetWorld()->GetSubsystem<USLWeatherSubsystem>();
	const FSLWeatherState Weather = USLServices::Find<ISLWeather>(this)->GetWeather();
	WindMs = Sky != nullptr ? Sky->GetGustWindMs() : Weather.WindMs;
	RainMmH = Weather.RainMmH;
	WriteClock();

	for (int32 Index = Effects.Num() - 1; Index >= 0; --Index)
	{
		FEffect& Effect = Effects[Index];
		if (Effect.EndSec <= NowSec)
		{
			Hide(Effect);
			Effects.RemoveAtSwap(Index);
			continue;
		}
		if (!Effect.bLoops)
		{
			continue;
		}
		const double DistanceCm = FVector::Dist(Effect.Place, View.Place);
		// Etwas Abstand zwischen An und Aus, sonst flackert ein Feuer an der Grenze.
		constexpr double KeepShare = 1.1;
		const double RangeCm = Effect.Def->RangeM * FxCmPerM;
		if (Effect.bShown && DistanceCm > RangeCm * KeepShare)
		{
			Hide(Effect);
		}
		else if (!Effect.bShown && DistanceCm <= RangeCm && Effect.RetrySec <= NowSec && GetActiveCount(Effect.Def->Effect) < Effect.Def->MaxCount)
		{
			Show(Effect);
		}
		for (USLFxBurstComponent* const Burst : Effect.Bursts)
		{
			Burst->Rebase(GetClock());
		}
	}
	BlowGusts(DeltaTime);
	ApplyBudget(DeltaTime);
	ShowLights();
	ShowSplashes();
}

void USLFxSubsystem::ShowSplashes()
{
	if (Splashes == nullptr)
	{
		// Erst der erste Regen legt sie an.
		AActor* const Owner = RainMmH > 0.0 && Settings->SplashMesh != nullptr && Settings->SplashMaterial != nullptr ? GetStage() : nullptr;
		if (Owner == nullptr)
		{
			return;
		}
		Splashes = NewObject<USLRainSplashComponent>(Owner);
		Splashes->SetUp(*Settings->SplashMesh, *Settings->SplashMaterial);
		Splashes->RegisterComponent();
	}
	Splashes->Show(View.Place, FMath::Clamp(RainMmH / Settings->FullSplashMmH, 0.0, 1.0));
}

void USLFxSubsystem::WriteClock() const
{
	if (USLMaterialParameterSubsystem* const Params = GetWorld()->GetSubsystem<USLMaterialParameterSubsystem>())
	{
		Params->SetFxClock(GetClock());
	}
}

const USLFxDef* USLFxSubsystem::FindDef(const FGameplayTag& Effect) const
{
	const USLFxDef* const* const Found = Defs.Find(Effect);
	return Found != nullptr ? *Found : nullptr;
}

int32 USLFxSubsystem::GetActiveCount() const
{
	int32 Count = 0;
	for (const FEffect& Effect : Effects)
	{
		Count += Effect.bShown ? 1 : 0;
	}
	return Count;
}

int32 USLFxSubsystem::GetActiveCount(const FGameplayTag& Tag) const
{
	int32 Count = 0;
	for (const FEffect& Effect : Effects)
	{
		Count += Effect.bShown && Effect.Def->Effect == Tag ? 1 : 0;
	}
	return Count;
}

TArray<const USLFxBurstComponent*> USLFxSubsystem::GetShown() const
{
	TArray<const USLFxBurstComponent*> Shown;
	for (const FEffect& Effect : Effects)
	{
		for (const USLFxBurstComponent* const Burst : Effect.Bursts)
		{
			Shown.Add(Burst);
		}
	}
	return Shown;
}

bool USLFxSubsystem::Play(const FGameplayTag& Effect, const FVector& Place, const FVector& Normal, float Strength01, const FVector& MoveMs)
{
	FEffect Fresh;
	Fresh.Place = Place;
	Fresh.Axis = Normal;
	Fresh.Strength01 = Strength01;
	Fresh.MoveMs = MoveMs;
	return Add(Effect, MoveTemp(Fresh)) != 0;
}

bool USLFxSubsystem::PlayImpact(const FVector& Place, const FVector& Normal, float Strength01)
{
	return Play(GetImpactEffect(USLServices::Find<ISLSurfaceQuery>(this)->QuerySurface(Place).Type), Place, Normal, Strength01);
}

int32 USLFxSubsystem::Start(const FGameplayTag& Effect, const FVector& Place, const FVector& Normal, float Strength01)
{
	FEffect Fresh;
	Fresh.Place = Place;
	Fresh.Axis = Normal;
	Fresh.Strength01 = Strength01;
	Fresh.bLoops = true;
	return Add(Effect, MoveTemp(Fresh));
}

void USLFxSubsystem::Stop(int32 EffectId)
{
	FEffect* const Effect = Effects.FindByPredicate([EffectId](const FEffect& Item) { return Item.Id == EffectId; });
	if (Effect == nullptr || !Effect->bLoops)
	{
		return;
	}
	Effect->bLoops = false;
	Effect->EndSec = NowSec;
	for (USLFxBurstComponent* const Burst : Effect->Bursts)
	{
		Burst->StopAt(GetClock());
		Effect->EndSec = FMath::Max(Effect->EndSec, NowSec + Burst->GetBurst().LifeSec);
	}
	Effect->BornSec = NowSec;
	if (UNiagaraComponent* const Niagara = Effect->Niagara.Get())
	{
		Niagara->Deactivate();
	}
}

int32 USLFxSubsystem::Add(const FGameplayTag& Tag, FEffect&& Effect)
{
	Effect.Def = FindDef(Tag);
	if (Effect.Def == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("Effekt %s steht nicht im Katalog"), *Tag.ToString());
		return 0;
	}
	Effect.Axis = Effect.Axis.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	Effect.Strength01 = FMath::Clamp(Effect.Strength01, 0.0f, 1.0f);
	Effect.BornSec = NowSec;
	const bool bNear = FVector::DistSquared(Effect.Place, View.Place) <= FMath::Square(Effect.Def->RangeM * FxCmPerM);
	if (!Effect.bLoops && !bNear)
	{
		return 0;
	}
	if (GetActiveCount(Tag) >= Effect.Def->MaxCount)
	{
		int32 Oldest = INDEX_NONE;
		for (int32 Index = 0; Index < Effects.Num(); ++Index)
		{
			const FEffect& Other = Effects[Index];
			if (Other.Def == Effect.Def && Other.bShown && !Other.bLoops && (Oldest == INDEX_NONE || Other.BornSec < Effects[Oldest].BornSec))
			{
				Oldest = Index;
			}
		}
		if (Oldest != INDEX_NONE)
		{
			Hide(Effects[Oldest]);
			Effects.RemoveAtSwap(Oldest);
		}
		else if (!Effect.bLoops)
		{
			return 0;
		}
	}
	Effect.EndSec = Effect.bLoops ? UE_BIG_NUMBER : NowSec;
	Effect.Id = ++LastId;
	const bool bFits = bNear && GetActiveCount(Tag) < Effect.Def->MaxCount && Show(Effect);
	if (!bFits && !Effect.bLoops)
	{
		return 0;
	}
	Effects.Add(MoveTemp(Effect));
	return LastId;
}

bool USLFxSubsystem::Show(FEffect& Effect)
{
	const USLFxDef& Def = *Effect.Def;
	if (UNiagaraSystem* const System = Def.System.Get())
	{
		UNiagaraComponent* const Niagara = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), System, Effect.Place, Effect.Axis.Rotation(), FVector::OneVector,
			/*bAutoDestroy*/ false, /*bAutoActivate*/ true, ENCPoolMethod::AutoRelease);
		Effect.Niagara = Niagara;
		Effect.bShown = Niagara != nullptr;
		// Wie lange es wirklich dauert, weiß nur das System selbst. Danach zählt es hier nicht mehr mit.
		constexpr double GuessSec = 5.0;
		Effect.EndSec = Effect.bLoops ? Effect.EndSec : NowSec + GuessSec;
		return Effect.bShown;
	}
	if (Settings->Meshes.Num() != UE_ARRAY_COUNT(USLFxBurstComponent::QuadCounts) || Settings->Materials.Num() != static_cast<int32>(ESLFxLook::Count))
	{
		return false;
	}
	const FLinearColor GroundColor = Def.GroundColor01 > 0.0f ? GetGroundColor(Effect.Place) : FLinearColor::White;
	const float ChosenAmount = FMath::Clamp(CVarAmount.GetValueOnGameThread(), 0.1f, 2.0f);
	for (int32 Index = 0; Index < Def.Parts.Num(); ++Index)
	{
		const FSLFxPart* const Part = Settings->FindPart(Def.Parts[Index]);
		if (!ensureMsgf(Part != nullptr, TEXT("%s: Baustein %s fehlt in DA_FxSettings"), *Def.GetName(), *Def.Parts[Index].ToString()))
		{
			continue;
		}
		// Der Rest entscheidet mit dem Zufall. So wird auch aus einer Wolke manchmal keine.
		constexpr float LeastShare = 0.35f;
		const double Wanted = Def.ParticleCount[Index] * FMath::Lerp(LeastShare, 1.0f, Effect.Strength01) * Budget->GetAmount01() * ChosenAmount;
		const int32 Largest = USLFxBurstComponent::QuadCounts[UE_ARRAY_COUNT(USLFxBurstComponent::QuadCounts) - 1];
		const int32 Count = FMath::Clamp(FMath::FloorToInt32(Wanted + Random.GetFraction()), 0, Largest);
		if (Count == 0)
		{
			continue;
		}
		int32 MeshIndex = 0;
		while (USLFxBurstComponent::QuadCounts[MeshIndex] < Count)
		{
			++MeshIndex;
		}
		UStaticMesh* const Mesh = Settings->Meshes[MeshIndex];
		UMaterialInterface* const Material = Settings->Materials[static_cast<int32>(Part->Look)];
		USLFxBurstComponent* const Burst = Mesh != nullptr && Material != nullptr ? TakeBurst() : nullptr;
		if (Burst == nullptr)
		{
			continue;
		}
		const FSLFxBurst Values = MakeBurst(Effect, *Part, Index, Count, GroundColor);
		Burst->Play(Values, Effect.Place, *Mesh, *Material);
		Effect.Bursts.Add(Burst);
		Effect.EndSec = Effect.bLoops ? Effect.EndSec : FMath::Max(Effect.EndSec, NowSec + FSLFxFlight::GetLengthSec(Values));
	}
	Effect.bShown = !Effect.Bursts.IsEmpty();
	return Effect.bShown;
}

void USLFxSubsystem::Hide(FEffect& Effect)
{
	for (USLFxBurstComponent* const Burst : Effect.Bursts)
	{
		Burst->Hide();
		FreeBursts.Add(Burst);
	}
	Effect.Bursts.Reset();
	if (UNiagaraComponent* const Niagara = Effect.Niagara.Get())
	{
		Niagara->Deactivate();
	}
	Effect.Niagara.Reset();
	Effect.bShown = false;
}

FSLFxBurst USLFxSubsystem::MakeBurst(const FEffect& Effect, const FSLFxPart& Part, int32 PartIndex, int32 Count, const FLinearColor& GroundColor)
{
	const USLFxDef& Def = *Effect.Def;
	// Schwache Effekte sind auch kleiner und langsamer, nicht nur dünner.
	constexpr float WeakShare = 0.6f;
	const float Force = FMath::Lerp(WeakShare, 1.0f, Effect.Strength01);
	const float SizeShare = Def.SizeFactor[PartIndex] * Force;
	const float SpeedShare = Def.SpeedFactor[PartIndex] * Force * static_cast<float>(FxCmPerM);
	constexpr float GravityCmS2 = 981.0f;
	constexpr int32 SeedCount = 4096;

	FSLFxBurst Burst;
	Burst.StartSec = static_cast<float>(GetClock());
	Burst.StopSec = Effect.bLoops ? FSLFxFlight::Endless : -1.0f;
	Burst.LifeSec = Part.LifeSec * Def.LifeFactor[PartIndex];
	Burst.BirthSec = Part.BirthSec;
	Burst.Axis = FVector3f(Effect.Axis);
	Burst.CosSpread = FMath::Cos(FMath::DegreesToRadians(Part.SpreadDeg));
	Burst.Move = FVector3f(Effect.MoveMs * (FxCmPerM * Part.Move01));
	Burst.Source = Part.SourceCm * SizeShare;
	Burst.MinSpeed = Part.MinSpeedMps * SpeedShare;
	Burst.MaxSpeed = FMath::Max(Part.MaxSpeedMps, Part.MinSpeedMps) * SpeedShare;
	Burst.Drag = FMath::Max(Part.DragFactor, 0.05f);
	Burst.Lift = Part.LiftFactor * GravityCmS2;
	Burst.Air = FVector3f(WindMs * (FxCmPerM * Part.Wind01));
	Burst.Swirl = Part.SwirlCm * SizeShare;

	FVector GroundNormal;
	double GroundHeightCm = 0.0;
	FindGround(Effect, GroundNormal, GroundHeightCm);
	Burst.GroundX = static_cast<float>(GroundNormal.X);
	Burst.GroundY = static_cast<float>(GroundNormal.Y);
	Burst.GroundHeight = static_cast<float>(GroundHeightCm);
	Burst.Bounce = Part.Bounce01;

	Burst.StartSize = Part.StartSizeCm * SizeShare;
	Burst.EndSize = Part.EndSizeCm * SizeShare;
	Burst.SpinRad = FMath::DegreesToRadians(Part.SpinDeg);
	Burst.StreakSec = Part.StreakSec;

	const bool bGlows = Part.Look == ESLFxLook::Fire || Part.Look == ESLFxLook::Spark;
	const FLinearColor Own = Def.Colors[PartIndex].Equals(FLinearColor::White) ? Part.Color : Def.Colors[PartIndex];
	Burst.Color = bGlows || Part.Look == ESLFxLook::Drop ? Own : FMath::Lerp(Own, GroundColor, Def.GroundColor01);
	Burst.Color.A = Part.Opacity01;
	Burst.Count = static_cast<float>(Count);
	Burst.Seed = static_cast<float>(Random.RandHelper(SeedCount));
	Burst.Glow = Part.GlowCdM2;
	Burst.Shape = static_cast<float>(Part.Shape);
	return Burst;
}

void USLFxSubsystem::FindGround(const FEffect& Effect, FVector& OutNormal, double& OutHeightCm) const
{
	OutNormal = Effect.GroundNormal.Get(Effect.Axis);
	OutHeightCm = 0.0;
	if (OutNormal.Z >= WallNormalZ)
	{
		return;
	}
	OutNormal = FVector::UpVector;
	OutHeightCm = NoGroundCm;
	constexpr double SearchCm = 2000.0;
	constexpr double LiftCm = 5.0;
	FHitResult Hit;
	const FVector From = Effect.Place + Effect.Axis * LiftCm;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLFxGround), /*bTraceComplex*/ false);
	if (GetWorld()->LineTraceSingleByChannel(Hit, From, From - FVector::UpVector * SearchCm, ECC_Visibility, Params) && Hit.ImpactNormal.Z >= WallNormalZ)
	{
		OutNormal = Hit.ImpactNormal;
		OutHeightCm = FMath::Max(Effect.Place.Z - Hit.ImpactPoint.Z, 0.0);
	}
}

FLinearColor USLFxSubsystem::GetGroundColor(const FVector& Place) const
{
	const FGameplayTag Type = USLServices::Find<ISLSurfaceQuery>(this)->QuerySurface(Place).Type;
	const FSLSurfaceRow* const Row = Settings->Surfaces != nullptr ? Settings->Surfaces->FindRow(Type) : nullptr;
	return Row != nullptr ? Row->DustColor : FLinearColor::White;
}

AActor* USLFxSubsystem::GetStage()
{
	if (Stage == nullptr)
	{
		FActorSpawnParameters Params;
		Params.ObjectFlags |= RF_Transient;
		Stage = GetWorld()->SpawnActor<AActor>(Params);
	}
	return Stage;
}

USLFxBurstComponent* USLFxSubsystem::TakeBurst()
{
	if (!FreeBursts.IsEmpty())
	{
		return FreeBursts.Pop(EAllowShrinking::No);
	}
	AActor* const Owner = GetStage();
	if (Owner == nullptr)
	{
		return nullptr;
	}
	USLFxBurstComponent* const Burst = NewObject<USLFxBurstComponent>(Owner);
	Burst->RegisterComponent();
	AllBursts.Add(Burst);
	return Burst;
}

void USLFxSubsystem::ApplyBudget(double DeltaTime)
{
	TArray<FSLFxLoad> Loads;
	Loads.Reserve(Effects.Num());
	for (const FEffect& Effect : Effects)
	{
		if (!Effect.bShown)
		{
			continue;
		}
		FSLFxLoad& Load = Loads.AddDefaulted_GetRef();
		Load.Id = Effect.Id;
		Load.Priority = Effect.Def->Priority;
		Load.DistanceM = FVector::Dist(Effect.Place, View.Place) / FxCmPerM;
		for (const USLFxBurstComponent* const Burst : Effect.Bursts)
		{
			int32 ParticleCount = 0;
			const bool bLit = Burst->GetMaterial(0) == Settings->Materials[static_cast<int32>(ESLFxLook::Smoke)];
			Load.CostMs += Budget->Estimate(Burst->GetBurst(), Effect.Place, FSLFxFlight::GetPassedSec(Burst->GetBurst(), GetClock()), bLit, View, ParticleCount);
			Load.ParticleCount += ParticleCount;
		}
	}
	for (const FSLFxCut& Cut : Budget->Update(Loads, DeltaTime))
	{
		const int32 Index = Effects.IndexOfByPredicate([&Cut](const FEffect& Item) { return Item.Id == Cut.Id; });
		if (Cut.Keep01 > 0.0)
		{
			for (USLFxBurstComponent* const Burst : Effects[Index].Bursts)
			{
				Burst->SetKeep01(Cut.Keep01);
			}
			continue;
		}
		Hide(Effects[Index]);
		if (Effects[Index].bLoops)
		{
			constexpr double RetryAfterSec = 2.0;
			Effects[Index].RetrySec = NowSec + RetryAfterSec;
		}
		else
		{
			Effects.RemoveAtSwap(Index);
		}
	}
}

void USLFxSubsystem::ShowLights()
{
	TArray<const FEffect*> Glowing;
	for (const FEffect& Effect : Effects)
	{
		if (Effect.bShown && Effect.Def->LightCd > 0.0f)
		{
			Glowing.Add(&Effect);
		}
	}
	Glowing.Sort([this](const FEffect& Left, const FEffect& Right) { return FVector::DistSquared(Left.Place, View.Place) < FVector::DistSquared(Right.Place, View.Place); });
	const int32 Count = FMath::Min(Glowing.Num(), Settings->MaxLightCount);
	while (Lights.Num() < Count && Stage != nullptr)
	{
		UPointLightComponent* const Light = NewObject<UPointLightComponent>(Stage);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetUsingAbsoluteLocation(true);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetUseTemperature(true);
		Light->RegisterComponent();
		Lights.Add(Light);
	}
	for (int32 Index = 0; Index < Lights.Num(); ++Index)
	{
		UPointLightComponent& Light = *Lights[Index];
		Light.SetVisibility(Index < Count);
		if (Index >= Count)
		{
			continue;
		}
		const FEffect& Effect = *Glowing[Index];
		const double Age = NowSec - Effect.BornSec;
		// Feuer flackert in mehreren Takten zugleich, ein Knall verlischt.
		const double Beat = Effect.Id * 1.7;
		const double Flicker = 0.8 + 0.1 * FMath::Sin(NowSec * 11.0 + Beat) + 0.07 * FMath::Sin(NowSec * 23.0 + 2.0 * Beat) + 0.03 * FMath::Sin(NowSec * 47.0 + 3.0 * Beat);
		constexpr double FadeRate = 3.0;
		const double Level = Effect.bLoops ? Flicker : FMath::Exp(-FadeRate * Age / Effect.Def->LightSec);
		constexpr double RaiseShare = 0.06;
		const FVector Raise = FVector::UpVector * (Effect.Def->LightRangeM * FxCmPerM * RaiseShare);
		Light.SetWorldLocation(Effect.Place + Raise);
		Light.SetTemperature(Effect.Def->LightKelvin);
		Light.SetAttenuationRadius(static_cast<float>(Effect.Def->LightRangeM * FxCmPerM));
		Light.SetIntensity(static_cast<float>(Effect.Def->LightCd * Effect.Strength01 * Level));
	}
}

FGameplayTag USLFxSubsystem::GetImpactEffect(const FGameplayTag& Surface)
{
	const TPair<FGameplayTag, FGameplayTag> Pairs[] =
	{
		{ SLTags::Surface_Asphalt, SLFxTags::Impact_Asphalt }, { SLTags::Surface_Concrete, SLFxTags::Impact_Concrete }, { SLTags::Surface_Cobble, SLFxTags::Impact_Cobble },
		{ SLTags::Surface_Gravel, SLFxTags::Impact_Gravel }, { SLTags::Surface_Grass, SLFxTags::Impact_Grass }, { SLTags::Surface_Dirt, SLFxTags::Impact_Dirt },
		{ SLTags::Surface_Sand, SLFxTags::Impact_Sand }, { SLTags::Surface_Mud, SLFxTags::Impact_Mud }
	};
	for (const TPair<FGameplayTag, FGameplayTag>& Pair : Pairs)
	{
		if (Pair.Key == Surface)
		{
			return Pair.Value;
		}
	}
	return SLFxTags::Impact_Concrete;
}

void USLFxSubsystem::AddTireMotion(const FSLTireMotion& Motion, const FSLSurfaceState& Ground)
{
	constexpr double KmhPerMs = 3.6;
	const double SpeedKmh = Motion.MoveMs.Size() * KmhPerMs;
	const float Speed01 = GetShare(SpeedKmh, 0.0, Settings->FullDustKmh);
	const float Rub01 = GetShare(Motion.RubMs, 0.0, Settings->FullSmokeMps);
	// Ganz langsames Schieben, z. B. beim Rangieren, raucht nicht.
	constexpr float LeastRubMs = 1.5f;
	const bool bSlips = Motion.SlipPct >= Settings->SmokeSlipPct && Motion.RubMs >= LeastRubMs;
	const bool bFast = SpeedKmh >= Settings->DustFromKmh;
	const bool bWet = Ground.WetnessPct >= Settings->WetFromPct;

	FGameplayTag Tag;
	float Strength01 = 0.0f;
	if (Ground.SoftDepthCm <= 0.0f)
	{
		if (bWet && bFast)
		{
			Tag = SLFxTags::Tire_Spray;
			Strength01 = Speed01 * Ground.WetnessPct / 100.0f;
		}
		else if (!bWet && bSlips)
		{
			Tag = SLFxTags::Tire_Smoke;
			Strength01 = Rub01;
		}
	}
	else if (bFast || bSlips)
	{
		const bool bMud = Ground.Type == SLTags::Surface_Mud || Ground.MoisturePct >= Settings->MudFromPct;
		if (bMud)
		{
			Tag = SLFxTags::Tire_Mud;
		}
		else if (Ground.Type == SLTags::Surface_Sand)
		{
			Tag = SLFxTags::Tire_Sand;
		}
		else if (Ground.Type == SLTags::Surface_Gravel)
		{
			Tag = SLFxTags::Tire_Gravel;
		}
		else if (Ground.Type == SLTags::Surface_Grass)
		{
			// Rollen knickt das Gras nur um, erst Durchdrehen reißt es aus.
			Tag = bSlips ? FGameplayTag(SLFxTags::Tire_Grass) : FGameplayTag();
		}
		else
		{
			Tag = SLFxTags::Tire_Dust;
		}
		const float Loose01 = bMud ? 1.0f : FMath::Lerp(0.4f, 1.0f, Ground.Dust01);
		Strength01 = FMath::Max(Speed01 * Loose01, bSlips ? Rub01 : 0.0f);
	}
	if (!Tag.IsValid())
	{
		return;
	}
	double& NextSec = Wheels.FindOrAdd(TPair<FObjectKey, int32>(FObjectKey(Motion.Owner), Motion.Wheel), 0.0);
	if (NowSec < NextSec)
	{
		return;
	}
	NextSec = NowSec + Settings->TireStepSec;
	constexpr int32 TidyFromCount = 1024;
	if (Wheels.Num() > TidyFromCount)
	{
		// Wer länger nichts aufgewirbelt hat, fängt ohnehin sofort an.
		const double Now = NowSec;
		for (auto Iterator = Wheels.CreateIterator(); Iterator; ++Iterator)
		{
			if (Iterator.Value() < Now)
			{
				Iterator.RemoveCurrent();
			}
		}
	}

	FEffect Fresh;
	Fresh.Place = Motion.Place;
	Fresh.GroundNormal = Motion.Normal;
	Fresh.MoveMs = Motion.MoveMs;
	Fresh.Strength01 = Strength01;
	// Der Reifen schleudert nach hinten oben. Rauch steigt einfach auf.
	constexpr double BackShare = 0.9;
	const FVector Back = Tag == SLFxTags::Tire_Smoke ? FVector::ZeroVector : -Motion.MoveMs.GetSafeNormal() * BackShare;
	Fresh.Axis = Motion.Normal + Back;
	Add(Tag, MoveTemp(Fresh));
}

void USLFxSubsystem::AddStep(const FSLFootprint& Print, const FSLSurfaceState& Ground)
{
	constexpr float PuddleCm = 0.3f;
	constexpr float FullPuddleCm = 3.0f;
	constexpr float LeastDust01 = 0.15f;
	FGameplayTag Tag;
	float Strength01 = 0.0f;
	if (Ground.WaterDepthCm >= PuddleCm)
	{
		Tag = SLFxTags::Step_Splash;
		Strength01 = Ground.WaterDepthCm / FullPuddleCm;
	}
	else if (Ground.SoftDepthCm > 0.0f && Ground.MoisturePct >= Settings->MudFromPct)
	{
		Tag = SLFxTags::Step_Mud;
		Strength01 = Print.SinkCm / FullPuddleCm;
	}
	else if (Ground.Dust01 >= LeastDust01)
	{
		Tag = Ground.Type == SLTags::Surface_Sand ? FGameplayTag(SLFxTags::Step_Sand) : FGameplayTag(SLFxTags::Step_Dust);
		Strength01 = Ground.Dust01;
	}
	if (Tag.IsValid())
	{
		Play(Tag, Print.Place, Ground.Normal, Strength01);
	}
}

void USLFxSubsystem::BlowGusts(double DeltaTime)
{
	GustWaitSec -= DeltaTime;
	const double Speed = WindMs.Size2D();
	if (GustWaitSec > 0.0 || Speed < Settings->GustFromMps || RainMmH > 0.0)
	{
		return;
	}
	constexpr double FullGustMps = 20.0;
	constexpr double CalmWaitSec = 2.5;
	constexpr double StormWaitSec = 0.5;
	const float Force01 = GetShare(Speed, Settings->GustFromMps, FullGustMps);
	GustWaitSec = FMath::Lerp(CalmWaitSec, StormWaitSec, static_cast<double>(Force01)) * Random.FRandRange(0.6f, 1.4f);

	// Gegen den Wind, damit es am Spieler vorbeitreibt.
	constexpr double NearCm = 500.0;
	constexpr double FarCm = 2500.0;
	const FVector Upwind = -WindMs.GetSafeNormal2D();
	const FVector Place = View.Place + Upwind.RotateAngleAxis(Random.FRandRange(-90.0f, 90.0f), FVector::UpVector) * Random.FRandRange(NearCm, FarCm);
	constexpr double UpCm = 200.0;
	constexpr double DownCm = 1500.0;
	FHitResult Hit;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLFxGust), /*bTraceComplex*/ false);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Place + FVector::UpVector * UpCm, Place - FVector::UpVector * DownCm, ECC_Visibility, Params) || Hit.ImpactNormal.Z < WallNormalZ)
	{
		return;
	}
	const FSLSurfaceState Ground = USLServices::Find<ISLSurfaceQuery>(this)->QuerySurface(Hit.ImpactPoint);
	constexpr float LooseDust01 = 0.3f;
	const bool bDusty = Ground.Dust01 >= LooseDust01;
	const FGameplayTag Tag = bDusty ? (Ground.Type == SLTags::Surface_Sand ? FGameplayTag(SLFxTags::Tire_Sand) : FGameplayTag(SLFxTags::Tire_Dust)) : FGameplayTag(SLFxTags::Leaves_Gust);
	Play(Tag, Hit.ImpactPoint, Hit.ImpactNormal, FMath::Max(Force01, 0.3f), WindMs);
}
