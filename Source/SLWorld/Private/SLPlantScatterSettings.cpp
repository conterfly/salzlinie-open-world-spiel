#include "SLPlantScatterSettings.h"

#include "Data/PCGBasePointData.h"
#include "Data/PCGSpatialData.h"
#include "Engine/World.h"
#include "Metadata/PCGMetadata.h"
#include "Metadata/PCGMetadataAttributeTpl.h"
#include "PCGContext.h"
#include "PCGGraphExecutionStateInterface.h"
#include "PCGPoint.h"
#include "Perf/SLTimingScope.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLPlantScatter.h"
#include "SLPlantScatterElement.h"
#include "SLPlantSite.h"
#include "SLSurfaceTypes.h"
#include "SLVegetationSettings.h"
#include "SLWorldCsv.h"

#define LOCTEXT_NAMESPACE "SLPlantScatter"

FName SLPlantPins::GetOutput(ESLPlantGroup Group)
{
	switch (Group)
	{
	case ESLPlantGroup::Tree:
		return TEXT("Trees");
	case ESLPlantGroup::ThinTree:
		return TEXT("ThinTrees");
	case ESLPlantGroup::Bush:
		return TEXT("Bushes");
	case ESLPlantGroup::Grass:
		return TEXT("Grass");
	case ESLPlantGroup::Cover:
		return TEXT("Cover");
	default:
		return TEXT("Pits");
	}
}

TArray<ESLPlantGroup> SLPlantPins::GetGroups(ESLPlantSet Set)
{
	switch (Set)
	{
	case ESLPlantSet::Ground:
		return { ESLPlantGroup::Grass, ESLPlantGroup::Cover };
	case ESLPlantSet::Street:
		return { ESLPlantGroup::Tree, ESLPlantGroup::ThinTree, ESLPlantGroup::Pit };
	default:
		return { ESLPlantGroup::Tree, ESLPlantGroup::ThinTree, ESLPlantGroup::Bush };
	}
}

TArray<ESLPlantLayer> SLPlantPins::GetLayers(ESLPlantSet Set)
{
	switch (Set)
	{
	case ESLPlantSet::Ground:
		return { ESLPlantLayer::Grass, ESLPlantLayer::Cover };
	case ESLPlantSet::Street:
		return {};
	default:
		return { ESLPlantLayer::Tree, ESLPlantLayer::Bush };
	}
}

#if WITH_EDITOR
FText USLPlantScatterSettings::GetDefaultNodeTitle() const
{
	return LOCTEXT("Title", "SL Plants");
}

FText USLPlantScatterSettings::GetNodeTooltipText() const
{
	return LOCTEXT("Tooltip", "Verteilt B\u00e4ume, B\u00fcsche und Gras nach DA_VegetationSettings und spart Stra\u00dfen und H\u00e4user aus.");
}
#endif

TArray<FPCGPinProperties> USLPlantScatterSettings::InputPinProperties() const
{
	TArray<FPCGPinProperties> Pins;
	if (Set != ESLPlantSet::Street)
	{
		Pins.Emplace(SLPlantPins::Surface, EPCGDataType::Surface, /*bInAllowMultipleConnections*/ false, /*bAllowMultipleData*/ false);
	}
	return Pins;
}

TArray<FPCGPinProperties> USLPlantScatterSettings::OutputPinProperties() const
{
	TArray<FPCGPinProperties> Pins;
	for (const ESLPlantGroup Group : SLPlantPins::GetGroups(Set))
	{
		Pins.Emplace(SLPlantPins::GetOutput(Group), EPCGDataType::Point);
	}
	return Pins;
}

FPCGElementPtr USLPlantScatterSettings::CreateElement() const
{
	return MakeShared<FSLPlantScatterElement>();
}

namespace
{
	/** Liest Höhe, Neigung und Bodenarten aus dem Gelände. */
	class FGroundReader
	{
	public:
		FGroundReader(FPCGContext& Context, const UPCGSpatialData& InSurface)
			: Surface(InSurface)
		{
			// Der Zwischenspeicher nimmt je Abfrage die Anteile der Bodenarten auf. Er gehört dem Context und verschwindet mit ihm.
			UPCGBasePointData* const Scratch = FPCGContext::NewPointData_AnyThread(&Context);
			Scratch->InitializeFromData(&Surface);
			Metadata = Scratch->MutableMetadata();
			for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
			{
				const FPCGMetadataAttribute<float>* const Layer = Metadata != nullptr ? Metadata->GetConstTypedAttribute<float>(FName(Type.Name)) : nullptr;
				const bool bSand = Type.Tag == SLTags::Surface_Sand;
				const bool bGrows = bSand || Type.Tag == SLTags::Surface_Grass || Type.Tag == SLTags::Surface_Dirt || Type.Tag == SLTags::Surface_Mud;
				if (Layer != nullptr && bGrows)
				{
					Soils.Add({ Layer, bSand });
				}
			}
		}

