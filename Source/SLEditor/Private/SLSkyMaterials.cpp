#include "SLSkyMaterials.h"

#include "Engine/Texture.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionCloudLayer.h"
#include "Materials/MaterialExpressionEyeAdaptation.h"
#include "Materials/MaterialExpressionSkyAtmosphereLightIlluminance.h"
#include "Materials/MaterialExpressionSkyAtmosphereViewLuminance.h"
#include "Materials/MaterialExpressionSubstrate.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVolumetricAdvancedMaterialInput.h"
#include "Materials/MaterialExpressionVolumetricAdvancedMaterialOutput.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialParameterCollection.h"
#include "SLMaterialGraph.h"
#include "SLSkyCode.h"
#include "SLSkyParams.h"

namespace
{
	// Ausgänge von „Cloud Sample Attributes“
	constexpr int32 AltitudeOutput = 0;
	constexpr int32 ShadowDistanceOutput = 3;

	/** Ausgang von „Volumetric Advanced Input“ mit allen vier Werten aus Conservative Density. */
	constexpr int32 AllCoverOutput = 1;

	/** Ausgang der Eckpunktfarbe, der Alpha allein liefert. */
	constexpr int32 VertexAlphaOutput = 4;
}

void FSLSkyMaterials::FillParams(UMaterialParameterCollection& Collection)
{
	const auto Add = [&Collection](const TCHAR* Name, const FLinearColor& Value)
	{
		FCollectionVectorParameter& Parameter = Collection.VectorParameters.AddDefaulted_GetRef();
		Parameter.ParameterName = Name;
		Parameter.DefaultValue = Value;
	};
	// Erst die Meldung vor und nach der Änderung legt den Speicher für die Grafikkarte an.
	Collection.PreEditChange(nullptr);
	// Schwelle 1 heißt keine Wolke. Den Rest schreibt USLCloudController in jedem Frame.
	Add(SLSkyParams::LowLayer, FLinearColor(1500.0f, 900.0f, 1.0f, 0.04f));
	Add(SLSkyParams::MiddleLayer, FLinearColor(4000.0f, 500.0f, 1.0f, 0.004f));
	Add(SLSkyParams::HighLayer, FLinearColor(8000.0f, 700.0f, 1.0f, 0.0006f));
	Add(SLSkyParams::LowOffset, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	Add(SLSkyParams::MiddleOffset, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	Add(SLSkyParams::HighOffset, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	Add(SLSkyParams::TilesPerM, FLinearColor(1.0f / 24000.0f, 1.0f / 16000.0f, 1.0f / 40000.0f, 1.0f / 4800.0f));
	Add(SLSkyParams::Noise, FLinearColor(0.0f, 0.0f, 0.0f, 0.5f));
	Add(SLSkyParams::Shape, FLinearColor(0.3f, 0.0f, 520.0f, 0.0f));
	Add(SLSkyParams::CloudColor, FLinearColor(0.98f, 0.98f, 0.98f, 1.0f));
	Add(SLSkyParams::Inside, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	Add(SLSkyParams::Flash, FLinearColor(0.0f, 0.0f, 1600.0f, 0.0f));
	Add(SLSkyParams::MoonDirection, FLinearColor(0.0f, 0.0f, 1.0f, 0.99995f));
	Add(SLSkyParams::MoonSun, FLinearColor(0.0f, 0.0f, -1.0f, 4000.0f));
	Add(SLSkyParams::Pole, FLinearColor(0.0f, -0.84f, 0.54f, 2.5f));
	Add(SLSkyParams::SpringPoint, FLinearColor(1.0f, 0.0f, 0.0f, 0.0f));
	Add(SLSkyParams::Stars, FLinearColor(1.0f, 0.004f, 0.0f, 0.0f));
	Collection.PostEditChange();
}

bool FSLSkyMaterials::BuildClouds(UMaterial& Material, UMaterialParameterCollection& Sky, UTexture& Weather, UTexture& ShapeNoise, UTexture& DetailNoise)
{
	Material.MaterialDomain = MD_Volume;
	Material.BlendMode = BLEND_Additive;
	Material.bUsedWithVolumetricCloud = true;

	FSLMaterialGraph Graph(Material);
	const auto Param = [&Graph, &Sky](const TCHAR* Name) { return Graph.AddWorldParam(Sky, Name); };
	const FSLPin Position = Graph.Add<UMaterialExpressionWorldPosition>();
	UMaterialExpression* const Sample = Graph.Add<UMaterialExpressionCloudSampleAttribute>();
	const FSLPin LowLayer = Param(SLSkyParams::LowLayer);
	const FSLPin MiddleLayer = Param(SLSkyParams::MiddleLayer);
	const FSLPin HighLayer = Param(SLSkyParams::HighLayer);
	const FSLPin TilesPerM = Param(SLSkyParams::TilesPerM);
	const FSLPin Shape = Param(SLSkyParams::Shape);
	const FSLPin Inside = Param(SLSkyParams::Inside);

	const FSLPin Cover = Graph.AddCode(TEXT("Grobe Form der Wolken"), SLSkyCode::CloudCover, CMOT_Float4,
	{
		{ TEXT("Position"), Position }, { TEXT("Altitude"), FSLPin(Sample, AltitudeOutput) },
		{ TEXT("LowLayer"), LowLayer }, { TEXT("MiddleLayer"), MiddleLayer }, { TEXT("HighLayer"), HighLayer },
		{ TEXT("LowOffset"), Param(SLSkyParams::LowOffset) }, { TEXT("MiddleOffset"), Param(SLSkyParams::MiddleOffset) }, { TEXT("HighOffset"), Param(SLSkyParams::HighOffset) },
		{ TEXT("TilesPerM"), TilesPerM }, { TEXT("Shape"), Shape }, { TEXT("Inside"), Inside },
		{ TEXT("WeatherMap"), Graph.AddTextureObject(TEXT("WeatherMap"), Weather) }
	});

	auto* const Advanced = Graph.Add<UMaterialExpressionVolumetricAdvancedMaterialOutput>();
	if (Advanced != nullptr)
	{
		Graph.Link(Advanced->ConservativeDensity, Cover);
		// Mehrfach gestreutes Licht: Regenwolken bekommen mehr davon, sonst wären sie von unten schwarz.
		Graph.Link(Advanced->MultiScatteringContribution, Graph.Lerp(Graph.Constant(0.85f), Graph.Constant(1.0f), Graph.Mask(Shape, TEXT("G"))));
		Advanced->ConstMultiScatteringOcclusion = 0.35f;
		Advanced->ConstMultiScatteringEccentricity = 0.4f;
		// Zwei weitere Runden Streuung. Das Licht leuchtet damit tief in die Wolke hinein, statt nach 50 m zu enden.
		Advanced->MultiScatteringApproximationOctaveCount = 2;
		// Tröpfchen streuen stark nach vorn, das ergibt den hellen Rand vor der Sonne, und etwas zurück.
		Advanced->ConstPhaseG = 0.8f;
		Advanced->ConstPhaseG2 = -0.25f;
		Advanced->ConstPhaseBlend = 0.4f;
		Advanced->bGroundContribution = false;
		Advanced->bGrayScaleMaterial = false;
		Advanced->bRayMarchVolumeShadow = true;
	}

	const FSLPin Density = Graph.AddCode(TEXT("Dichte der Wolken"), SLSkyCode::CloudDensity, CMOT_Float2,
	{
		{ TEXT("Position"), Position }, { TEXT("Cover"), FSLPin(Graph.Add<UMaterialExpressionVolumetricAdvancedMaterialInput>(), AllCoverOutput) },
		{ TEXT("ShadowDistance"), FSLPin(Sample, ShadowDistanceOutput) },
		{ TEXT("LowLayer"), LowLayer }, { TEXT("MiddleLayer"), MiddleLayer }, { TEXT("HighLayer"), HighLayer },
		{ TEXT("TilesPerM"), TilesPerM }, { TEXT("Noise"), Param(SLSkyParams::Noise) }, { TEXT("Shape"), Shape }, { TEXT("Inside"), Inside },
		{ TEXT("CloudShape"), Graph.AddTextureObject(TEXT("CloudShape"), ShapeNoise) }, { TEXT("CloudDetail"), Graph.AddTextureObject(TEXT("CloudDetail"), DetailNoise) }
	});
	auto* const Cloud = Graph.Add<UMaterialExpressionSubstrateVolumetricFogCloudBSDF>();
	if (Cloud != nullptr)
	{
		Graph.Link(Cloud->Albedo, Graph.Product(Graph.Mask(Param(SLSkyParams::CloudColor), TEXT("RGB")), Graph.Mask(Density, TEXT("G"))));
		const FSLPin Extinction = Graph.Mask(Density, TEXT("R"));
		Graph.Link(Cloud->Extinction, Extinction);
		Graph.Link(Cloud->EmissiveColor, Graph.AddCode(TEXT("Blitz in den Wolken"), SLSkyCode::CloudFlash, CMOT_Float3,
			{ { TEXT("Position"), Position }, { TEXT("Flash"), Param(SLSkyParams::Flash) }, { TEXT("Extinction"), Extinction } }));
	}
	Graph.Connect(Cloud, MP_FrontMaterial);

	const bool bComplete = Graph.Finish();
	Material.PostEditChange();
	return bComplete;
}

bool FSLSkyMaterials::BuildNightSky(UMaterial& Material, UMaterialParameterCollection& Sky, UTexture& MilkyWay, UTexture& Moon)
{
	Material.MaterialDomain = MD_Surface;
	Material.BlendMode = BLEND_Opaque;
	Material.TwoSided = true;
	// Eigener Durchgang der Engine nach allen Oberflächen. Sie zeichnet dann selbst keinen Himmel mehr, das macht dieses Material.
	Material.bIsSky = true;

	FSLMaterialGraph Graph(Material);
	const auto Param = [&Graph, &Sky](const TCHAR* Name) { return Graph.AddWorldParam(Sky, Name); };
	UMaterialExpression* const Star = Graph.Add<UMaterialExpressionVertexColor>();
	const FSLPin Night = Graph.AddCode(TEXT("Sterne und Mond"), SLSkyCode::NightSky, CMOT_Float3,
	{
		{ TEXT("ToCamera"), Graph.Add<UMaterialExpressionCameraVectorWS>() }, { TEXT("Uv"), Graph.Add<UMaterialExpressionTextureCoordinate>() },
		{ TEXT("Star"), Graph.Append(Star, FSLPin(Star, VertexAlphaOutput)) }, { TEXT("Exposure"), Graph.Add<UMaterialExpressionEyeAdaptation>() },
		{ TEXT("MoonDirection"), Param(SLSkyParams::MoonDirection) }, { TEXT("MoonSun"), Param(SLSkyParams::MoonSun) },
		{ TEXT("Pole"), Param(SLSkyParams::Pole) }, { TEXT("SpringPoint"), Param(SLSkyParams::SpringPoint) }, { TEXT("Stars"), Param(SLSkyParams::Stars) },
		{ TEXT("MilkyWay"), Graph.AddTextureObject(TEXT("MilkyWay"), MilkyWay) }, { TEXT("MoonMap"), Graph.AddTextureObject(TEXT("MoonMap"), Moon) }
	});

	const FSLPin Atmosphere = Graph.Add<UMaterialExpressionSkyAtmosphereViewLuminance>();
	auto* const SunDisk = Graph.Add<UMaterialExpressionSkyAtmosphereLightDiskLuminance>();
	if (SunDisk != nullptr)
	{
		SunDisk->LightIndex = 0;
	}
	auto* const Unlit = Graph.Add<UMaterialExpressionSubstrateUnlitBSDF>();
	if (Unlit != nullptr)
	{
		Graph.Link(Unlit->EmissiveColor, Graph.Sum(Graph.Sum(Atmosphere, SunDisk), Night));
	}
	Graph.Connect(Unlit, MP_FrontMaterial);

	const bool bComplete = Graph.Finish();
	Material.PostEditChange();
	return bComplete;
}
