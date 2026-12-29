#include "SLPlantGraphs.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Elements/PCGStaticMeshSpawner.h"
#include "Elements/PCGTypedGetter.h"
#include "Engine/CollisionProfile.h"
#include "MeshSelectors/PCGMeshSelectorByAttribute.h"
#include "PCGGraph.h"
#include "PCGNode.h"
#include "PCGPin.h"
#include "SLBushComponent.h"
#include "SLLog.h"
#include "SLPlantScatterSettings.h"
#include "SLTreeComponent.h"
#include "SLVegetationSettings.h"

namespace
{
	// Sichtweiten aus dem Master
	constexpr int32 TreeViewCm = 300000;
	constexpr int32 BushViewCm = 40000;
	constexpr int32 GrassViewCm = 8000;
	constexpr int32 PitViewCm = 15000;

	/** Weiter weg sieht man Wind nicht mehr. Ohne Bewegung bleibt auch der Schatten im Zwischenspeicher. */
	constexpr int32 CalmDistanceCm = 15000;

	// Abstände der Knoten im Editor
	constexpr int32 ColumnWidth = 350;
	constexpr int32 RowHeight = 220;

	template <typename SettingsType>
	UPCGNode* AddNode(UPCGGraph& Graph, SettingsType*& OutSettings, int32 Column, int32 Row)
	{
		UPCGNode* const Node = Graph.AddNodeOfType<SettingsType>(OutSettings);
		if (Node == nullptr || OutSettings == nullptr)
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s: Knoten %s laesst sich nicht anlegen"), *Graph.GetName(), *SettingsType::StaticClass()->GetName());
			return nullptr;
		}
#if WITH_EDITOR
		Node->SetNodePosition(Column * ColumnWidth, Row * RowHeight);
#endif
		return Node;
	}

	void SetUpDescriptor(FPCGSoftISMComponentDescriptor& Look, ESLPlantGroup Group)
	{
		const bool bIsTree = Group == ESLPlantGroup::Tree || Group == ESLPlantGroup::ThinTree;
		const bool bYields = Group == ESLPlantGroup::ThinTree || Group == ESLPlantGroup::Bush;
		const bool bLow = Group == ESLPlantGroup::Grass || Group == ESLPlantGroup::Cover;
		Look.ComponentClass = bIsTree ? USLTreeComponent::StaticClass() : bYields ? USLBushComponent::StaticClass() : UInstancedStaticMeshComponent::StaticClass();
		Look.Mobility = EComponentMobility::Static;
		Look.InstanceEndCullDistance = FSLPlantGraphs::GetViewCm(Group);
		Look.InstanceStartCullDistance = Look.InstanceEndCullDistance * 8 / 10;
		Look.WorldPositionOffsetDisableDistance = CalmDistanceCm;
		Look.bEvaluateWorldPositionOffset = Group != ESLPlantGroup::Pit;
		Look.bUseDefaultCollision = false;
		Look.BodyInstance.SetCollisionProfileName(
			Group == ESLPlantGroup::Tree ? UCollisionProfile::BlockAll_ProfileName
			: Group == ESLPlantGroup::ThinTree ? USLTreeComponent::ThinProfileName
			: Group == ESLPlantGroup::Bush ? USLBushComponent::ProfileName
			: UCollisionProfile::NoCollision_ProfileName);
		Look.bGenerateOverlapEvents = bYields;
		Look.bCanEverAffectNavigation = Group == ESLPlantGroup::Tree;
		// Gras ohne eigenen Schatten: Zehntausende bewegte Halme würden den Schattenspeicher jeden Frame neu füllen.
		Look.bCastShadow = !bLow;
		Look.bAffectDistanceFieldLighting = Group == ESLPlantGroup::Tree;
		Look.bIncludeInHLOD = bIsTree;
	}

	bool AddSpawner(UPCGGraph& Graph, UPCGNode& Plants, ESLPlantGroup Group, int32 Row)
	{
		UPCGStaticMeshSpawnerSettings* Spawner = nullptr;
		UPCGNode* const Node = AddNode(Graph, Spawner, /*Column*/ 2, Row);
		if (Node == nullptr)
		{
			return false;
		}
		Spawner->SetMeshSelectorType(UPCGMeshSelectorByAttribute::StaticClass());
		auto* const Selector = Cast<UPCGMeshSelectorByAttribute>(Spawner->MeshSelectorParameters);
		if (Selector == nullptr)
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s: Der Static Mesh Spawner nimmt die Auswahl nach Attribut nicht an"), *Graph.GetName());
			return false;
		}
		Selector->AttributeName = SLPlantPins::Mesh;
		SetUpDescriptor(Selector->TemplateDescriptor, Group);
		// Sonst tauscht PCG die Komponentenklasse aus, und Büsche bremsen nicht mehr.
		Spawner->bAllowDescriptorChanges = false;
		Graph.AddEdge(&Plants, SLPlantPins::GetOutput(Group), Node, PCGPinConstants::DefaultInputLabel);
		return true;
	}

	/** Gras entsteht in kleinen Stücken rund um die Kamera statt für die ganze Karte. */
	bool SetUpRuntimeGrid(UPCGGraph& Graph)
	{
		Graph.bUseHierarchicalGeneration = true;
		Graph.HiGenGridSize = EPCGHiGenGrid::Grid32;
		Graph.bUse2DGrid = true;
		static_assert(FSLPlantGraphs::GrassCellCm == static_cast<int32>(EPCGHiGenGrid::Grid32) * 100, "Raster und Zellgroesse gehoeren zusammen");

		// Die Entfernungen sind in C++ geschützt, im Editor aber einstellbar. [PRÜFEN] Name des Felds in 5.9.
		const FStructProperty* const Property = CastField<FStructProperty>(FPCGRuntimeGenerationRadii::StaticStruct()->FindPropertyByName(TEXT("Radius3200")));
		if (Property == nullptr)
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s: PCG kennt das Feld Radius3200 nicht. Im Graphen unter Generation Radii 8000 eintragen"), *Graph.GetName());
			return false;
		}
		Property->ContainerPtrToValuePtr<FPerQualityLevelFloat>(&Graph.GenerationRadii)->Default = GrassViewCm;
		Graph.GenerationRadii.ComputeHash();
		return true;
	}
}