		bool Read(const FVector2D& Place, FSLPlantGround& OutGround) const
		{
			FPCGPoint Point;
			if (!Surface.ProjectPoint(FTransform(FVector(Place, 0.0)), FBox(FVector(-1.0), FVector(1.0)), FPCGProjectionParams(), Point, Metadata))
			{
				return false;
			}
			OutGround.HeightCm = Point.Transform.GetLocation().Z;
			OutGround.Normal = Point.Transform.GetRotation().GetUpVector();
			OutGround.Soil01 = 0.0;
			double Sand01 = 0.0;
			for (const FSoil& Soil : Soils)
			{
				const double Weight = Soil.Layer->GetValueFromItemKey(Point.MetadataEntry);
				OutGround.Soil01 += Weight;
				Sand01 += Soil.bSand ? Weight : 0.0;
			}
			OutGround.Sand01 = OutGround.Soil01 > 0.0 ? Sand01 / OutGround.Soil01 : 0.0;
			return true;
		}

	private:
		struct FSoil
		{
			const FPCGMetadataAttribute<float>* Layer = nullptr;
			bool bSand = false;
		};

		const UPCGSpatialData& Surface;
		UPCGMetadata* Metadata = nullptr;
		TArray<FSoil> Soils;
	};

	/** Eine Pflanze oder Baumscheibe mit ihrem Mesh. */
	struct FPlacedMesh
	{
		FTransform Transform;
		FSoftObjectPath Mesh;
	};

	/** Eine Gruppe als Punkte. Alle Punkte mit demselben Mesh teilen sich einen Eintrag im Attribut, das spart Speicher. */
	void AddOutput(FPCGContext& Context, ESLPlantGroup Group, TConstArrayView<FPlacedMesh> Placed)
	{
		UPCGBasePointData* const Points = FPCGContext::NewPointData_AnyThread(&Context);
		FPCGTaggedData& Output = Context.OutputData.TaggedData.AddDefaulted_GetRef();
		Output.Data = Points;
		Output.Pin = SLPlantPins::GetOutput(Group);
		UPCGMetadata* const Metadata = Points->MutableMetadata();
		FPCGMetadataAttribute<FSoftObjectPath>* const MeshAttribute =
			Metadata != nullptr ? Metadata->FindOrCreateAttribute<FSoftObjectPath>(SLPlantPins::Mesh, FSoftObjectPath(), /*bAllowsInterpolation*/ false) : nullptr;
		if (Placed.IsEmpty() || MeshAttribute == nullptr)
		{
			return;
		}
		TMap<FSoftObjectPath, int64> Known;
		Points->SetNumPoints(Placed.Num());
		Points->AllocateProperties(EPCGPointNativeProperties::Transform | EPCGPointNativeProperties::Seed | EPCGPointNativeProperties::MetadataEntry);
		TPCGValueRange<FTransform> Transforms = Points->GetTransformValueRange(/*bAllocate*/ false);
		TPCGValueRange<int32> Seeds = Points->GetSeedValueRange(/*bAllocate*/ false);
		TPCGValueRange<int64> Entries = Points->GetMetadataEntryValueRange(/*bAllocate*/ false);
		for (int32 Index = 0; Index < Placed.Num(); ++Index)
		{
			int64* Entry = Known.Find(Placed[Index].Mesh);
			if (Entry == nullptr)
			{
				Entry = &Known.Add(Placed[Index].Mesh, Metadata->AddEntry());
				MeshAttribute->SetValue(*Entry, Placed[Index].Mesh);
			}
			Transforms[Index] = Placed[Index].Transform;
			Seeds[Index] = Index;
			Entries[Index] = *Entry;
		}
	}
}

