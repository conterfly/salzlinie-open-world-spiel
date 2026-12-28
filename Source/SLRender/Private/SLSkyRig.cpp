#include "SLSkyRig.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Interfaces/SLWorldClock.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLCloudController.h"
#include "SLCloudSettings.h"
#include "SLEventBus.h"
#include "SLFallComponent.h"
#include "SLFogMath.h"
#include "SLGameplayTags.h"
#include "SLLightSettings.h"
#include "SLLog.h"
#include "SLMaterialParameterSubsystem.h"
#include "SLRenderCsv.h"
#include "SLServices.h"
#include "SLSunMath.h"
#include "SLWeatherSettings.h"
#include "SLWeatherSubsystem.h"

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
	SunLight->bCastCloudShadows = true;

	MoonLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("MoonLight"));
	SetUpLight(*MoonLight, Root);
	MoonLight->bAtmosphereSunLight = true;
	MoonLight->AtmosphereSunLightIndex = 1;
	MoonLight->CastShadows = false;
	MoonLight->CloudScatteredLuminanceScale = FLinearColor::Black;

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
	// Räumlicher Nebel: Sonne und Blitze leuchten darin, Wolken werfen Schatten hinein. In den Lücken stehen Lichtstrahlen.
	HeightFog->bEnableVolumetricFog = true;
	HeightFog->VolumetricFogExtinctionScale = static_cast<float>(FSLFogMath::VolumeMatchFactor);
	HeightFog->VolumetricFogAlbedo = FColor::White;

	CloudLayer = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("CloudLayer"));
	CloudLayer->SetupAttachment(Root);
	// Sonst lädt jede Karte das Wolkenmaterial der Engine mit. Unseres kommt aus DA_CloudSettings.
	CloudLayer->Material = nullptr;
	CloudLayer->SetVisibility(false);

	SkyDome = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkyDome"));
	SkyDome->SetupAttachment(Root);
	SkyDome->SetMobility(EComponentMobility::Movable);
	// Der Sternenhimmel steht fest um den Nullpunkt der Karte, egal wo der Actor steht.
	SkyDome->SetUsingAbsoluteLocation(true);
	SkyDome->SetUsingAbsoluteRotation(true);
	SkyDome->SetUsingAbsoluteScale(true);
	SkyDome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SkyDome->SetGenerateOverlapEvents(false);
	SkyDome->SetCanEverAffectNavigation(false);
	SkyDome->SetCastShadow(false);
	SkyDome->bReceivesDecals = false;
	SkyDome->bAffectDynamicIndirectLighting = false;
	SkyDome->bAffectDistanceFieldLighting = false;
	SkyDome->bVisibleInRayTracing = false;

	Clouds = CreateDefaultSubobject<USLCloudController>(TEXT("Clouds"));

	Fall = CreateDefaultSubobject<USLFallComponent>(TEXT("Fall"));
	Fall->SetupAttachment(Root);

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
	ShownWeather = MAX_uint32;
	ApplyWeather(0.0, ReadCamera());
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
	const FVector Camera = ReadCamera();
	ApplyWeather(DeltaTime, Camera);
	Clouds->Advance(*CloudLayer, DeltaTime, Camera);
	ApplyTime(ReadTotalHours());
}

void ASLSkyRig::ApplyWeather(double Seconds, const FVector& Camera)
{
	const UWorld* const World = GetWorld();
	const USLWeatherSubsystem* const Weather = World != nullptr ? World->GetSubsystem<USLWeatherSubsystem>() : nullptr;
	if (Weather == nullptr)
	{
		return;
	}
	const FSLWeatherLook& Look = Weather->GetLook();
	if (ShownWeather != Weather->GetLookVersion())
	{
		ShownWeather = Weather->GetLookVersion();
		Clouds->SetSky(Look.Sky, 0.0f);
		ApplyFog(*Weather);
	}
	Clouds->SetFlash(Weather->GetFlashPlace(), Weather->GetFlashCdPerM2());
	Fall->Advance(Look.Values, Weather->GetGustWindMs(), Clouds->GetField().GetMeanSunShare01(FVector::UpVector), Weather->GetFlashCdPerM2(), Seconds, Camera);
}

