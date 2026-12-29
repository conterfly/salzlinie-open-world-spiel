#include "SLFarLightMaterial.h"

#include "Materials/Material.h"
#include "Materials/MaterialExpressionSubstrate.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "SLFarLightCode.h"
#include "SLMaterialGraph.h"
#include "SLPowerGrid.h"

bool FSLFarLightMaterial::Build(UMaterial& Material)
{
	Material.MaterialDomain = MD_Surface;
	// Deckend, damit Nebel und Dunst wie bei allem anderen darüberliegen.
	Material.BlendMode = BLEND_Opaque;
	Material.TwoSided = true;
	Material.bUsedWithInstancedStaticMeshes = true;

	FSLMaterialGraph Graph(Material);
	Graph.SetGroup(TEXT("Lichtpunkt"));
	auto* const Center = Graph.Add<UMaterialExpressionWorldPosition>();
	if (Center != nullptr)
	{
		// Bezogen auf die Kamera: Auf 10 km Entfernung reicht die Genauigkeit sonst nicht.
		Center->WorldPositionShaderOffset = WPT_CameraRelativeNoOffsets;
	}
	constexpr float LampHalfCm = 15.0f;
	const FSLPin Move = Graph.AddCode(TEXT("Lichtpunkt aufziehen"), SLFarLightCode::Move, CMOT_Float4,
	{
		{ TEXT("Center"), Center }, { TEXT("Uv"), Graph.Add<UMaterialExpressionTextureCoordinate>() }, { TEXT("LampHalfCm"), Graph.Constant(LampHalfCm) },
		{ TEXT("Order01"), Graph.AddInstanceValue(ASLPowerGrid::FarDataCount - 1) },
		{ TEXT("StartM"), Graph.AddScalar(SLMaterialParams::FarStartM, 120.0f) }, { TEXT("PixelCount"), Graph.AddScalar(SLMaterialParams::FarPixelCount, 1.6f) },
		{ TEXT("Off01"), Graph.AddObjectScalar(TEXT("Off01"), SLGlowData::Off01) }, { TEXT("Waiting01"), Graph.AddObjectScalar(TEXT("Waiting01"), SLGlowData::Waiting01) },
		{ TEXT("Gone01"), Graph.AddObjectScalar(TEXT("Gone01"), SLGlowData::Gone01) }
	});
	Graph.Connect(Graph.Mask(Move, TEXT("RGB")), MP_WorldPositionOffset);

	auto* const Glow = Graph.Add<UMaterialExpressionVertexInterpolator>();
	if (Glow != nullptr)
	{
		const FSLPin Color = Graph.Append(Graph.Append(Graph.AddInstanceValue(0), Graph.AddInstanceValue(1)), Graph.AddInstanceValue(2));
		Graph.Link(Glow->Input, Graph.Product(Color, Graph.Mask(Move, TEXT("A"))));
	}
	auto* const Unlit = Graph.Add<UMaterialExpressionSubstrateUnlitBSDF>();
	if (Unlit != nullptr)
	{
		Graph.Link(Unlit->EmissiveColor, Glow);
	}
	Graph.Connect(Unlit, MP_FrontMaterial);

	const bool bComplete = Graph.Finish();
	Material.PostEditChange();
	return bComplete;
}
