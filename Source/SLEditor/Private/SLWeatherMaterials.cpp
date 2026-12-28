#include "SLWeatherMaterials.h"

#include "Materials/Material.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionSkyAtmosphereLightIlluminance.h"
#include "Materials/MaterialExpressionSubstrate.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "SLFallComponent.h"
#include "SLFallParams.h"
#include "SLMaterialGraph.h"
#include "SLWeatherCode.h"

bool FSLWeatherMaterials::BuildFall(UMaterial& Material)
{
	Material.MaterialDomain = MD_Surface;
	Material.BlendMode = BLEND_Translucent;
	Material.TwoSided = true;
	// Tropfen sind in jedem Bild woanders. Ohne dies verschmiert sie die Kantenglättung zu Schlieren.
	Material.bEnableResponsiveAA = true;

	FSLMaterialGraph Graph(Material);
	Graph.SetGroup(TEXT("Regen"));
	auto* const LocalPosition = Graph.Add<UMaterialExpressionLocalPosition>();
	if (LocalPosition != nullptr)
	{
		LocalPosition->IncludedOffsets = EPositionIncludedOffsets::ExcludeOffsets;
	}
	const FSLPin Uv = Graph.Add<UMaterialExpressionTextureCoordinate>();
	const FSLPin Move = Graph.AddCode(TEXT("Flug eines Tropfens"), SLWeatherCode::FallMove, CMOT_Float4,
	{
		{ TEXT("LocalPos"), LocalPosition }, { TEXT("Uv"), Uv }, { TEXT("Random"), Graph.Add<UMaterialExpressionVertexColor>() },
		{ TEXT("Travel"), Graph.AddVector(SLFallParams::Travel, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f)) },
		{ TEXT("Velocity"), Graph.AddVector(SLFallParams::Velocity, FLinearColor(0.0f, 0.0f, 0.0f, 750.0f)) },
		{ TEXT("Drop"), Graph.AddVector(SLFallParams::Drop, FLinearColor(0.035f, 0.35f, 1.0f, 0.0f)) },
		{ TEXT("BoxSize"), Graph.Constant(static_cast<float>(USLFallComponent::BoxSizeCm)) }, { TEXT("BoxHeight"), Graph.Constant(static_cast<float>(USLFallComponent::BoxHeightCm)) }
	});
	Graph.Connect(Graph.Mask(Move, TEXT("RGB")), MP_WorldPositionOffset);

	auto* const Fade = Graph.Add<UMaterialExpressionVertexInterpolator>();
	if (Fade != nullptr)
	{
		Graph.Link(Fade->Input, Graph.Mask(Move, TEXT("A")));
	}
	const FSLPin Shape = Graph.AddCode(TEXT("Licht eines Tropfens"), SLWeatherCode::FallShape, CMOT_Float4,
	{
		{ TEXT("Uv"), Uv }, { TEXT("Fade"), Fade }, { TEXT("Sky"), Graph.Add<UMaterialExpressionSkyAtmosphereDistantLightScatteredLuminance>() },
		{ TEXT("Tint"), Graph.AddVector(SLFallParams::Tint, FLinearColor(0.3f, 0.32f, 0.35f)) }, { TEXT("FlashCdPerM2"), Graph.AddScalar(SLFallParams::FlashCdPerM2, 0.0f) }
	});
	auto* const Unlit = Graph.Add<UMaterialExpressionSubstrateUnlitBSDF>();
	if (Unlit != nullptr)
	{
		Graph.Link(Unlit->EmissiveColor, Graph.Mask(Shape, TEXT("RGB")));
		Graph.Link(Unlit->TransmittanceColor, Graph.Lerp(Graph.Constant(1.0f), Graph.Constant(0.0f), Graph.Mask(Shape, TEXT("A"))));
	}
	Graph.Connect(Unlit, MP_FrontMaterial);

	const bool bComplete = Graph.Finish();
	Material.PostEditChange();
	return bComplete;
}