void ASLSkyRig::ApplyFog(const USLWeatherSubsystem& Weather)
{
	const FSLWeatherValues& Values = Weather.GetLook().Values;
	HeightFog->SetFogDensity(static_cast<float>(FSLFogMath::GetDensity(Values.SightM)));
	HeightFog->SetFogHeightFalloff(Values.FogFalloffFactor);
	HeightFog->SetVolumetricFogAlbedo(Values.AirColor.ToFColor(/*bSRGB*/ true));
	HeightFog->SetSkyAtmosphereAmbientContributionColorScale(Values.AirColor);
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
	const USLWeatherSettings& WeatherSettings = USLWeatherSubsystem::LoadSettings();
	constexpr float RangeCmPerM = 100.0f;
	HeightFog->SetVolumetricFogDistance(WeatherSettings.FogRangeM * RangeCmPerM);
	HeightFog->SetVolumetricFogScatteringDistribution(WeatherSettings.FogForward01);
	Fall->SetUp(WeatherSettings);

	const USLCloudSettings& CloudSettings = Clouds->SetUp(*CloudLayer);
	Clouds->Advance(*CloudLayer, 0.0, ReadCamera());
	for (UDirectionalLightComponent* const Light : { SunLight.Get(), MoonLight.Get() })
	{
		// CloudShadowStrength würde die Wolken dünner rechnen. Dieser Wert mischt erst am Boden, hier stimmt die Lichtabnahme.
		Light->CloudShadowOnSurfaceStrength = CloudSettings.LightLoss01;
		Light->CloudShadowExtent = CloudSettings.ShadowRadiusKm;
		Light->MarkRenderStateDirty();
	}

	constexpr double CmPerKm = 100000.0;
	constexpr double DomeMeshRadiusCm = 100.0;
	SkyDome->SetStaticMesh(CloudSettings.DomeMesh);
	SkyDome->SetWorldScale3D(FVector(CloudSettings.DomeRadiusKm * CmPerKm / DomeMeshRadiusCm));
	SkyDome->SetWorldLocation(FVector::ZeroVector);
}

FVector ASLSkyRig::ReadCamera() const
{
	const UWorld* const World = GetWorld();
	return World != nullptr ? GetCamera(*World, GetActorLocation()) : GetActorLocation();
}

FVector ASLSkyRig::GetCamera(const UWorld& World, const FVector& Fallback)
{
	return World.ViewLocationsRenderedLastFrame.Num() > 0 ? World.ViewLocationsRenderedLastFrame[0] : Fallback;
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
	SelectShadowLight(bSunUp);

	const int32 MoonDay = FMath::FloorToInt32(SnappedHours / HoursPerDay);
	const double MoonAge01 = USLSunMath::GetMoonAge01(SnappedHours / HoursPerDay, Settings->MoonStartAgeDays, Settings->MoonPeriodDays);
	const FVector Moon = USLSunMath::GetMoonDirection(Settings->LatitudeDeg, Settings->StartYearDay + MoonDay, SnappedHours - MoonDay * HoursPerDay, MoonAge01);
	AimLight(*MoonLight, Moon);
	const float FullMoonLx = Settings->SampleCurve(USLSunMath::GetHeightDeg(Moon)).MoonLx;
	MoonLight->SetIntensity(static_cast<float>(FullMoonLx * USLSunMath::GetMoonLightShare01(MoonAge01)));
	MoonLight->SetVisibility(MoonLight->Intensity > 0.0f);

	// Für dieses Licht rechnet die Engine keine Wolken.
	StarLight->SetIntensity(static_cast<float>(SunCurve.NightLx * Clouds->GetField().GetMeanSunShare01(FVector::UpVector)));
	StarLight->SetVisibility(StarLight->Intensity > 0.0f);
	ApplyNightSky(TotalHours);

	const UWorld* const World = GetWorld();
	if (USLMaterialParameterSubsystem* const Materials = World != nullptr ? World->GetSubsystem<USLMaterialParameterSubsystem>() : nullptr)
	{
		Materials->SetTimeOfDay(TotalHours);
	}
}

