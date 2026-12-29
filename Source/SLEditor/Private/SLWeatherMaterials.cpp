#include "SLWeatherMaterials.h"

#include "Engine/Texture.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionSubstrate.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "Materials/MaterialParameterCollection.h"
#include "SLFallComponent.h"
#include "SLFallParams.h"
#include "SLFxCode.h"
#include "SLMaterialGraph.h"
#include "SLMaterialParams.h"
#include "SLWeatherCode.h"

bool FSLWeatherMaterials::BuildFall(UMaterial& Material, UMaterialParameterCollection& World, UTexture& RoofMap)
{
	Material.MaterialDomain = MD_Surface;
	Material.BlendMode = BLEND_Translucent;
	Material.TwoSided = true;
	// Beleuchtet über das Lichtvolumen: Unter einer Laterne leuchtet der Regen auf, im Dunkeln daneben ist er fast unsichtbar.
	Material.TranslucencyLightingMode = TLM_VolumetricNonDirectional;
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
	const FString MoveCode = FString(SLWeatherCode::FallPlace) + SLFxCode::Roof + SLWeatherCode::FallEnd;
	const FSLPin Move = Graph.AddCode(TEXT("Flug eines Tropfens"), *MoveCode, CMOT_Float4,
	{
		{ TEXT("LocalPos"), LocalPosition }, { TEXT("Uv"), Uv }, { TEXT("Random"), Graph.Add<UMaterialExpressionVertexColor>() },
		{ TEXT("Travel"), Graph.AddVector(SLFallParams::Travel, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f)) },
		{ TEXT("Velocity"), Graph.AddVector(SLFallParams::Velocity, FLinearColor(0.0f, 0.0f, 0.0f, 750.0f)) },
		{ TEXT("WindCmS"), Graph.AddVector(SLFallParams::Wind, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f)) },
		{ TEXT("Eye"), Graph.AddVector(SLFallParams::Eye, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f)) },
		{ TEXT("RoofLay"), Graph.AddWorldParam(World, SLWorldParams::RoofMap) }, { TEXT("RoofMap"), Graph.AddTextureObject(SLMaterialParams::RoofTexture, RoofMap) },
		{ TEXT("NearShare"), Graph.Constant(static_cast<float>(USLFallComponent::NearShare)) },
		{ TEXT("Drop"), Graph.AddVector(SLFallParams::Drop, FLinearColor(0.035f, 0.35f, 1.0f, 0.0f)) },
		{ TEXT("BoxSize"), Graph.Constant(static_cast<float>(USLFallComponent::BoxSizeCm)) }, { TEXT("BoxHeight"), Graph.Constant(static_cast<float>(USLFallComponent::BoxHeightCm)) }
	});
	Graph.Connect(Graph.Mask(Move, TEXT("RGB")), MP_WorldPositionOffset);

	auto* const Fade = Graph.Add<UMaterialExpressionVertexInterpolator>();
	if (Fade != nullptr)
	{
		Graph.Link(Fade->Input, Graph.Mask(Move, TEXT("A")));
	}
	const FSLPin Alpha = Graph.AddCode(TEXT("Form eines Tropfens"), SLWeatherCode::FallShape, CMOT_Float1, { { TEXT("Uv"), Uv }, { TEXT("Fade"), Fade } });
	const FSLPin Tint = Graph.AddVector(SLFallParams::Tint, FLinearColor(0.3f, 0.32f, 0.35f));
	auto* const Slab = Graph.Add<UMaterialExpressionSubstrateSlabBSDF>();
	auto* const Veil = Graph.Add<UMaterialExpressionSubstrateWeight>();
	if (Slab != nullptr && Veil != nullptr)
	{
		Graph.Link(Slab->DiffuseAlbedo, Tint);
		Graph.Link(Slab->F0, Graph.Constant(0.0f));
		Graph.Link(Slab->Roughness, Graph.Constant(1.0f));
		// Ein Tropfen steht im Freien und fängt vom Blitz einen Teil des Lichts der ganzen Wolke.
		constexpr float FlashShare = 0.3f;
		Graph.Link(Slab->EmissiveColor, Graph.Product(Tint, Graph.Product(Graph.AddScalar(SLFallParams::FlashCdPerM2, 0.0f), Graph.Constant(FlashShare))));
		Slab->SubSurfaceType = MSS_None;
		Graph.Link(Veil->A, Slab);
		Graph.Link(Veil->Weight, Alpha);
	}
	Graph.Connect(Veil, MP_FrontMaterial);

	const bool bComplete = Graph.Finish();
	Material.PostEditChange();
	return bComplete;
}
