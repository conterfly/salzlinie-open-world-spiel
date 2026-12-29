#include "SLFxMaterials.h"

#include "Engine/Texture.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionSubstrate.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialParameterCollection.h"
#include "SLFallParams.h"
#include "SLFxCode.h"
#include "SLMaterialGraph.h"
#include "SLMaterialParams.h"
#include "SLRainSplashComponent.h"

namespace
{
	/** Was jedes der fünf Materialien braucht: die Zahlen des Effekts, den Flug und das Alter. */
	struct FFxNodes
	{
		FSLPin Uv;
		/** 36 Zahlen aus FSLFxBurst, je vier. */
		FSLPin Data[9];
		/** Verschiebung der Ecke und eine Zahl je Teilchen, siehe SLFxCode. */
		FSLPin Move;
		/** W aus Move, für den Bildpunkt. */
		FSLPin Extra;
		FSLPin Life;
		/** Ort des Bildpunkts, von der Kamera aus gesehen. */
		FSLPin FromEye;
	};

	FSLPin AddPlace(FSLMaterialGraph& Graph, EWorldPositionIncludedOffsets Offsets)
	{
		auto* const Place = Graph.Add<UMaterialExpressionWorldPosition>();
		if (Place != nullptr)
		{
			Place->WorldPositionShaderOffset = Offsets;
		}
		return Place;
	}

	FSLPin AddLocalPlace(FSLMaterialGraph& Graph)
	{
		auto* const Place = Graph.Add<UMaterialExpressionLocalPosition>();
		if (Place != nullptr)
		{
			Place->IncludedOffsets = EPositionIncludedOffsets::ExcludeOffsets;
		}
		return Place;
	}

	/** Rechnet den Wert je Ecke statt je Bildpunkt. */
	FSLPin AddPerVertex(FSLMaterialGraph& Graph, FSLPin Value)
	{
		auto* const Node = Graph.Add<UMaterialExpressionVertexInterpolator>();
		if (Node != nullptr)
		{
			Graph.Link(Node->Input, Value);
		}
		return Node;
	}

