#include "SLWeatherAssets.h"

#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Math/RandomStream.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/Paths.h"
#include "SLAssetWriter.h"
#include "SLClimateDef.h"
#include "SLCsvStructList.h"
#include "SLFallComponent.h"
#include "SLLightning.h"
#include "SLMaterialAssets.h"
#include "SLMaterialParams.h"
#include "SLMeshShape.h"
#include "SLSkyDome.h"
#include "SLStaticMeshWriter.h"
#include "SLWeatherDef.h"
#include "SLWeatherMaterials.h"
#include "SLWeatherSettings.h"

#define LOCTEXT_NAMESPACE "SLWeatherAssets"

namespace
{
	/** Namen wie im Enum ESLWeather, in derselben Reihenfolge. */
	const TCHAR* const WeatherNames[] = { TEXT("Clear"), TEXT("Fair"), TEXT("Cloudy"), TEXT("Overcast"), TEXT("Fog"), TEXT("Rain"), TEXT("Thunderstorm"), TEXT("Sandstorm") };
	static_assert(UE_ARRAY_COUNT(WeatherNames) == USLWeatherSettings::WeatherCount);

	const FName BoltSlot(TEXT("Lightning"));
	constexpr int32 BoltCount = 3;

	struct FClimate
	{
		const TCHAR* Name;
		FText DisplayName;
		TArray<FName> RegionIds;
	};

	/** Das erste gilt überall, wo keine Region genannt ist. Weitere Regionen kommen mit ihren Modulen dazu. */
	TArray<FClimate> GetClimates()
	{
		return
		{
			{ TEXT("Coast"), LOCTEXT("Coast", "K\u00fcste"), { FName(TEXT("Region.PortHalden")) } },
			{ TEXT("Desert"), LOCTEXT("Desert", "W\u00fcste"), {} },
			{ TEXT("Swamp"), LOCTEXT("Swamp", "S\u00fcmpfe"), {} },
			{ TEXT("Mountain"), LOCTEXT("Mountain", "Gebirge"), {} }
		};
	}

	/** nullptr, wenn das Asset nicht anlegbar ist. */
	template <typename AssetType>
	AssetType* FindOrCreateWeather(FSLWeatherAssets::FObjectSource Source, const FString& Name, bool& bOutIsNew)
	{
		bOutIsNew = false;
		return Cast<AssetType>(Source(AssetType::StaticClass(), Name, bOutIsNew));
	}

	bool BuildClimates(FSLWeatherAssets::FObjectSource Source, TArray<TObjectPtr<USLClimateDef>>& OutClimates)
	{
		for (const FClimate& Climate : GetClimates())
		{
			bool bIsNew = false;
			auto* const Def = FindOrCreateWeather<USLClimateDef>(Source, FString(TEXT("DA_Climate_")) + Climate.Name, bIsNew);
			if (Def == nullptr)
			{
				return false;
			}
			if (bIsNew)
			{
				Def->Id = FName(FString(TEXT("Climate.")) + Climate.Name);
				Def->DisplayName = Climate.DisplayName;
				Def->RegionIds = Climate.RegionIds;
				const FString MonthFile = FPaths::ProjectDir() / TEXT("SourceData/023_Wetter/SLClimateMonth_") + Climate.Name + TEXT(".csv");
				if (!FSLCsvStructList::ReadFile(MonthFile, *Def, GET_MEMBER_NAME_CHECKED(USLClimateDef, Months)))
				{
					return false;
				}
			}
			OutClimates.Add(Def);
		}
		return true;
	}

	/** Je Tropfen ein Quadrat von 2 cm am Startplatz. Was daraus wird, rechnet M_Precipitation. */
	TArray<FSLSkyDome::FQuad> MakeDrops()
	{
		FRandomStream Random(2300);
		TArray<FSLSkyDome::FQuad> Drops;
		Drops.Reserve(USLFallComponent::DropCount);
		for (int32 Index = 0; Index < USLFallComponent::DropCount; ++Index)
		{
			const bool bNear = Index % 2 == 0;
			const double Share = bNear ? USLFallComponent::NearShare : 1.0;
			const float Side = static_cast<float>(USLFallComponent::BoxSizeCm * Share);
			const float Height = static_cast<float>(USLFallComponent::BoxHeightCm * Share);
			const FVector3f Center(Side * (Random.GetFraction() - 0.5f), Side * (Random.GetFraction() - 0.5f), Height * (Random.GetFraction() - 0.5f));
			constexpr int32 MaxByte = 255;
			const int32 SpeedStep = Random.RandHelper(USLFallComponent::SpeedStepCount);
			// Gleichmäßig verteilt statt gewürfelt: Halbe Regenmenge zeigt dann genau die Hälfte der Tropfen. Blau heißt: gehört zum kleinen Volumen.
			const uint8 SpeedByte = static_cast<uint8>(SpeedStep * MaxByte / (USLFallComponent::SpeedStepCount - 1));
			const FColor Look(SpeedByte, static_cast<uint8>(Index / 2 % MaxByte), static_cast<uint8>(bNear ? MaxByte : 0), 0);
			const FVector3f Right(1.0f, 0.0f, 0.0f);
			const FVector3f Up(0.0f, 0.0f, 1.0f);
			Drops.Add({ { Center - Right + Up, Center - Right - Up, Center + Right - Up, Center + Right + Up }, Look });
		}
		return Drops;
	}

