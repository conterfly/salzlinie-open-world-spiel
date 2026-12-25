#include "SLBuildingMaterials.h"

#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionDivide.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTransform.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInstanceConstant.h"
#include "SLLog.h"
#include "SLMaterialGraph.h"
#include "SLPartActor.h"
#include "SLPartShapeTable.h"

namespace
{
	/**
	 * Strahl vom Auge durch das Glas in einen gedachten Raum. Er trifft genau eine der fünf Flächen.
	 * Room: ganze Zahl = Variante, Rest = Reihenfolge, in der abends Lichter angehen.
	 */
	const TCHAR* const InteriorCode = TEXT(R"(
static const float3 WallColors[8] =
{
	float3(0.62, 0.55, 0.42), float3(0.40, 0.48, 0.52), float3(0.66, 0.62, 0.56), float3(0.50, 0.30, 0.24),
	float3(0.34, 0.42, 0.32), float3(0.70, 0.66, 0.50), float3(0.46, 0.44, 0.48), float3(0.58, 0.46, 0.36)
};
static const float3 FloorColors[4] = { float3(0.24, 0.15, 0.09), float3(0.32, 0.30, 0.28), float3(0.36, 0.24, 0.15), float3(0.20, 0.21, 0.24) };

int Variant = clamp((int)floor(Room), 0, 7);
float3 Dir = -normalize(ToCamera);
Dir.y = min(Dir.y, -0.001);
Dir.x = abs(Dir.x) < 0.0001 ? 0.0001 : Dir.x;
Dir.z = abs(Dir.z) < 0.0001 ? 0.0001 : Dir.z;
float3 Start = float3(Uv.x, 0.0, Uv.y);

float ToSide = ((Dir.x > 0.0 ? RoomSize.x : 0.0) - Start.x) / Dir.x;
float ToLevel = ((Dir.z > 0.0 ? RoomSize.z : 0.0) - Start.z) / Dir.z;
float ToBack = -RoomSize.y / Dir.y;
float3 Hit = Start + Dir * min(ToBack, min(ToSide, ToLevel));
float Depth01 = saturate(-Hit.y / RoomSize.y);

float3 Wall = WallColors[Variant];
float3 Color = Wall;
if (ToLevel < ToBack && ToLevel < ToSide)
{
	Color = Dir.z > 0.0 ? float3(0.75, 0.73, 0.69) : FloorColors[Variant % 4];
}
else if (ToBack < ToSide)
{
	// Rueckwand mit Tuer, Schrank oder Bild
	float2 Back = Hit.xz;
	float Center = lerp(0.8, RoomSize.x - 0.8, frac(Variant * 0.37));
	float2 Half = Variant % 3 == 0 ? float2(0.45, 1.05) : Variant % 3 == 1 ? float2(0.7, 0.9) : float2(0.5, 0.35);
	float Middle = Variant % 3 == 2 ? 1.6 : Half.y;
	bool InObject = abs(Back.x - Center) < Half.x && abs(Back.y - Middle) < Half.y;
	Color = InObject ? Wall * 0.45 + float3(0.04, 0.03, 0.02) : Wall;
}
Color *= lerp(1.0, 0.35, Depth01);

// Vorhaenge dicht hinter dem Glas, bei jeder zweiten Variante
if (Variant % 2 == 1)
{
	float Curtain = Start.x + Dir.x * (0.15 / -Dir.y);
	float FromSide = min(Curtain, RoomSize.x - Curtain);
	float Fold = 0.8 + 0.2 * sin(Curtain * 60.0);
	Color = FromSide < 0.85 ? lerp(Wall, float3(0.8, 0.78, 0.72), 0.6) * Fold : Color;
}
return float4(Color, frac(Room) < LitShare01 ? 1.0 : 0.0);
)");

	UMaterialExpressionPerInstanceCustomData* AddPartData(FSLMaterialGraph& Graph, ESLPartData Data, int32 X, int32 Y)
	{
		// Die Engine exportiert StaticClass() dieses Knotens nicht, deshalb der Weg über den Namen.
		UClass* const Class = FindObject<UClass>(nullptr, TEXT("/Script/Engine.MaterialExpressionPerInstanceCustomData"));
		auto* const Node = static_cast<UMaterialExpressionPerInstanceCustomData*>(Graph.Add(Class, X, Y));
		if (Node != nullptr)
		{
			// [PRÜFEN] Im Pixel-Shader nur bei Nanite erlaubt. Alle Teile sind Nanite.
			Node->DataIndex = static_cast<uint32>(Data);
			Node->ConstDefaultValue = 0.0f;
		}
		return Node;
	}

