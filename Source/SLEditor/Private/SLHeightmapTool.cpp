#include "SLHeightmapTool.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Landscape.h"
#include "LandscapeComponent.h"
#include "LandscapeDataAccess.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeProxy.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Misc/Paths.h"
#include "ScopedTransaction.h"
#include "SLLog.h"
#include "SLMaterialAssets.h"
#include "SLSurfaceTypes.h"
#include "SLTerrainAssets.h"
#include "UObject/UnrealType.h"

namespace
{
	/** Fester Startwert, damit jede Messung dieselben Punkte trifft. */
	constexpr int32 MeasureSeed = 9;
	constexpr int32 MeasurePointCount = 100;

	bool IsEditorWorld(const UWorld* World)
	{
		if (World != nullptr && World->WorldType == EWorldType::Editor)
		{
			return true;
		}
		UE_LOG(LogSLEditor, Error, TEXT("Nur im Editor und bei beendetem Spieltest moeglich"));
		return false;
	}

	void RunImport(UWorld* World)
	{
		if (!IsEditorWorld(World))
		{
			return;
		}
		FSLTerrainMaps Maps;
		FString Problem;
		const double StartTimeSec = FPlatformTime::Seconds();
		if (!USLHeightmapTool::LoadPrototypeMaps(Maps, Problem) || USLHeightmapTool::Import(*World, Maps, FSLTerrainSpec(), Problem) == nullptr)
		{
			UE_LOG(LogSLEditor, Error, TEXT("Gelaende nicht angelegt: %s"), *Problem);
			return;
		}
		const double TimeSec = FPlatformTime::Seconds() - StartTimeSec;
		UE_LOG(LogSLEditor, Display, TEXT("Gelaende in %s angelegt, Dauer %.1f s"), *World->GetMapName(), TimeSec);
		UE_LOG(LogSLEditor, Display, TEXT("Jetzt Build > Build Nanite Data, dann File > Save All"));
		if (TimeSec > USLHeightmapTool::MaxImportTimeSec)
		{
			UE_LOG(LogSLEditor, Warning, TEXT("Der Import soll hoechstens %.0f s dauern"), USLHeightmapTool::MaxImportTimeSec);
		}
	}

	void RunCheck(UWorld* World)
	{
		if (!IsEditorWorld(World))
		{
			return;
		}
		FSLTerrainMaps Maps;
		FString Problem;
		TArray<FString> Problems;
		if (USLHeightmapTool::LoadPrototypeMaps(Maps, Problem))
		{
			Problems = Maps.FindProblems(FSLTerrainSpec());
		}
		else
		{
			Problems.Add(Problem);
		}

		double MaxErrorCm = 0.0;
		if (!USLHeightmapTool::MeasureHeightError(*World, MeasurePointCount, MaxErrorCm, Problem))
		{
			Problems.Add(Problem);
		}
		else if (MaxErrorCm > USLHeightmapTool::MaxHeightErrorCm)
		{
			Problems.Add(FString::Printf(TEXT("Bild und Kollision weichen bis %.2f cm ab, erlaubt sind %.1f cm"), MaxErrorCm, USLHeightmapTool::MaxHeightErrorCm));
		}

		for (const FString& Item : Problems)
		{
			UE_LOG(LogSLEditor, Error, TEXT("Gelaende: %s"), *Item);
		}
		if (Problems.IsEmpty())
		{
			UE_LOG(LogSLEditor, Display, TEXT("Gelaende in Ordnung, groesste Abweichung zwischen Bild und Kollision %.2f cm"), MaxErrorCm);
		}
	}

	const FAutoConsoleCommandWithWorld ImportCommand(
		TEXT("sl.Heightmap.Import"),
		TEXT("Legt in der geoeffneten Karte das Gelaende aus SourceArt/009_Terrain an"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunImport));

	const FAutoConsoleCommandWithWorld CheckCommand(
		TEXT("sl.Heightmap.Check"),
		TEXT("Prueft die Karten in SourceArt/009_Terrain und das Gelaende der geoeffneten Karte"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunCheck));
}