	/** Zickzack von oben nach unten. Jede Hälfte wird wieder geteilt und halb so weit verschoben. */
	TArray<FVector> MakeBoltPath(FRandomStream& Random, const FVector& Top, const FVector& Foot, int32 SplitCount)
	{
		constexpr double SwingShare = 0.11;
		TArray<FVector> Path = { Top, Foot };
		double SwingCm = FVector::Distance(Top, Foot) * SwingShare;
		for (int32 Split = 0; Split < SplitCount; ++Split)
		{
			TArray<FVector> Finer;
			for (int32 Index = 0; Index + 1 < Path.Num(); ++Index)
			{
				const FVector Shift(Random.FRandRange(-1.0f, 1.0f) * SwingCm, Random.FRandRange(-1.0f, 1.0f) * SwingCm, 0.0);
				Finer.Add(Path[Index]);
				Finer.Add((Path[Index] + Path[Index + 1]) * 0.5 + Shift);
			}
			Finer.Add(Path.Last());
			Path = MoveTemp(Finer);
			SwingCm *= 0.5;
		}
		return Path;
	}

	/** Dreikantiges Rohr entlang eines Wegs, zum Ende hin dünner. */
	void AddBoltTube(FSLMeshShape& Shape, TConstArrayView<FVector> Path, double StartRadiusCm, double EndRadiusCm)
	{
		const auto MakeRing = [&](int32 Index)
		{
			constexpr int32 SideCount = 3;
			const double RadiusCm = FMath::Lerp(StartRadiusCm, EndRadiusCm, static_cast<double>(Index) / (Path.Num() - 1));
			TArray<FVector> Ring;
			for (int32 Side = 0; Side < SideCount; ++Side)
			{
				const double AngleRad = UE_DOUBLE_TWO_PI * Side / SideCount;
				Ring.Add(Path[Index] + FVector(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0) * RadiusCm);
			}
			return Ring;
		};
		const int32 LastIndex = Path.Num() - 1;
		for (int32 Index = 0; Index < LastIndex; ++Index)
		{
			Shape.AddLoft(MakeRing(Index), MakeRing(Index + 1), BoltSlot, Index == 0 ? BoltSlot : NAME_None, Index + 1 == LastIndex ? BoltSlot : NAME_None);
		}
	}

	/** Hauptkanal bis in den Boden, dazu Äste, die auf halbem Weg enden. */
	FSLMeshShape MakeBolt(int32 Seed)
	{
		constexpr double MainRadiusCm = 100.0;
		constexpr double BranchRadiusCm = 45.0;
		constexpr double TipRadiusCm = 15.0;
		constexpr int32 BranchCount = 6;
		FRandomStream Random(Seed);
		FSLMeshShape Shape;
		const FVector Top(Random.FRandRange(-20000.0f, 20000.0f), Random.FRandRange(-20000.0f, 20000.0f), ASLLightning::HeightCm);
		const TArray<FVector> Main = MakeBoltPath(Random, Top, FVector::ZeroVector, /*SplitCount*/ 6);
		AddBoltTube(Shape, Main, MainRadiusCm, MainRadiusCm * 0.6);
		for (int32 Branch = 0; Branch < BranchCount; ++Branch)
		{
			// Die Äste beginnen im oberen Teil und spreizen sich nach außen ab.
			const FVector Start = Main[Random.RandRange(4, Main.Num() * 2 / 3)];
			const double AngleRad = Random.FRandRange(0.0f, UE_TWO_PI);
			const double ReachCm = Start.Z * Random.FRandRange(0.15f, 0.4f);
			const FVector End = Start + FVector(FMath::Cos(AngleRad) * ReachCm, FMath::Sin(AngleRad) * ReachCm, -ReachCm * Random.FRandRange(0.8f, 1.8f));
			AddBoltTube(Shape, MakeBoltPath(Random, Start, FVector(End.X, End.Y, FMath::Max(End.Z, 5000.0)), /*SplitCount*/ 4), BranchRadiusCm, TipRadiusCm);
		}
		return Shape;
	}