	UMaterialExpressionScalarParameter* AddScalar(FSLMaterialGraph& Graph, const TCHAR* Name, float Value, int32 X, int32 Y)
	{
		auto* const Node = Graph.Add<UMaterialExpressionScalarParameter>(X, Y);
		if (Node != nullptr)
		{
			Node->ParameterName = Name;
			Node->DefaultValue = Value;
		}
		return Node;
	}

	UMaterialExpressionVectorParameter* AddVector(FSLMaterialGraph& Graph, const TCHAR* Name, const FLinearColor& Value, int32 X, int32 Y)
	{
		auto* const Node = Graph.Add<UMaterialExpressionVectorParameter>(X, Y);
		if (Node != nullptr)
		{
			Node->ParameterName = Name;
			Node->DefaultValue = Value;
		}
		return Node;
	}

	template <typename NodeType>
	NodeType* AddMath(FSLMaterialGraph& Graph, UMaterialExpression* A, UMaterialExpression* B, int32 X, int32 Y)
	{
		NodeType* const Node = Graph.Add<NodeType>(X, Y);
		if (Node != nullptr)
		{
			Node->A.Connect(0, A);
			Node->B.Connect(0, B);
		}
		return Node;
	}

	UMaterialExpression* AddMask(FSLMaterialGraph& Graph, UMaterialExpression* Input, const TCHAR* Channels, int32 X, int32 Y)
	{
		auto* const Node = Graph.Add<UMaterialExpressionComponentMask>(X, Y);
		if (Node != nullptr)
		{
			const FString Wanted = Channels;
			Node->R = Wanted.Contains(TEXT("R"));
			Node->G = Wanted.Contains(TEXT("G"));
			Node->B = Wanted.Contains(TEXT("B"));
			Node->A = Wanted.Contains(TEXT("A"));
			Node->Input.Connect(0, Input);
		}
		return Node;
	}

	/** Ohne diese Schalter fehlen die Varianten im gepackten Spiel. */
	bool Finish(UMaterial& Material, const FSLMaterialGraph& Graph)
	{
		if (!Graph.IsComplete())
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s: Material-Knoten nicht anlegbar oder nicht verbindbar"), *Material.GetName());
			return false;
		}
		Material.bUsedWithInstancedStaticMeshes = true;
		Material.bUsedWithNanite = true;
		Material.PostEditChange();
		return true;
	}
}

bool FSLBuildingMaterials::BuildFacade(UMaterial& Material)
{
	const FSLFacadeMaterialRow Default;
	FSLMaterialGraph Graph(Material);

	auto* const MeshUv = Graph.Add<UMaterialExpressionTextureCoordinate>(-1900, 0);
	auto* const Offset = AddMath<UMaterialExpressionAppendVector>(Graph,
		AddPartData(Graph, ESLPartData::UvOffsetU, -2150, 150), AddPartData(Graph, ESLPartData::UvOffsetV, -2150, 300), -1900, 150);
	auto* const PositionM = AddMath<UMaterialExpressionAdd>(Graph, MeshUv, Offset, -1650, 0);
	auto* const Uv = AddMath<UMaterialExpressionDivide>(Graph, PositionM, AddScalar(Graph, TEXT("TextureSizeM"), Default.TextureSizeM, -1900, 350), -1450, 0);

	UMaterialExpression* const Color = Graph.AddTexture(TEXT("BaseColor"), FSLMaterialGraph::White, Uv, -1200, 0);
	UMaterialExpression* const Normal = Graph.AddTexture(TEXT("Normal"), FSLMaterialGraph::FlatNormal, Uv, -1200, 600);
	UMaterialExpression* const Orm = Graph.AddTexture(TEXT("ORM"), FSLMaterialGraph::White, Uv, -1200, 900);

	auto* const Tint = AddMath<UMaterialExpressionLinearInterpolate>(Graph,
		AddVector(Graph, TEXT("Color"), Default.Color, -1200, 250), AddVector(Graph, TEXT("SecondColor"), Default.SecondColor, -1200, 420), -850, 250);
	if (Tint != nullptr)
	{
		Tint->Alpha.Connect(0, AddPartData(Graph, ESLPartData::ColorMix, -1000, 480));
	}

	Graph.Connect(AddMath<UMaterialExpressionMultiply>(Graph, Color, Tint, -500, 0), MP_BaseColor);
	Graph.Connect(Normal, MP_Normal);
	// ORM: Rot = Verdeckung, Grün = Rauheit, Blau = Metall
	Graph.Connect(AddMask(Graph, Orm, TEXT("R"), -850, 900), MP_AmbientOcclusion);
	Graph.Connect(AddMath<UMaterialExpressionMultiply>(Graph, AddMask(Graph, Orm, TEXT("G"), -850, 1000),
		AddScalar(Graph, TEXT("RoughnessFactor"), Default.RoughnessFactor, -850, 1100), -500, 1000), MP_Roughness);
	Graph.Connect(AddMath<UMaterialExpressionMultiply>(Graph, AddMask(Graph, Orm, TEXT("B"), -850, 1200),
		AddScalar(Graph, TEXT("MetallicFactor"), Default.MetallicFactor, -850, 1300), -500, 1200), MP_Metallic);
	return Finish(Material, Graph);
}