void ASLSkyRig::ApplyNightSky(double TotalHours)
{
	const int32 Day = FMath::FloorToInt32(TotalHours / HoursPerDay);
	const int32 YearDay = Settings->StartYearDay + Day;
	const double SolarHour = TotalHours - Day * HoursPerDay;
	const FQuat Rotation = USLSunMath::GetStarRotation(Settings->LatitudeDeg, YearDay, SolarHour);
	SkyDome->SetWorldRotation(Rotation);

	const double MoonAge01 = USLSunMath::GetMoonAge01(TotalHours / HoursPerDay, Settings->MoonStartAgeDays, Settings->MoonPeriodDays);
	FSLNightView Night;
	Night.ToMoon = USLSunMath::GetMoonDirection(Settings->LatitudeDeg, YearDay, SolarHour, MoonAge01);
	Night.StarRotation = Rotation;
	// Die Sonne ist 400-mal so weit weg wie der Mond. Vom Mond aus steht sie deshalb in derselben Richtung wie von hier.
	Night.MoonToSun = USLSunMath::GetSunDirection(Settings->LatitudeDeg, YearDay, SolarHour);
	Clouds->SetNight(Night);
}

void ASLSkyRig::SelectShadowLight(bool bSun)
{
	const auto Select = [](UDirectionalLightComponent& Light, bool bSelected)
	{
		Light.SetCastShadows(bSelected);
		if (Light.bCastCloudShadows != static_cast<uint32>(bSelected))
		{
			// Beides hat keinen Setter. Schwarz heißt: Die Wolken rechnen nur mit einem Licht statt mit zwei.
			Light.bCastCloudShadows = bSelected;
			Light.CloudScatteredLuminanceScale = bSelected ? FLinearColor::White : FLinearColor::Black;
			Light.MarkRenderStateDirty();
		}
	};
	Select(*SunLight, bSun);
	Select(*MoonLight, !bSun);
}

FVector ASLSkyRig::GetDirectionTo(const UDirectionalLightComponent& Light)
{
	return -Light.GetForwardVector();
}

FLinearColor ASLSkyRig::GetTransmittance(UDirectionalLightComponent& Light) const
{
	return Atmosphere->GetAtmosphereTransmitanceOnGroundAtPlanetTop(&Light);
}

double ASLSkyRig::GetGroundLuxFrom(UDirectionalLightComponent& Light, const FVector* Location) const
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
	// Unter einer Wolke wird auch der Himmel dunkler, im Mittel im gleichen Verhältnis wie die Sonne.
	const FSLCloudField& Field = Clouds->GetField();
	const double CloudShare = Location != nullptr ? Field.GetSunShare01(*Location, Direction) : Field.GetMeanSunShare01(Direction);
	return Light.Intensity * (DirectShare + SkyShare * SkyLight->Intensity) * CloudShare;
}

double ASLSkyRig::SumGroundLux(const FVector* Location) const
{
	if (Settings == nullptr)
	{
		return 0.0;
	}
	const double StarLux = StarLight->GetVisibleFlag() ? StarLight->Intensity : 0.0;
	return GetGroundLuxFrom(*SunLight, Location) + GetGroundLuxFrom(*MoonLight, Location) + StarLux;
}

double ASLSkyRig::GetGroundLux() const
{
	return SumGroundLux(nullptr);
}

double ASLSkyRig::GetGroundLuxAt(const FVector& Location) const
{
	return SumGroundLux(&Location);
}