	UMaterialInterface* BuildBoltMaterial(FSLWeatherAssets::FObjectSource Source)
	{
		UMaterialInterface* const Master = FSLMaterialAssets::LoadMaterial(TEXT("M_Emissive"));
		bool bIsNew = false;
		auto* const Instance = FindOrCreateWeather<UMaterialInstanceConstant>(Source, TEXT("MI_Lightning"), bIsNew);
		if (Master == nullptr || Instance == nullptr)
		{
			return nullptr;
		}
		if (bIsNew)
		{
			// Bläulich weiß. Die Helligkeit stellt ASLLightning in jedem Bild ein.
			const FLinearColor Color(0.62f, 0.72f, 0.9f);
			Instance->SetParentEditorOnly(Master);
			Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::Color), Color);
			Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(SLMaterialParams::SecondColor), Color);
			Instance->PostEditChange();
		}
		return Instance;
	}

	bool BuildBolts(FSLWeatherAssets::FObjectSource Source, TArray<TObjectPtr<UStaticMesh>>& OutMeshes)
	{
		UMaterialInterface* const Material = BuildBoltMaterial(Source);
		if (Material == nullptr)
		{
			return false;
		}
		for (int32 Index = 0; Index < BoltCount; ++Index)
		{
			bool bIsNew = false;
			auto* const Mesh = FindOrCreateWeather<UStaticMesh>(Source, FString::Printf(TEXT("SM_Lightning_%d"), Index + 1), bIsNew);
			constexpr int32 FirstSeed = 231;
			if (Mesh == nullptr || (bIsNew && !FSLStaticMeshWriter::Write(*Mesh, MakeBolt(FirstSeed + Index), [Material](FName) { return Material; }, /*Surface*/ nullptr)))
			{
				return false;
			}
			OutMeshes.Add(Mesh);
		}
		return true;
	}
}

bool FSLWeatherAssets::Build(FObjectSource Source)
{
	TArray<TObjectPtr<USLWeatherDef>> Weathers;
	for (const TCHAR* const Name : WeatherNames)
	{
		Weathers.Add(Cast<USLWeatherDef>(FSLAssetWriter::Load(GetFolder() / TEXT("DA_Weather_") + Name, USLWeatherDef::StaticClass())));
		if (Weathers.Last() == nullptr)
		{
			return false;
		}
	}
	TArray<TObjectPtr<USLClimateDef>> Climates;
	TArray<TObjectPtr<UStaticMesh>> Bolts;
	if (!BuildClimates(Source, Climates) || !BuildBolts(Source, Bolts))
	{
		return false;
	}

	bool bIsNew = false;
	UMaterial* const FallMaterial = FindOrCreateWeather<UMaterial>(Source, FallMaterialName, bIsNew);
	auto* const World = Cast<UMaterialParameterCollection>(FSLAssetWriter::Load(FSLMaterialAssets::GetFolder() / TEXT("MPC_World"), UMaterialParameterCollection::StaticClass()));
	auto* const Roofs = Cast<UTexture>(FSLAssetWriter::Load(FSLMaterialAssets::GetFolder() / FSLMaterialAssets::RoofTextureName, UTextureRenderTarget2D::StaticClass()));
	if (FallMaterial == nullptr || World == nullptr || Roofs == nullptr || (bIsNew && !FSLWeatherMaterials::BuildFall(*FallMaterial, *World, *Roofs)))
	{
		return false;
	}
	UStaticMesh* const FallMesh = FindOrCreateWeather<UStaticMesh>(Source, TEXT("SM_Precipitation"), bIsNew);
	if (FallMesh == nullptr || (bIsNew && !FSLSkyDome::Write(*FallMesh, MakeDrops(), *FallMaterial, TEXT("Fall"))))
	{
		return false;
	}

	auto* const Settings = FindOrCreateWeather<USLWeatherSettings>(Source, TEXT("DA_WeatherSettings"), bIsNew);
	if (Settings != nullptr && bIsNew)
	{
		// Alle Zahlen sind die Standardwerte der Klasse.
		Settings->Weathers = Weathers;
		Settings->Climates = Climates;
		Settings->BoltMeshes = Bolts;
		Settings->FallMaterial = FallMaterial;
		Settings->FallMesh = FallMesh;
	}
	return Settings != nullptr;
}

#undef LOCTEXT_NAMESPACE
