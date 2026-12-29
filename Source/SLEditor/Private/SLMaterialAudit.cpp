#include "SLMaterialAudit.h"

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "ImageCore.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstance.h"
#include "SLFarLightMaterial.h"
#include "SLFxMaterials.h"
#include "SLLog.h"
#include "SLMasterMaterials.h"
#include "SLMaterialParams.h"
#include "SLWeatherAssets.h"

namespace
{
	/** Messpunkte je Kante einer Textur. */
	constexpr int32 GridCount = 64;

	template <typename AssetType>
	TArray<AssetType*> LoadAssets(bool bWithSubclasses)
	{
		IAssetRegistry& Registry = FAssetRegistryModule::GetRegistry();
		Registry.SearchAllAssets(/*bSynchronousSearch*/ true);
		FARFilter Filter;
		Filter.PackagePaths.Add(TEXT("/Game/SL"));
		Filter.ClassPaths.Add(AssetType::StaticClass()->GetClassPathName());
		Filter.bRecursivePaths = true;
		Filter.bRecursiveClasses = bWithSubclasses;
		TArray<FAssetData> Found;
		Registry.GetAssets(Filter, Found);
		Found.Sort([](const FAssetData& Left, const FAssetData& Right) { return Left.PackageName.LexicalLess(Right.PackageName); });

		TArray<AssetType*> Assets;
		for (const FAssetData& Data : Found)
		{
			if (AssetType* const Asset = Cast<AssetType>(Data.GetAsset()))
			{
				Assets.Add(Asset);
			}
		}
		return Assets;
	}

	UTexture* GetTexture(UMaterialInterface& Material, const FString& Name)
	{
		UTexture* Texture = nullptr;
		return Material.GetTextureParameterValue(FMaterialParameterInfo(FName(*Name)), Texture) ? Texture : nullptr;
	}

	float GetScalar(UMaterialInterface& Material, const TCHAR* Name, float Fallback)
	{
		float Value = Fallback;
		return Material.GetScalarParameterValue(FMaterialParameterInfo(Name), Value) ? Value : Fallback;
	}

	/** Gleichmäßig verteilte Pixel, linear. Leer, wenn die Textur keine Quelldaten hat. */
	TArray<FLinearColor> ReadGrid(UTexture* Texture)
	{
		TArray<FLinearColor> Pixels;
		FImage Image;
		// [PRÜFEN] FTextureSource::GetMipImage setzt den Farbraum passend zu SRGB der Textur.
		if (Texture == nullptr || !Texture->Source.IsValid() || !Texture->Source.GetMipImage(Image, 0))
		{
			return Pixels;
		}
		for (int32 Y = 0; Y < GridCount; ++Y)
		{
			for (int32 X = 0; X < GridCount; ++X)
			{
				Pixels.Add(Image.GetOnePixelLinear(static_cast<int32>((X + 0.5) / GridCount * Image.SizeX), static_cast<int32>((Y + 0.5) / GridCount * Image.SizeY)));
			}
		}
		return Pixels;
	}

	/** Stellung aller Schalter, die eigene Shader erzeugen. */
	FString DescribeSwitches(UMaterialInterface& Material, const TArray<FName>& Switches)
	{
		FString Text = FString::Printf(TEXT("%d %d"), static_cast<int32>(Material.GetBlendMode()), Material.IsTwoSided() ? 1 : 0);
		for (const FName Switch : Switches)
		{
			bool bValue = false;
			FGuid Id;
			Material.GetStaticSwitchParameterValue(FMaterialParameterInfo(Switch), bValue, Id);
			Text += bValue ? TEXT(" 1") : TEXT(" 0");
		}
		return Text;
	}

	void ReportCosts(TConstArrayView<UMaterialInterface*> Materials)
	{
		constexpr int32 ReportCount = 10;
		TArray<TPair<int32, FString>> Costs;
		for (UMaterialInterface* const Material : Materials)
		{
			Costs.Emplace(UMaterialEditingLibrary::GetStatistics(Material).NumPixelShaderInstructions, Material->GetName());
		}
		Costs.Sort([](const TPair<int32, FString>& Left, const TPair<int32, FString>& Right) { return Left.Key > Right.Key; });
		for (int32 Index = 0; Index < FMath::Min(ReportCount, Costs.Num()); ++Index)
		{
			UE_LOG(LogSLEditor, Display, TEXT("Teuer %2d: %s, %d Befehle im Pixel-Shader"), Index + 1, *Costs[Index].Value, Costs[Index].Key);
		}
	}

	void RunAudit()
	{
		int32 ErrorCount = 0;
		const auto Report = [&ErrorCount](const FString& Problem)
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s"), *Problem);
			++ErrorCount;
		};

