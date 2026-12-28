#include "SLSkyRig.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"
#include "Interfaces/SLWorldClock.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLEventBus.h"
#include "SLGameplayTags.h"
#include "SLLightSettings.h"
#include "SLLog.h"
#include "SLMaterialParameterSubsystem.h"
#include "SLRenderCsv.h"
#include "SLServices.h"
#include "SLSunMath.h"

namespace
{
	constexpr double HoursPerDay = 24.0;

	/**
	 * Darunter beleuchtet die Sonne nur noch den Himmel und keine Flächen mehr, und der Mond wirft die Schatten.
	 * Zwei Lichter mit Schatten zugleich würden das Budget sprengen.
	 */
	constexpr double SunSetDeg = -1.0;

	void SetUpLight(UDirectionalLightComponent& Light, USceneComponent* Parent)
	{
		Light.SetupAttachment(Parent);
		Light.SetMobility(EComponentMobility::Movable);
		// Die Himmelsrichtung hängt nicht davon ab, wie der Actor in der Karte steht.
		Light.SetUsingAbsoluteRotation(true);
		// Richtungslichter rechnen immer in Lux.
		Light.Intensity = 0.0f;
		Light.LightColor = FColor::White;
		Light.bUseTemperature = false;
		Light.bAtmosphereSunLight = false;
		// Das Licht ist überall so hell wie am Boden der Karte. Nur so passt GetGroundLux zum Bild.
		Light.bPerPixelAtmosphereTransmittance = false;
	}

	void AimLight(UDirectionalLightComponent& Light, const FVector& DirectionToLight)
	{
		Light.SetWorldRotation((-DirectionToLight).Rotation());
	}
}

ASLSkyRig::ASLSkyRig()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	USceneComponent* const Root = GetRootComponent();

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SetUpLight(*SunLight, Root);
	SunLight->bAtmosphereSunLight = true;
	SunLight->AtmosphereSunLightIndex = 0;

	MoonLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("MoonLight"));
	SetUpLight(*MoonLight, Root);
	MoonLight->bAtmosphereSunLight = true;
	MoonLight->AtmosphereSunLightIndex = 1;
	MoonLight->CastShadows = false;

	StarLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("StarLight"));
	SetUpLight(*StarLight, Root);
	StarLight->SetRelativeRotation(FRotator(-90.0, 0.0, 0.0));
	StarLight->CastShadows = false;
	StarLight->bAffectReflection = false;
	StarLight->bAffectGlobalIllumination = false;

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("SkyAtmosphere"));
	Atmosphere->SetupAttachment(Root);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;
	SkyLight->Intensity = 1.0f;

	HeightFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("HeightFog"));
	HeightFog->SetupAttachment(Root);
	// Schwarz heißt: Der Dunst bekommt seine Farbe nur von Atmosphäre, Sonne und Mond.
	HeightFog->FogInscatteringLuminance = FLinearColor::Black;
	HeightFog->DirectionalInscatteringLuminance = FLinearColor::Black;

#if WITH_EDITORONLY_DATA
	// Der Himmel gilt überall und darf nicht mit einer Zelle der Karte verschwinden.
	bIsSpatiallyLoaded = false;
#endif
}

const USLLightSettings& ASLSkyRig::LoadSettings()
{
	const TSoftObjectPtr<USLLightSettings>& Asset = GetDefault<ASLSkyRig>()->SettingsAsset;
	const USLLightSettings* Loaded = nullptr;
	if (!Asset.IsNull() && FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: winziges Asset, wird vor dem ersten Bild gebraucht.
		Loaded = Asset.LoadSynchronous();
	}
	if (Loaded == nullptr)
	{
		UE_LOG(LogSLRender, Warning, TEXT("DA_LightSettings fehlt (%s), es gelten die Standardwerte. Tools/CreateAssets.ps1 legt es an"), *Asset.ToString());
		Loaded = GetDefault<USLLightSettings>();
	}
	return *Loaded;
}

void ASLSkyRig::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Settings = &LoadSettings();
	ApplySettings();
	ApplyTime(ReadTotalHours());
}

void ASLSkyRig::BeginPlay()
{
	Super::BeginPlay();
	// Bei Actors aus der Karte läuft OnConstruction im Spiel nicht.
	Settings = &LoadSettings();
	ApplySettings();
	ApplyTime(ReadTotalHours());

	if (USLEventBus* const EventBus = USLEventBus::Get(this))
	{
		HourHandle = EventBus->Subscribe(SLTags::Event_Time_HourChanged, FSLEventDelegate::CreateUObject(this, &ASLSkyRig::HandleHourChanged));
	}
}