	/** Corner: letztes Stück HLSL, das die vier Ecken setzt. bTurns: Vierecke drehen sich in der Bildebene. */
	FFxNodes AddFlight(FSLMaterialGraph& Graph, UMaterialParameterCollection& World, const TCHAR* Corner, bool bTurns)
	{
		FFxNodes Nodes;
		Graph.SetGroup(TEXT("Effekt"));
		Nodes.Uv = Graph.Add<UMaterialExpressionTextureCoordinate>();
		constexpr int32 FloatsPerVector = 4;
		for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Nodes.Data)); ++Index)
		{
			Nodes.Data[Index] = Graph.AddObjectVector(*FString::Printf(TEXT("Data%d"), Index), Index * FloatsPerVector);
		}
		const FSLPin Quad = Graph.Add<UMaterialExpressionVertexColor>();
		const FSLPin Clock = Graph.AddWorldParam(World, SLWorldParams::FxClockSec);
		const FSLPin Turn = Graph.Constant(bTurns ? 1.0f : 0.0f);
		const FString MoveCode = FString(SLFxCode::Timing) + SLFxCode::Fly + Corner;
		Nodes.Move = Graph.AddCode(TEXT("Flug eines Teilchens"), *MoveCode, CMOT_Float4,
		{
			{ TEXT("LocalPos"), AddLocalPlace(Graph) }, { TEXT("FromEye"), AddPlace(Graph, WPT_CameraRelativeNoOffsets) }, { TEXT("Uv"), Nodes.Uv },
			{ TEXT("Quad"), Quad }, { TEXT("Clock"), Clock },
			{ TEXT("Data0"), Nodes.Data[0] }, { TEXT("Data1"), Nodes.Data[1] }, { TEXT("Data2"), Nodes.Data[2] }, { TEXT("Data3"), Nodes.Data[3] }, { TEXT("Data4"), Nodes.Data[4] },
			{ TEXT("Data5"), Nodes.Data[5] }, { TEXT("Data6"), Nodes.Data[6] }, { TEXT("Data8"), Nodes.Data[8] }
		});
		Graph.Connect(Graph.Mask(Nodes.Move, TEXT("RGB")), MP_WorldPositionOffset);
		Nodes.Extra = AddPerVertex(Graph, Graph.Mask(Nodes.Move, TEXT("A")));
		const FString LifeCode = FString(SLFxCode::Timing) + SLFxCode::Life;
		Nodes.Life = AddPerVertex(Graph, Graph.AddCode(TEXT("Alter eines Teilchens"), *LifeCode, CMOT_Float4,
		{
			{ TEXT("Quad"), Quad }, { TEXT("Clock"), Clock }, { TEXT("PuffTurn"), Turn },
			{ TEXT("Data0"), Nodes.Data[0] }, { TEXT("Data6"), Nodes.Data[6] }, { TEXT("Data8"), Nodes.Data[8] }
		}));
		Nodes.FromEye = AddPlace(Graph, WPT_CameraRelative);
		return Nodes;
	}

	/** Matte Fläche, durch die man teilweise hindurchsieht. */
	void ConnectVeil(FSLMaterialGraph& Graph, FSLPin Color, FSLPin Normal, FSLPin Glow, FSLPin Alpha)
	{
		auto* const Slab = Graph.Add<UMaterialExpressionSubstrateSlabBSDF>();
		auto* const Veil = Graph.Add<UMaterialExpressionSubstrateWeight>();
		if (Slab == nullptr || Veil == nullptr)
		{
			return;
		}
		Graph.Link(Slab->DiffuseAlbedo, Color);
		Graph.Link(Slab->F0, Graph.Constant(0.0f));
		Graph.Link(Slab->Roughness, Graph.Constant(1.0f));
		if (Normal.Node != nullptr)
		{
			Graph.Link(Slab->Normal, Normal);
		}
		if (Glow.Node != nullptr)
		{
			Graph.Link(Slab->EmissiveColor, Glow);
		}
		Slab->SubSurfaceType = MSS_None;
		Graph.Link(Veil->A, Slab);
		Graph.Link(Veil->Weight, Alpha);
		Graph.Connect(Veil, MP_FrontMaterial);
	}

	/** Reines Licht. Cover verdeckt den Hintergrund. */
	void ConnectGlow(FSLMaterialGraph& Graph, FSLPin Light, FSLPin Cover)
	{
		auto* const Unlit = Graph.Add<UMaterialExpressionSubstrateUnlitBSDF>();
		if (Unlit == nullptr)
		{
			return;
		}
		Graph.Link(Unlit->EmissiveColor, Light);
		Graph.Link(Unlit->TransmittanceColor, Graph.Lerp(Graph.Constant(1.0f), Graph.Constant(0.0f), Cover));
		Graph.Connect(Unlit, MP_FrontMaterial);
	}

	/** Bild aus der Folge, passend zum Alter. */
	FSLPin AddPage(FSLMaterialGraph& Graph, const FFxNodes& Nodes, UTexture& Book)
	{
		return Graph.AddCode(TEXT("Bild aus der Folge"), SLFxCode::Page, CMOT_Float4,
			{ { TEXT("Uv"), Nodes.Uv }, { TEXT("Life"), Nodes.Life }, { TEXT("Book"), Graph.AddTextureObject(TEXT("Book"), Book) } });
	}

	/** Je größer die Wolke, desto weicher taucht sie in den Boden ein. */
	FSLPin SoftenEdge(FSLMaterialGraph& Graph, const FFxNodes& Nodes, FSLPin Alpha)
	{
		constexpr float EdgeShare = 0.25f;
		return Graph.AddSoftEdge(Alpha, Graph.Max(Graph.Product(Nodes.Extra, Graph.Constant(EdgeShare)), Graph.Constant(1.0f)));
	}

	void BuildSmoke(FSLMaterialGraph& Graph, UMaterialParameterCollection& World, UTexture& Book)
	{
		const FFxNodes Nodes = AddFlight(Graph, World, SLFxCode::PuffCorner, /*bTurns*/ true);
		const FSLPin Page = AddPage(Graph, Nodes, Book);
		const FSLPin Alpha = Graph.AddCode(TEXT("Deckkraft der Wolke"), SLFxCode::SmokeAlpha, CMOT_Float1,
		{
			{ TEXT("Density"), Graph.Mask(Page, TEXT("A")) }, { TEXT("Opacity01"), Graph.Mask(Nodes.Data[7], TEXT("A")) }, { TEXT("Life"), Nodes.Life },
			{ TEXT("Size"), Nodes.Extra }, { TEXT("FromEye"), Nodes.FromEye }
		});
		const FSLPin Normal = Graph.AddCode(TEXT("Lichtseite der Wolke"), SLFxCode::SmokeNormal, CMOT_Float3, { { TEXT("Page"), Page }, { TEXT("Life"), Nodes.Life } });
		// Im Inneren kommt weniger Licht an.
		constexpr float Darkest = 0.35f;
		const FSLPin Shade = Graph.Lerp(Graph.Constant(Darkest), Graph.Constant(1.0f), Graph.Mask(Page, TEXT("B")));
		ConnectVeil(Graph, Graph.Product(Graph.Mask(Nodes.Data[7], TEXT("RGB")), Shade), Normal, FSLPin(), SoftenEdge(Graph, Nodes, Alpha));
	}

	void BuildFire(FSLMaterialGraph& Graph, UMaterialParameterCollection& World, UTexture& Book)
	{
		const FFxNodes Nodes = AddFlight(Graph, World, SLFxCode::PuffCorner, /*bTurns*/ false);
		const FSLPin Light = Graph.AddCode(TEXT("Licht der Flamme"), SLFxCode::FireLight, CMOT_Float4,
		{
			{ TEXT("Page"), AddPage(Graph, Nodes, Book) }, { TEXT("Life"), Nodes.Life }, { TEXT("Size"), Nodes.Extra }, { TEXT("FromEye"), Nodes.FromEye },
			{ TEXT("Color"), Nodes.Data[7] }, { TEXT("Glow"), Graph.Mask(Nodes.Data[8], TEXT("B")) }
		});
		const FSLPin Soft = SoftenEdge(Graph, Nodes, Graph.Constant(1.0f));
		ConnectGlow(Graph, Graph.Product(Graph.Mask(Light, TEXT("RGB")), Soft), Graph.Product(Graph.Mask(Light, TEXT("A")), Soft));
	}

	void BuildSpark(FSLMaterialGraph& Graph, UMaterialParameterCollection& World)
	{
		const FFxNodes Nodes = AddFlight(Graph, World, SLFxCode::StreakCorner, /*bTurns*/ false);
		const FSLPin Light = Graph.AddCode(TEXT("Licht des Funkens"), SLFxCode::SparkLight, CMOT_Float3,
		{
			{ TEXT("Uv"), Nodes.Uv }, { TEXT("Life"), Nodes.Life }, { TEXT("Dim"), Nodes.Extra }, { TEXT("Color"), Nodes.Data[7] }, { TEXT("Glow"), Graph.Mask(Nodes.Data[8], TEXT("B")) }
		});
		ConnectGlow(Graph, Light, Graph.Constant(0.0f));
	}

	void BuildDrop(FSLMaterialGraph& Graph, UMaterialParameterCollection& World)
	{
		const FFxNodes Nodes = AddFlight(Graph, World, SLFxCode::StreakCorner, /*bTurns*/ false);
		const FSLPin Alpha = Graph.AddCode(TEXT("Deckkraft des Tropfens"), SLFxCode::DropAlpha, CMOT_Float1,
		{
			{ TEXT("Uv"), Nodes.Uv }, { TEXT("Life"), Nodes.Life }, { TEXT("Dim"), Nodes.Extra }, { TEXT("Opacity01"), Graph.Mask(Nodes.Data[7], TEXT("A")) }
		});
		ConnectVeil(Graph, Graph.Mask(Nodes.Data[7], TEXT("RGB")), FSLPin(), FSLPin(), Alpha);
	}

	void BuildBit(FSLMaterialGraph& Graph, UMaterialParameterCollection& World)
	{
		const FFxNodes Nodes = AddFlight(Graph, World, SLFxCode::BitCorner, /*bTurns*/ false);
		const FSLPin Shape = Graph.Mask(Nodes.Data[8], TEXT("A"));
		auto* const Slab = Graph.Add<UMaterialExpressionSubstrateSlabBSDF>();
		if (Slab == nullptr)
		{
			return;
		}
		Graph.Link(Slab->DiffuseAlbedo, Graph.AddCode(TEXT("Farbe des Stuecks"), SLFxCode::BitColor, CMOT_Float3,
			{ { TEXT("Uv"), Nodes.Uv }, { TEXT("Random01"), Nodes.Extra }, { TEXT("Shape"), Shape }, { TEXT("Color"), Nodes.Data[7] } }));
		Graph.Link(Slab->Roughness, Graph.AddCode(TEXT("Glas glaenzt"), SLFxCode::BitRoughness, CMOT_Float1, { { TEXT("Shape"), Shape } }));
		Graph.Link(Slab->Normal, Graph.AddCode(TEXT("Lage des Stuecks"), SLFxCode::BitNormal, CMOT_Float3, { { TEXT("FromEye"), Nodes.FromEye } }));
		Slab->SubSurfaceType = MSS_None;
		Graph.Connect(Slab, MP_FrontMaterial);
		Graph.Connect(Graph.AddCode(TEXT("Umriss des Stuecks"), SLFxCode::BitMask, CMOT_Float1,
			{ { TEXT("Uv"), Nodes.Uv }, { TEXT("Random01"), Nodes.Extra }, { TEXT("Shape"), Shape }, { TEXT("LifeW"), Graph.Mask(Nodes.Life, TEXT("A")) } }), MP_OpacityMask);
	}
}

