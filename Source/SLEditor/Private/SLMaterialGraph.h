// Legt Material-Knoten an und merkt sich, ob einer fehlt.

#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"

class FSLMaterialGraph
{
public:
	/** Texturen der Engine als Vorgabe, bis eigene da sind. */
	static constexpr const TCHAR* White = TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture");
	static constexpr const TCHAR* FlatNormal = TEXT("/Engine/EngineMaterials/DefaultNormal.DefaultNormal");

	explicit FSLMaterialGraph(UMaterial& InMaterial) : Material(InMaterial) {}

	/** nullptr, wenn es die Klasse nicht gibt. */
	UMaterialExpression* Add(UClass* NodeClass, int32 X, int32 Y)
	{
		UMaterialExpression* const Node = NodeClass != nullptr ? UMaterialEditingLibrary::CreateMaterialExpression(&Material, NodeClass, X, Y) : nullptr;
		bComplete &= Node != nullptr;
		return Node;
	}

	template <typename NodeType>
	NodeType* Add(int32 X, int32 Y)
	{
		return Cast<NodeType>(Add(NodeType::StaticClass(), X, Y));
	}

	/** Textur-Parameter. Die Sampler teilen sich alle Texturen, sonst reichen die 16 der Grafikkarte nicht. */
	UMaterialExpression* AddTexture(const FString& Name, const TCHAR* DefaultTexture, UMaterialExpression* Coordinates, int32 X, int32 Y)
	{
		UMaterialExpressionTextureSampleParameter2D* const Node = Add<UMaterialExpressionTextureSampleParameter2D>(X, Y);
		UTexture* const Texture = LoadObject<UTexture>(nullptr, DefaultTexture);
		if (Node == nullptr || Texture == nullptr)
		{
			bComplete = false;
			return Node;
		}
		Node->ParameterName = FName(*Name);
		Node->Texture = Texture;
		Node->AutoSetSampleType();
		Node->SamplerSource = SSM_Wrap_WorldGroupSettings;
		Node->Coordinates.Connect(0, Coordinates);
		return Node;
	}

	bool Connect(UMaterialExpression* Node, EMaterialProperty Property)
	{
		bComplete &= UMaterialEditingLibrary::ConnectMaterialProperty(Node, FString(), Property);
		return bComplete;
	}

	bool IsComplete() const { return bComplete; }

private:
	UMaterial& Material;
	bool bComplete = true;
};