bool FSLBuildingMaterials::BuildWindow(UMaterial& Material)
{
	// Breite einer Achse, übliche Zimmertiefe, Geschosshöhe ohne Decke, in m
	const FLinearColor DefaultRoomSize(3.0f, 4.0f, 2.9f);
	constexpr float GlassRoughness = 0.08f;

	FSLMaterialGraph Graph(Material);
	auto* const ToCamera = Graph.Add<UMaterialExpressionTransform>(-1200, 200);
	auto* const Interior = Graph.Add<UMaterialExpressionCustom>(-800, 0);
	if (!Graph.IsComplete())
	{
		return Finish(Material, Graph);
	}

	// [PRÜFEN] Instance liefert die Achsen des einzelnen Bauteils: X rechts, Y nach außen, Z oben.
	ToCamera->TransformSourceType = TRANSFORMSOURCE_World;
	ToCamera->TransformType = TRANSFORM_Instance;
	ToCamera->Input.Connect(0, Graph.Add<UMaterialExpressionCameraVectorWS>(-1450, 200));

	Interior->Description = TEXT("Zimmer hinter dem Glas");
	Interior->OutputType = CMOT_Float4;
	Interior->Code = InteriorCode;
	Interior->Inputs.Reset();
	const auto AddInput = [Interior](const TCHAR* Name, UMaterialExpression* Source)
	{
		FCustomInput& Input = Interior->Inputs.AddDefaulted_GetRef();
		Input.InputName = Name;
		Input.Input.Connect(0, Source);
	};
	AddInput(TEXT("Uv"), Graph.Add<UMaterialExpressionTextureCoordinate>(-1200, 0));
	AddInput(TEXT("ToCamera"), ToCamera);
	AddInput(TEXT("Room"), AddPartData(Graph, ESLPartData::RoomSeed, -1200, 350));
	AddInput(TEXT("RoomSize"), AddVector(Graph, TEXT("RoomSizeM"), DefaultRoomSize, -1200, 450));
	AddInput(TEXT("LitShare01"), AddScalar(Graph, TEXT("LitShare01"), 0.4f, -1200, 650));

	UMaterialExpression* const Color = AddMask(Graph, Interior, TEXT("RGB"), -500, 0);
	UMaterialExpression* const Lit = AddMask(Graph, Interior, TEXT("A"), -500, 200);
	auto* const Light = AddMath<UMaterialExpressionMultiply>(Graph, Lit, AddScalar(Graph, TEXT("LitBrightness"), 0.0f, -500, 350), -300, 200);
	Graph.Connect(AddMath<UMaterialExpressionMultiply>(Graph, Color, AddScalar(Graph, TEXT("DayBrightness01"), 0.35f, -500, 500), -300, 0), MP_BaseColor);
	Graph.Connect(AddMath<UMaterialExpressionMultiply>(Graph, Color, Light, -100, 200), MP_EmissiveColor);
	Graph.Connect(AddScalar(Graph, TEXT("RoughnessFactor"), GlassRoughness, -300, 600), MP_Roughness);
	return Finish(Material, Graph);
}

void FSLBuildingMaterials::FillInstance(UMaterialInstanceConstant& Instance, UMaterial& Parent, const FSLFacadeMaterialRow& Row)
{
	Instance.SetParentEditorOnly(&Parent);
	Instance.SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Color")), Row.Color);
	Instance.SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("SecondColor")), Row.SecondColor);
	Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("RoughnessFactor")), Row.RoughnessFactor);
	Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("MetallicFactor")), Row.MetallicFactor);
	Instance.SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("TextureSizeM")), Row.TextureSizeM);
	Instance.PostEditChange();
}