bool FSLPlantScatterElement::PrepareDataInternal(FPCGContext* InContext) const
{
	SL_TIMING_SCOPE(SLWorld, PlantSite, Streaming);
	FSLPlantContext& Context = *static_cast<FSLPlantContext*>(InContext);
	const USLPlantScatterSettings* const Settings = Context.GetInputSettings<USLPlantScatterSettings>();
	IPCGGraphExecutionSource* const Source = Context.ExecutionSource.Get();
	const UWorld* const World = Source != nullptr ? Source->GetExecutionState().GetWorld() : nullptr;
	if (Settings == nullptr || Settings->Vegetation == nullptr || World == nullptr)
	{
		PCGE_LOG_C(Error, GraphAndLog, InContext, LOCTEXT("NoSettings", "SL Plants braucht DA_VegetationSettings und eine Karte"));
		return true;
	}

	const FBox Bounds = Source->GetExecutionState().GetBounds();
	const FSLPlantRules Rules = Settings->Vegetation->MakeRules();
	Context.Set = Settings->Set;
	Context.Area = FBox2D(FVector2D(Bounds.Min), FVector2D(Bounds.Max));
	Context.Scatter = MakeShared<FSLPlantScatter>(Settings->Vegetation->MakeSpecies(), Rules);
	Context.PitMesh = Settings->Vegetation->PitMesh.ToSoftObjectPath();
	Context.Site = FSLPlantSite::Collect(*World, Context.Area, FMath::Max(Rules.WoodyBlockGapCm, Rules.GroundBlockGapCm));
	if (Settings->Set == ESLPlantSet::Street)
	{
		return true;
	}

	const TArray<FPCGTaggedData> Surfaces = Context.InputData.GetInputsByPin(SLPlantPins::Surface);
	Context.Surface = Surfaces.IsEmpty() ? nullptr : Cast<UPCGSpatialData>(Surfaces[0].Data);
	if (Context.Surface == nullptr)
	{
		// Bei verteilten Karten hat nicht jedes Stück Gelände, deshalb ist das kein Fehler.
		PCGE_LOG_C(Verbose, LogOnly, InContext, LOCTEXT("NoSurface", "SL Plants: kein Gelaende am Eingang"));
		return true;
	}
	// Dicke Bäume lesen den Boden bis kurz hinter dem Rand, auch dort muss das Gelände bereitliegen.
	double ReachCm = 0.0;
	for (const ESLPlantLayer Layer : SLPlantPins::GetLayers(Context.Set))
	{
		ReachCm = FMath::Max(ReachCm, Context.Scatter->GetReachCm(Layer));
	}
	const TArray<FPCGTaskId> Tasks = Context.Surface->PrepareForSpatialQuery(&Context, Bounds.ExpandBy(FVector(ReachCm, ReachCm, 0.0)));
	if (!Tasks.IsEmpty())
	{
		// Das Gelände wird erst noch geladen. Execute wartet darauf und blockiert dabei nichts.
		Context.bIsPaused = true;
		Context.DynamicDependencies.Append(Tasks);
	}
	return true;
}

bool FSLPlantScatterElement::ExecuteInternal(FPCGContext* InContext) const
{
	SL_TIMING_SCOPE(SLWorld, PlantScatter, Streaming);
	FSLPlantContext& Context = *static_cast<FSLPlantContext*>(InContext);
	if (Context.bIsPaused)
	{
		return false;
	}
	if (!Context.Scatter.IsValid())
	{
		return true;
	}

	TArray<FSLPlantSpot> Spots;
	if (Context.Set == ESLPlantSet::Street)
	{
		Spots = Context.Scatter->ScatterStreets(Context.Area, Context.Site.Curbs);
		Context.Site.RemoveNearPosts(Spots);
	}
	else if (Context.Surface != nullptr)
	{
		const FGroundReader Reader(Context, *Context.Surface);
		for (const ESLPlantLayer Layer : SLPlantPins::GetLayers(Context.Set))
		{
			Spots.Append(Context.Scatter->Scatter(Context.Area, Layer, Context.Site.Clearings,
				[&Reader](const FVector2D& Place, FSLPlantGround& OutGround) { return Reader.Read(Place, OutGround); }));
		}
	}

	const TArray<FSLPlantSpecies>& Species = Context.Scatter->GetSpecies();
	for (const ESLPlantGroup Group : SLPlantPins::GetGroups(Context.Set))
	{
		TArray<FPlacedMesh> Placed;
		for (const FSLPlantSpot& Spot : Spots)
		{
			const FSLPlantSpecies& Kind = Species[Spot.Species];
			if (Group == ESLPlantGroup::Pit)
			{
				// Unter jedem Straßenbaum eine Baumscheibe, gerade und in voller Größe.
				Placed.Add({ FTransform(Spot.Location), Context.PitMesh });
			}
			else if (Kind.Group == Group && Kind.Variants.IsValidIndex(Spot.Variant))
			{
				Placed.Add({ FTransform(Spot.Rotation, Spot.Location, Spot.Scale), Kind.Variants[Spot.Variant].Mesh });
			}
		}
		AddOutput(Context, Group, Placed);
	}
	return true;
}

#undef LOCTEXT_NAMESPACE