void ASLSkyRig::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USLEventBus* const EventBus = USLEventBus::Get(this))
	{
		EventBus->Unsubscribe(HourHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ASLSkyRig::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SL_TIMING_SCOPE(SLRender, SkyRig, Gameplay);
	ApplyTime(ReadTotalHours());
}

void ASLSkyRig::HandleHourChanged(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	// Nach einem Zeitsprung (Schlafen, sl.Time.Set) stimmt der Himmel schon in diesem Frame, auch wenn die Uhr danach steht.
	ApplyTime(ReadTotalHours());
}

void ASLSkyRig::ApplySettings()
{
	for (UDirectionalLightComponent* const Light : { SunLight.Get(), MoonLight.Get() })
	{
		Light->SetLightSourceAngle(Settings->SourceAngleDeg);
	}
	HeightFog->SetFogDensity(Settings->FogDensityFactor);
	HeightFog->SetFogHeightFalloff(Settings->FogHeightFalloffFactor);
}

double ASLSkyRig::ReadTotalHours() const
{
	const USLServices* const Services = USLServices::Get(this);
	if (Services == nullptr || !Services->HasProvider<ISLWorldClock>())
	{
		return PreviewHour;
	}
	const ISLWorldClock* const Clock = Services->Find<ISLWorldClock>();
	return Clock->GetGameDay() * HoursPerDay + Clock->GetGameHour();
}

void ASLSkyRig::ApplyTime(double TotalHours)
{
	if (Settings == nullptr)
	{
		Settings = &LoadSettings();
	}

	const auto GetSun = [this](double Hours)
	{
		const int32 Day = FMath::FloorToInt32(Hours / HoursPerDay);
		return USLSunMath::GetSunDirection(Settings->LatitudeDeg, Settings->StartYearDay + Day, Hours - Day * HoursPerDay);
	};

	// Wer Schatten wirft, dreht sich in kleinen Schritten, damit die Virtual Shadow Maps dazwischen gültig bleiben.
	const double SnappedHours = USLSunMath::SnapHours(TotalHours, Settings->StepDeg);
	FVector Sun = GetSun(TotalHours);
	const double SunHeightDeg = USLSunMath::GetHeightDeg(Sun);
	const bool bSunUp = SunHeightDeg > SunSetDeg;
	if (bSunUp)
	{
		Sun = GetSun(SnappedHours);
	}
	AimLight(*SunLight, Sun);
	const FSLLightCurvePoint SunCurve = Settings->SampleCurve(SunHeightDeg);
	SunLight->SetIntensity(SunCurve.SunLx);
	SunLight->SetVisibility(SunLight->Intensity > 0.0f);

	// Diese Setter bauen das Licht in der Engine neu auf. Deshalb ein Wechsel je Auf- und Untergang, kein Überblenden.
	SunLight->SetDiffuseScale(bSunUp ? 1.0f : 0.0f);
	SunLight->SetSpecularScale(bSunUp ? 1.0f : 0.0f);
	SunLight->SetCastShadows(bSunUp);
	MoonLight->SetCastShadows(!bSunUp);

	const int32 MoonDay = FMath::FloorToInt32(SnappedHours / HoursPerDay);
	const double MoonAge01 = USLSunMath::GetMoonAge01(SnappedHours / HoursPerDay, Settings->MoonStartAgeDays, Settings->MoonPeriodDays);
	const FVector Moon = USLSunMath::GetMoonDirection(Settings->LatitudeDeg, Settings->StartYearDay + MoonDay, SnappedHours - MoonDay * HoursPerDay, MoonAge01);
	AimLight(*MoonLight, Moon);
	const float FullMoonLx = Settings->SampleCurve(USLSunMath::GetHeightDeg(Moon)).MoonLx;
	MoonLight->SetIntensity(static_cast<float>(FullMoonLx * USLSunMath::GetMoonLightShare01(MoonAge01)));
	MoonLight->SetVisibility(MoonLight->Intensity > 0.0f);

	StarLight->SetIntensity(SunCurve.NightLx);
	StarLight->SetVisibility(StarLight->Intensity > 0.0f);

	const UWorld* const World = GetWorld();
	if (USLMaterialParameterSubsystem* const Materials = World != nullptr ? World->GetSubsystem<USLMaterialParameterSubsystem>() : nullptr)
	{
		Materials->SetTimeOfDay(TotalHours);
	}
}

FVector ASLSkyRig::GetDirectionTo(const UDirectionalLightComponent& Light)
{
	return -Light.GetForwardVector();
}

FLinearColor ASLSkyRig::GetTransmittance(UDirectionalLightComponent& Light) const
{
	return Atmosphere->GetAtmosphereTransmitanceOnGroundAtPlanetTop(&Light);
}

double ASLSkyRig::GetGroundLuxFrom(UDirectionalLightComponent& Light) const
{
	if (!Light.GetVisibleFlag())
	{
		return 0.0;
	}
	const FVector Direction = GetDirectionTo(Light);
	const FLinearColor Color = GetTransmittance(Light);
	// Helligkeitsanteile von Rot, Grün und Blau nach Rec. 709
	const double Transmittance = 0.2126 * Color.R + 0.7152 * Color.G + 0.0722 * Color.B;
	const double DirectShare = Transmittance * FMath::Max(0.0, Direction.Z) * Light.DiffuseScale;
	const double SkyShare = Settings->SampleCurve(USLSunMath::GetHeightDeg(Direction)).SkyShare01;
	return Light.Intensity * (DirectShare + SkyShare * SkyLight->Intensity);
}

double ASLSkyRig::GetGroundLux() const
{
	if (Settings == nullptr)
	{
		return 0.0;
	}
	const double StarLux = StarLight->GetVisibleFlag() ? StarLight->Intensity : 0.0;
	return GetGroundLuxFrom(*SunLight) + GetGroundLuxFrom(*MoonLight) + StarLux;
}