const TCHAR* FSLFxMaterials::GetName(ESLFxLook Look)
{
	static const TCHAR* const Names[] = { TEXT("M_FxSmoke"), TEXT("M_FxFire"), TEXT("M_FxSpark"), TEXT("M_FxDrop"), TEXT("M_FxBit") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(ESLFxLook::Count));
	return Names[static_cast<int32>(Look)];
}

bool FSLFxMaterials::IsFxMaterial(FName Name)
{
	for (int32 Look = 0; Look < static_cast<int32>(ESLFxLook::Count); ++Look)
	{
		if (Name == FName(GetName(static_cast<ESLFxLook>(Look))))
		{
			return true;
		}
	}
	return Name == FName(SplashName);
}

bool FSLFxMaterials::Build(UMaterial& Material, ESLFxLook Look, UMaterialParameterCollection& World, UTexture* Book)
{
	const bool bBit = Look == ESLFxLook::Bit;
	Material.MaterialDomain = MD_Surface;
	Material.BlendMode = bBit ? BLEND_Masked : BLEND_Translucent;
	Material.TwoSided = true;
	// Richtungen kommen fertig in der Welt aus SLFxCode, die Vierecke haben keine eigenen.
	Material.bTangentSpaceNormal = false;
	// Beleuchtet über das Lichtvolumen: Zwanzig Schichten Rauch kosten dann nicht zwanzigmal alle Lampen der Szene.
	Material.TranslucencyLightingMode = Look == ESLFxLook::Smoke ? TLM_VolumetricDirectional : TLM_VolumetricNonDirectional;
	// Schnelle Striche verschmiert die Kantenglättung sonst zu Schlieren.
	Material.bEnableResponsiveAA = Look == ESLFxLook::Spark || Look == ESLFxLook::Drop;

	FSLMaterialGraph Graph(Material);
	switch (Look)
	{
	case ESLFxLook::Smoke:
	case ESLFxLook::Fire:
		if (!ensureMsgf(Book != nullptr, TEXT("%s braucht seine Bildfolge"), GetName(Look)))
		{
			return false;
		}
		Look == ESLFxLook::Smoke ? BuildSmoke(Graph, World, *Book) : BuildFire(Graph, World, *Book);
		break;
	case ESLFxLook::Spark:
		BuildSpark(Graph, World);
		break;
	case ESLFxLook::Drop:
		BuildDrop(Graph, World);
		break;
	default:
		BuildBit(Graph, World);
		break;
	}
	const bool bComplete = Graph.Finish();
	Material.PostEditChange();
	return bComplete;
}

