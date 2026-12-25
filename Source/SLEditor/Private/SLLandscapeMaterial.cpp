#include "SLLandscapeMaterial.h"

#include "Data/SLSurfaceTable.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionDivide.h"
#include "Materials/MaterialExpressionLandscapeLayerBlend.h"
#include "Materials/MaterialExpressionLandscapeLayerCoords.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "SLLog.h"
#include "SLMaterialGraph.h"
#include "SLSurfaceTypes.h"

namespace
{
	/** Kantenlänge einer Bodentextur in der Welt. Später in M_Landscape über TextureSizeM ändern. */
	constexpr float DefaultTextureSizeM = 2.0f;

	/** Lage der Knoten im Material-Editor. */
	constexpr int32 RowHeight = 900;

	void AddLayer(UMaterialExpressionLandscapeLayerBlend& Blend, const TCHAR* Name, UMaterialExpression* Input)
	{
		FLayerBlendInput& Layer = Blend.Layers.AddDefaulted_GetRef();
		Layer.LayerName = FName(Name);
		Layer.BlendType = LB_WeightBlend;
		// Nur für die Vorschaukugel im Material-Editor: Sie zeigt die erste Ebene.
		Layer.PreviewWeight = Blend.Layers.Num() == 1 ? 1.0f : 0.0f;
		Layer.LayerInput.Connect(0, Input);
	}
}

bool FSLLandscapeMaterial::Build(UMaterial& Material, const USLSurfaceTable& Table)
{
	const TCHAR* const White = FSLMaterialGraph::White;
	const TCHAR* const FlatNormal = FSLMaterialGraph::FlatNormal;

	FSLMaterialGraph Graph(Material);
	auto* const LayerCoords = Graph.Add<UMaterialExpressionLandscapeLayerCoords>(-2000, 0);
	auto* const TextureSize = Graph.Add<UMaterialExpressionScalarParameter>(-2000, 200);
	auto* const Coordinates = Graph.Add<UMaterialExpressionDivide>(-1700, 0);
	auto* const ColorBlend = Graph.Add<UMaterialExpressionLandscapeLayerBlend>(-500, 0);
	auto* const NormalBlend = Graph.Add<UMaterialExpressionLandscapeLayerBlend>(-500, 500);
	auto* const OrmBlend = Graph.Add<UMaterialExpressionLandscapeLayerBlend>(-500, 1000);
	auto* const Occlusion = Graph.Add<UMaterialExpressionComponentMask>(-250, 1000);
	auto* const Roughness = Graph.Add<UMaterialExpressionComponentMask>(-250, 1150);
	if (!Graph.IsComplete())
	{
		UE_LOG(LogSLEditor, Error, TEXT("M_Landscape: Material-Knoten nicht anlegbar"));
		return false;
	}

	// Das Raster des Geländes ist 1 m, eine Einheit der Koordinaten entspricht also 1 m.
	TextureSize->ParameterName = TEXT("TextureSizeM");
	TextureSize->DefaultValue = DefaultTextureSizeM;
	Coordinates->A.Connect(0, LayerCoords);
	Coordinates->B.Connect(0, TextureSize);

	int32 Y = 0;
	for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
	{
		const FString Name = Type.Name;
		UMaterialExpression* const Color = Graph.AddTexture(Name + TEXT("_BaseColor"), White, Coordinates, -1300, Y);
		UMaterialExpression* const Normal = Graph.AddTexture(Name + TEXT("_Normal"), FlatNormal, Coordinates, -1300, Y + 300);
		UMaterialExpression* const Orm = Graph.AddTexture(Name + TEXT("_ORM"), White, Coordinates, -1300, Y + 600);
		auto* const Tint = Graph.Add<UMaterialExpressionVectorParameter>(-1000, Y + 200);
		auto* const Tinted = Graph.Add<UMaterialExpressionMultiply>(-800, Y);
		if (!Graph.IsComplete())
		{
			UE_LOG(LogSLEditor, Error, TEXT("M_Landscape: Ebene %s nicht anlegbar. Fehlt %s oder %s in dieser Engine?"), *Name, White, FlatNormal);
			return false;
		}

		const FSLSurfaceRow* const Row = Table.FindRow(Type.Tag);
		Tint->ParameterName = FName(*(Name + TEXT("_Tint")));
		Tint->DefaultValue = Row != nullptr ? Row->DustColor : FLinearColor::Gray;
		Tinted->A.Connect(0, Color);
		Tinted->B.Connect(0, Tint);

		AddLayer(*ColorBlend, Type.Name, Tinted);
		AddLayer(*NormalBlend, Type.Name, Normal);
		AddLayer(*OrmBlend, Type.Name, Orm);
		Y += RowHeight;
	}

	// ORM: Rot = Verdeckung, Grün = Rauheit. Blau (Metall) ist bei Böden immer 0 und bleibt unbenutzt.
	Occlusion->R = true;
	Occlusion->G = Occlusion->B = Occlusion->A = false;
	Occlusion->Input.Connect(0, OrmBlend);
	Roughness->G = true;
	Roughness->R = Roughness->B = Roughness->A = false;
	Roughness->Input.Connect(0, OrmBlend);

	const bool bConnected = Graph.Connect(ColorBlend, MP_BaseColor) && Graph.Connect(NormalBlend, MP_Normal)
		&& Graph.Connect(Occlusion, MP_AmbientOcclusion) && Graph.Connect(Roughness, MP_Roughness);
	if (!bConnected)
	{
		UE_LOG(LogSLEditor, Error, TEXT("M_Landscape: Ausgaenge nicht verbindbar"));
		return false;
	}

	// Ohne diesen Schalter fehlt die Nanite-Variante im gepackten Spiel.
	Material.bUsedWithNanite = true;
	Material.PostEditChange();
	return true;
}