int32 FSLPlantGraphs::GetViewCm(ESLPlantGroup Group)
{
	switch (Group)
	{
	case ESLPlantGroup::Tree:
	case ESLPlantGroup::ThinTree:
		return TreeViewCm;
	case ESLPlantGroup::Bush:
		return BushViewCm;
	case ESLPlantGroup::Pit:
		return PitViewCm;
	default:
		return GrassViewCm;
	}
}

bool FSLPlantGraphs::Fill(UPCGGraph& Graph, ESLPlantSet Set, USLVegetationSettings& Settings)
{
	USLPlantScatterSettings* Plants = nullptr;
	UPCGNode* const PlantNode = AddNode(Graph, Plants, /*Column*/ 1, /*Row*/ 0);
	if (PlantNode == nullptr)
	{
		return false;
	}
	Plants->Vegetation = &Settings;
	Plants->Set = Set;
	// Die Auswahl bestimmt, welche Ein- und Ausgänge es gibt.
	PlantNode->UpdateAfterSettingsChangeDuringCreation();

	if (Set != ESLPlantSet::Street)
	{
		UPCGGetLandscapeSettings* Ground = nullptr;
		UPCGNode* const GroundNode = AddNode(Graph, Ground, /*Column*/ 0, /*Row*/ 0);
		if (GroundNode == nullptr)
		{
			return false;
		}
		Ground->SamplingProperties.bGetHeightOnly = false;
		Ground->SamplingProperties.bGetLayerWeights = true;
		Graph.AddEdge(GroundNode, PCGPinConstants::DefaultOutputLabel, PlantNode, SLPlantPins::Surface);
	}

	int32 Row = 0;
	for (const ESLPlantGroup Group : SLPlantPins::GetGroups(Set))
	{
		if (!AddSpawner(Graph, *PlantNode, Group, Row++))
		{
			return false;
		}
	}
	return Set != ESLPlantSet::Ground || SetUpRuntimeGrid(Graph);
}