		const TArray<UMaterialInterface*> Materials = USLMaterialAudit::LoadMaterials();
		int32 MasterCount = 0;
		for (UMaterialInterface* const Material : Materials)
		{
			const USLMaterialAudit::FColorRange Range = USLMaterialAudit::MeasureColor(*Material);
			if (Range.OutsideCount > 0)
			{
				Report(FString::Printf(TEXT("%s: Grundfarbe von %.3f bis %.3f, %d von %d Werten ausserhalb"), *Material->GetName(), Range.Min, Range.Max, Range.OutsideCount, Range.SampleCount));
			}
			UMaterial* const Master = Cast<UMaterial>(Material);
			if (Master == nullptr || !USLMaterialAudit::IsMaster(*Master))
			{
				continue;
			}
			++MasterCount;
			const int32 Permutations = USLMaterialAudit::CountPermutations(*Master, Materials);
			UE_LOG(LogSLEditor, Display, TEXT("%s: %d Permutationen"), *Master->GetName(), Permutations);
			if (Permutations == 0 || Permutations > USLMaterialAudit::MaxPermutationCount)
			{
				Report(FString::Printf(TEXT("%s: %d Permutationen, erlaubt sind 1 bis %d"), *Master->GetName(), Permutations, USLMaterialAudit::MaxPermutationCount));
			}
		}
		if (MasterCount > FSLMasterMaterials::MaxCount)
		{
			Report(FString::Printf(TEXT("%d Mastermaterialien, erlaubt sind %d. Alte aus Modul 009 und 013 geloescht?"), MasterCount, FSLMasterMaterials::MaxCount));
		}

		const TArray<UStaticMesh*> Meshes = USLMaterialAudit::LoadMeshes();
		for (const FString& Problem : USLMaterialAudit::FindPlaceholders(Meshes))
		{
			Report(Problem);
		}
		const TArray<USLMaterialAudit::FDensity> Densities = USLMaterialAudit::MeasureDensity(Meshes);
		int32 GoodCount = 0;
		for (const USLMaterialAudit::FDensity& Density : Densities)
		{
			GoodCount += Density.bInRange ? 1 : 0;
			if (!Density.bInRange)
			{
				UE_LOG(LogSLEditor, Warning, TEXT("%s mit %s: %.0f px/m"), *Density.Mesh, *Density.Material, Density.PxPerM);
			}
		}
		if (GoodCount < Densities.Num() * USLMaterialAudit::MinDensityShare01)
		{
			Report(FString::Printf(TEXT("Texturdichte: nur %d von %d Materialplaetzen in der Toleranz"), GoodCount, Densities.Num()));
		}
		ReportCosts(Materials);
		UE_LOG(LogSLEditor, Display, TEXT("Audit: %d Materialien, %d Meshes, %d von %d Materialplaetzen mit richtiger Texturdichte, %d Fehler"),
			Materials.Num(), Meshes.Num(), GoodCount, Densities.Num(), ErrorCount);
	}

	const FAutoConsoleCommand AuditCommand(
		TEXT("sl.Material.Audit"),
		TEXT("Prueft Farben, Texturdichte, Permutationen und Platzhalter aller Materialien unter /Game/SL"),
		FConsoleCommandDelegate::CreateStatic(&RunAudit));
}

TArray<UMaterialInterface*> USLMaterialAudit::LoadMaterials()
{
	return LoadAssets<UMaterialInterface>(/*bWithSubclasses*/ true);
}

bool USLMaterialAudit::IsMaster(const UMaterial& Material)
{
	const bool bEffect = Material.GetFName() == FName(FSLWeatherAssets::FallMaterialName) || Material.GetFName() == FName(FSLFarLightMaterial::MaterialName)
		|| FSLFxMaterials::IsFxMaterial(Material.GetFName());
	return !Material.bIsSky && !bEffect && (Material.MaterialDomain == MD_Surface || Material.MaterialDomain == MD_DeferredDecal);
}

TArray<UStaticMesh*> USLMaterialAudit::LoadMeshes()
{
	return LoadAssets<UStaticMesh>(/*bWithSubclasses*/ false);
}