bool USLHeightmapTool::LoadPrototypeMaps(FSLTerrainMaps& OutMaps, FString& OutProblem)
{
	const FString Folder = FPaths::ProjectDir() / TEXT("SourceArt/009_Terrain");
	return OutMaps.Load(Folder / TEXT("T_Height_M1.png"), Folder / TEXT("T_Surface_M1.png"), FSLTerrainSpec(), OutProblem);
}

FSLTerrainSpec USLHeightmapTool::GetWorldSpec()
{
	// 32 x 63 m sind 2.016 m je Seite.
	FSLTerrainSpec Spec;
	Spec.ComponentCount = 32;
	return Spec;
}

bool USLHeightmapTool::LoadWorldMaps(FSLTerrainMaps& OutMaps, FString& OutProblem)
{
	const FString Folder = FPaths::ProjectDir() / TEXT("SourceArt/011_Strassennetz");
	return OutMaps.Load(Folder / TEXT("T_Height_Veyara.png"), Folder / TEXT("T_Surface_Veyara.png"), GetWorldSpec(), OutProblem);
}

ALandscape* USLHeightmapTool::Import(UWorld& World, const FSLTerrainMaps& Maps, const FSLTerrainSpec& Spec, FString& OutProblem)
{
	const TArray<FString> Problems = Maps.FindProblems(Spec);
	if (!Problems.IsEmpty())
	{
		OutProblem = FString::Join(Problems, TEXT(". "));
		return nullptr;
	}
	if (TActorIterator<ALandscapeProxy>(&World))
	{
		// Die Vorlage „Open World“ bringt eins mit.
		OutProblem = TEXT("Die Karte hat schon ein Landscape. Zum Ersetzen im Outliner nach Landscape suchen und alle Treffer loeschen");
		return nullptr;
	}
	const TArray<ULandscapeLayerInfoObject*> Layers = FSLTerrainAssets::LoadLayerInfos();
	UMaterialInterface* const Material = FSLMaterialAssets::LoadLandscapeMaterial();
	if (Layers.IsEmpty() || Material == nullptr)
	{
		OutProblem = TEXT("Assets fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");
		return nullptr;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("SLEditor", "ImportTerrain", "Gel\u00E4nde importieren"));
	const int32 LastVertex = Spec.GetVertexCount() - 1;
	const double HalfSizeCm = LastVertex * Spec.SpacingCm / 2.0;
	ALandscape* const Landscape = World.SpawnActor<ALandscape>(FVector(-HalfSizeCm, -HalfSizeCm, 0.0), FRotator::ZeroRotator);
	if (Landscape == nullptr)
	{
		OutProblem = TEXT("Der Editor legt kein Landscape an");
		return nullptr;
	}
	Landscape->SetActorScale3D(FVector(Spec.SpacingCm, Spec.SpacingCm, Spec.HeightScale));
	Landscape->LandscapeMaterial = Material;
	EnableNanite(*Landscape);

	// Der leere Schlüssel steht für die Grundebene, weitere Bearbeitungsebenen gibt es nicht.
	TMap<FGuid, TArray<uint16>> HeightData;
	HeightData.Add(FGuid(), Maps.Heights);
	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> LayerData;
	LayerData.Add(FGuid(), MakeLayerData(Maps, Layers));

	// [PRÜFEN] Import gibt es mit diesen Parametern seit 5.5.
	Landscape->Import(FGuid::NewGuid(), 0, 0, LastVertex, LastVertex, /*InNumSubsections*/ 1, Spec.QuadsPerComponent,
		HeightData, /*InHeightmapFileName*/ nullptr, LayerData, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());

	ULandscapeInfo* const Info = Landscape->GetLandscapeInfo();
	if (Info == nullptr)
	{
		OutProblem = TEXT("Der Import hat keine Gelaendedaten erzeugt");
		World.DestroyActor(Landscape);
		return nullptr;
	}
	Info->UpdateLayerInfoMap(Landscape);
	for (ULandscapeLayerInfoObject* const Layer : Layers)
	{
		// Ohne diesen Eintrag zeigt der Paint-Modus die Ebenen nicht an.
		Landscape->AddTargetLayer(Layer->GetLayerName(), FLandscapeTargetLayerSettings(Layer));
	}
	Landscape->SetActorLabel(TEXT("Landscape_M1"));
	Landscape->PostEditChange();
	// Kollision sofort berechnen, nicht erst in den nächsten Frames.
	Landscape->ForceLayersFullUpdate();
	return Landscape;
}