bool FSLFxMaterials::BuildSplash(UMaterial& Material, UMaterialParameterCollection& World, UTexture& RoofMap)
{
	Material.MaterialDomain = MD_Surface;
	Material.BlendMode = BLEND_Translucent;
	Material.TwoSided = true;
	Material.TranslucencyLightingMode = TLM_VolumetricNonDirectional;
	Material.bEnableResponsiveAA = true;

	FSLMaterialGraph Graph(Material);
	Graph.SetGroup(TEXT("Spritzer"));
	const FSLPin Uv = Graph.Add<UMaterialExpressionTextureCoordinate>();
	const FSLPin Move = Graph.AddCode(TEXT("Ort eines Spritzers"), SLFxCode::SplashMove, CMOT_Float4,
	{
		{ TEXT("LocalPos"), AddLocalPlace(Graph) }, { TEXT("Uv"), Uv }, { TEXT("Quad"), Graph.Add<UMaterialExpressionVertexColor>() },
		{ TEXT("Clock"), Graph.AddWorldParam(World, SLWorldParams::FxClockSec) }, { TEXT("PeriodSec"), Graph.Constant(static_cast<float>(USLRainSplashComponent::PeriodSec)) },
		{ TEXT("Eye"), Graph.AddVector(SLFallParams::Eye, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f)) }, { TEXT("Shown01"), Graph.AddScalar(SLFallParams::Shown01, 1.0f) },
		{ TEXT("BoxSize"), Graph.Constant(static_cast<float>(USLRainSplashComponent::FieldSizeCm)) },
		{ TEXT("RoofLay"), Graph.AddWorldParam(World, SLWorldParams::RoofMap) }, { TEXT("RoofMap"), Graph.AddTextureObject(SLMaterialParams::RoofTexture, RoofMap) }
	});
	Graph.Connect(Graph.Mask(Move, TEXT("RGB")), MP_WorldPositionOffset);
	const FSLPin Alpha = Graph.AddCode(TEXT("Form eines Spritzers"), SLFxCode::SplashShape, CMOT_Float1,
		{ { TEXT("Uv"), Uv }, { TEXT("Age01"), AddPerVertex(Graph, Graph.Mask(Move, TEXT("A"))) } });
	ConnectVeil(Graph, Graph.AddVector(SLFallParams::Tint, FLinearColor(0.62f, 0.66f, 0.7f)), FSLPin(), FSLPin(), Alpha);
	const bool bComplete = Graph.Finish();
	Material.PostEditChange();
	return bComplete;
}