USLMaterialAudit::FColorRange USLMaterialAudit::MeasureColor(UMaterialInterface& Material)
{
	// Halbe Stufe einer Textur mit 8 Bit, sonst entscheidet die Rundung.
	constexpr float Tolerance = 0.002f;
	constexpr float MetalLimit01 = 0.5f;
	constexpr float VisibleAlpha = 0.333f;
	const bool bHasHoles = Material.GetBlendMode() != BLEND_Opaque;
	const float MetallicFactor = GetScalar(Material, SLMaterialParams::MetallicFactor, 0.0f);

	FColorRange Range;
	TArray<FName> TextureNames;
	UMaterialEditingLibrary::GetTextureParameterNames(&Material, TextureNames);
	for (const FName TextureName : TextureNames)
	{
		FString Prefix = TextureName.ToString();
		if (!Prefix.RemoveFromEnd(SLMaterialParams::BaseColor, ESearchCase::CaseSensitive))
		{
			continue;
		}
		const TArray<FLinearColor> Pixels = ReadGrid(GetTexture(Material, Prefix + SLMaterialParams::BaseColor));
		const TArray<FLinearColor> Orms = ReadGrid(GetTexture(Material, Prefix + SLMaterialParams::Orm));
		for (const TCHAR* const ColorName : { SLMaterialParams::Color, SLMaterialParams::SecondColor })
		{
			FLinearColor Tint;
			if (!Material.GetVectorParameterValue(FMaterialParameterInfo(FName(*(Prefix + ColorName))), Tint))
			{
				continue;
			}
			for (int32 Index = 0; Index < Pixels.Num(); ++Index)
			{
				if (bHasHoles && Pixels[Index].A < VisibleAlpha)
				{
					continue;
				}
				const bool bMetal = MetallicFactor * (Orms.IsValidIndex(Index) ? Orms[Index].B : 1.0f) >= MetalLimit01;
				const FLinearColor Color = Pixels[Index] * Tint;
				const float Low = FMath::Min3(Color.R, Color.G, Color.B);
				const float High = FMath::Max3(Color.R, Color.G, Color.B);
				Range.Min = Range.SampleCount == 0 ? Low : FMath::Min(Range.Min, Low);
				Range.Max = Range.SampleCount == 0 ? High : FMath::Max(Range.Max, High);
				++Range.SampleCount;
				if (Low < (bMetal ? MinMetalColor : MinColor) - Tolerance || High > (bMetal ? MaxMetalColor : MaxColor) + Tolerance)
				{
					++Range.OutsideCount;
				}
			}
		}
	}
	return Range;
}

TArray<USLMaterialAudit::FDensity> USLMaterialAudit::MeasureDensity(TConstArrayView<UStaticMesh*> Meshes)
{
	constexpr double CmPerM = 100.0;
	TArray<FDensity> Densities;
	for (UStaticMesh* const Mesh : Meshes)
	{
		const TArray<FStaticMaterial>& Slots = Mesh->GetStaticMaterials();
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			UMaterialInterface* const Material = Slots[Index].MaterialInterface;
			const UTexture2D* const Texture = Material != nullptr ? Cast<UTexture2D>(GetTexture(*Material, SLMaterialParams::BaseColor)) : nullptr;
			const FMeshUVChannelInfo* const Uv = Mesh->GetUVChannelData(Index);
			// Die neutralen Texturen ohne Muster dürfen beliebig grob sein.
			if (Texture == nullptr || Texture->GetName().StartsWith(TEXT("T_Default_")) || Uv == nullptr || !Uv->IsInitialized())
			{
				continue;
			}
			const double UvPerM = CmPerM / FMath::Max(static_cast<double>(Uv->LocalUVDensities[0]), UE_DOUBLE_SMALL_NUMBER);
			const double PxPerM = Texture->Source.GetSizeX() / FMath::Max(static_cast<double>(GetScalar(*Material, SLMaterialParams::TextureSizeM, 1.0f)), UE_DOUBLE_SMALL_NUMBER) * UvPerM;
			const auto IsNear = [PxPerM](double Target) { return FMath::Abs(PxPerM / Target - 1.0) <= DensityTolerance01; };
			// Ein Blatt trägt seine Adern einmal über die ganze Fläche. Kleine Blätter sind darum viel feiner als nötig, zu grob darf keins sein.
			const bool bPlant = Material->GetMaterial()->GetFName() == FName(TEXT("M_Foliage"));
			const bool bFine = bPlant && PxPerM >= DensityPxPerM * (1.0 - DensityTolerance01);
			Densities.Add({ Mesh->GetName(), Material->GetName(), PxPerM, bFine || IsNear(DensityPxPerM) || IsNear(NearDensityPxPerM) });
		}
	}
	return Densities;
}

int32 USLMaterialAudit::CountPermutations(UMaterial& Master, TConstArrayView<UMaterialInterface*> Materials)
{
	TArray<FName> Switches;
	UMaterialEditingLibrary::GetStaticSwitchParameterNames(&Master, Switches);
	TSet<FString> Variants;
	for (UMaterialInterface* const Material : Materials)
	{
		if (Material->GetMaterial() == &Master)
		{
			Variants.Add(DescribeSwitches(*Material, Switches));
		}
	}
	// [PRÜFEN] Zählt die Shader der Grafikkarte dieses Rechners. Ohne -Graphics ist die Liste leer.
	return UMaterialEditingLibrary::GetNumShaderTypes(&Master) * Variants.Num();
}

TArray<FString> USLMaterialAudit::FindPlaceholders(TConstArrayView<UStaticMesh*> Meshes)
{
	TArray<FString> Problems;
	for (const UStaticMesh* const Mesh : Meshes)
	{
		for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
		{
			const UMaterialInterface* const Material = Slot.MaterialInterface;
			if (Material == nullptr || Material->GetPathName().StartsWith(TEXT("/Engine/")))
			{
				Problems.Add(FString::Printf(TEXT("%s: Platz %s hat ein Platzhalter-Material"), *Mesh->GetName(), *Slot.MaterialSlotName.ToString()));
			}
		}
	}
	return Problems;
}