TArray<FLandscapeImportLayerInfo> USLHeightmapTool::MakeLayerData(const FSLTerrainMaps& Maps, const TArray<ULandscapeLayerInfoObject*>& Layers)
{
	constexpr uint8 FullWeight = 255;
	TArray<FLandscapeImportLayerInfo> Result;
	for (ULandscapeLayerInfoObject* const Layer : Layers)
	{
		FLandscapeImportLayerInfo& Info = Result.Emplace_GetRef(Layer->GetLayerName());
		Info.LayerInfo = Layer;
		Info.LayerData.SetNumZeroed(Maps.Surfaces.Num());
	}
	for (int32 Index = 0; Index < Maps.Surfaces.Num(); ++Index)
	{
		Result[Maps.Surfaces[Index]].LayerData[Index] = FullWeight;
	}
	return Result;
}

void USLHeightmapTool::EnableNanite(ALandscape& Landscape)
{
	// [PRÜFEN] Der Schalter ist in C++ nicht öffentlich, daher über den Feldnamen.
	const FBoolProperty* const Nanite = FindFProperty<FBoolProperty>(ALandscapeProxy::StaticClass(), TEXT("bEnableNanite"));
	if (Nanite == nullptr)
	{
		UE_LOG(LogSLEditor, Warning, TEXT("Nanite von Hand einschalten: Landscape > Details > Nanite > Enable Nanite"));
		return;
	}
	Nanite->SetPropertyValue_InContainer(&Landscape, true);
}

bool USLHeightmapTool::MeasureHeightError(UWorld& World, int32 PointCount, double& OutMaxErrorCm, FString& OutProblem)
{
	OutMaxErrorCm = 0.0;
	TArray<ULandscapeComponent*> Components;
	for (TActorIterator<ALandscapeProxy> It(&World); It; ++It)
	{
		if (It->IsNaniteEnabled() && !It->IsNaniteMeshUpToDate())
		{
			OutProblem = TEXT("Die Nanite-Daten fehlen oder sind veraltet. Build > Build Nanite Data ausfuehren und speichern");
			return false;
		}
		for (ULandscapeComponent* const Component : It->LandscapeComponents)
		{
			if (Component != nullptr)
			{
				Components.Add(Component);
			}
		}
	}
	if (Components.IsEmpty())
	{
		OutProblem = TEXT("Die Karte hat kein Landscape. In der Konsole des Editors: sl.Heightmap.Import");
		return false;
	}

	const FRandomStream Random(MeasureSeed);
	for (int32 Point = 0; Point < PointCount; ++Point)
	{
		// Gleichmäßig über alle Komponenten, darin zufällig. Randpunkte teilen sich zwei Komponenten und bleiben außen vor.
		ULandscapeComponent* const Component = Components[static_cast<int32>(static_cast<int64>(Point) * Components.Num() / PointCount)];
		const int32 X = Random.RandRange(1, Component->ComponentSizeQuads - 1);
		const int32 Y = Random.RandRange(1, Component->ComponentSizeQuads - 1);
		const FLandscapeComponentDataInterface Image(Component, /*InMipLevel*/ 0, /*InWorkOnEditingLayer*/ false);
		const FVector Vertex = Image.GetWorldVertex(X, Y);

		const TOptional<float> CollisionZ = Component->GetLandscapeProxy()->GetHeightAtLocation(Vertex);
		if (!CollisionZ.IsSet())
		{
			OutProblem = FString::Printf(TEXT("Keine Kollision bei X %.0f cm, Y %.0f cm"), Vertex.X, Vertex.Y);
			return false;
		}
		OutMaxErrorCm = FMath::Max(OutMaxErrorCm, FMath::Abs(Vertex.Z - static_cast<double>(CollisionZ.GetValue())));
	}
	return true;
}
