#include "SLMaterialFunctions.h"

#include "Materials/MaterialExpressionDesaturation.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "Materials/MaterialExpressionSaturate.h"
#include "Materials/MaterialExpressionSubtract.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionTransform.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialFunction.h"
#include "Materials/MaterialParameterCollection.h"
#include "SLMaterialCode.h"
#include "SLMaterialGraph.h"
#include "SLMaterialParams.h"
#include "SLWind.h"

namespace
{
	/** Dunkler darf keine Grundfarbe werden, sonst rechnet Lumen falsch. */
	constexpr float MinColor = 0.02f;

	/** Größerer Wert aus „Welt mal Anteil der Instanz“ und „Objekt“. */
	FSLPin AddState(FSLMaterialGraph& Graph, UMaterialParameterCollection& World, const TCHAR* WorldName, const TCHAR* ShareName, ESLSurfaceState State)
	{
		return Graph.Max(Graph.Product(Graph.AddWorldParam(World, WorldName), Graph.AddScalar(ShareName, 1.0f)), Graph.AddObjectState(State));
	}

	FSLPin AddSaturate(FSLMaterialGraph& Graph, FSLPin Input)
	{
		auto* const Node = Graph.Add<UMaterialExpressionSaturate>();
		if (Node != nullptr)
		{
			Graph.Link(Node->Input, Input);
		}
		return Node;
	}

	FSLPin AddDifference(FSLMaterialGraph& Graph, FSLPin A, FSLPin B)
	{
		auto* const Node = Graph.Add<UMaterialExpressionSubtract>();
		if (Node != nullptr)
		{
			Graph.Link(Node->A, A);
			Graph.Link(Node->B, B);
		}
		return Node;
	}

	bool FinishFunction(UMaterialFunction& Function, FSLMaterialGraph& Graph, const TCHAR* Description)
	{
		Function.Description = Description;
		Function.bExposeToLibrary = true;
		const bool bComplete = Graph.Finish();
		Function.PostEditChange();
		return bComplete;
	}
}

void FSLMaterialFunctions::FillWorldParams(UMaterialParameterCollection& Collection)
{
	const auto AddScalar = [&Collection](const TCHAR* Name, float Value)
	{
		FCollectionScalarParameter& Parameter = Collection.ScalarParameters.AddDefaulted_GetRef();
		Parameter.ParameterName = Name;
		Parameter.DefaultValue = Value;
	};
	// Erst die Meldung vor und nach der Änderung legt den Speicher für die Grafikkarte an.
	Collection.PreEditChange(nullptr);
	AddScalar(SLWorldParams::Wetness, 0.0f);
	AddScalar(SLWorldParams::Dirt, 0.0f);
	AddScalar(SLWorldParams::Age, 0.0f);
	AddScalar(SLWorldParams::Drought, 0.0f);
	AddScalar(SLWorldParams::TimeOfDayHour, 12.0f);
	FCollectionVectorParameter& Wind = Collection.VectorParameters.AddDefaulted_GetRef();
	Wind.ParameterName = SLWorldParams::WindMs;
	// Schwacher Wind vom Meer, bis das Wetter (Modul 023) ihn vorgibt.
	const FVector DefaultWindMs(0.0, -2.0, 0.0);
	Wind.DefaultValue = FLinearColor(DefaultWindMs);
	AddScalar(SLWorldParams::WindTipCm, static_cast<float>(FSLWind::GetTipCm(DefaultWindMs.Size2D())));
	AddScalar(SLWorldParams::RainRings, 0.0f);
	AddScalar(SLWorldParams::FxClockSec, 0.0f);
	AddScalar(SLWorldParams::TireClear, 0.6f);
	// Ohne Spiel liegen die Karten weit weg: Im Editor steht alles Gras, und nichts steht unter Dach.
	for (const TCHAR* const Name : { SLWorldParams::GrassTracks, SLWorldParams::RoofMap, SLWorldParams::PuddleMap, SLWorldParams::TireMap, SLWorldParams::PrintMap })
	{
		FCollectionVectorParameter& Map = Collection.VectorParameters.AddDefaulted_GetRef();
		Map.ParameterName = Name;
		Map.DefaultValue = FLinearColor(1.0e9f, 1.0e9f, 0.0f, 4000.0f);
	}
	const auto AddZero = [&Collection](const TCHAR* Name)
	{
		FCollectionVectorParameter& Parameter = Collection.VectorParameters.AddDefaulted_GetRef();
		Parameter.ParameterName = Name;
		Parameter.DefaultValue = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
	};
	for (const TCHAR* const Name : SLWorldParams::Pushes)
	{
		AddZero(Name);
	}
	AddZero(SLWorldParams::Shake);
	AddZero(SLWorldParams::WetBySun);
	AddZero(SLWorldParams::FillBySun);
	Collection.PostEditChange();
}

bool FSLMaterialFunctions::BuildWetness(UMaterialFunction& Function, UMaterialParameterCollection& World, UTexture& RoofMap, UTexture& TireMap)
{
	FSLMaterialGraph Graph(Function);
	const FSLPin Color = Graph.AddInput(SLMaterialParams::BaseColor, FunctionInput_Vector3);
	const FSLPin Roughness = Graph.AddInput(SLFunctionPins::Roughness, FunctionInput_Scalar);
	const FSLPin Porosity = Graph.AddInput(SLMaterialParams::Porosity01, FunctionInput_Scalar);

	Graph.SetGroup(TEXT("2 Naesse"));
	const FSLPin Water = Graph.AddCode(TEXT("Regen, Daecher und Reifen"), SLMaterialCode::Wetness, CMOT_Float3,
	{
		{ TEXT("Position"), Graph.Add<UMaterialExpressionWorldPosition>() }, { TEXT("SurfaceNormal"), Graph.Add<UMaterialExpressionVertexNormalWS>() },
		{ TEXT("Wets"), Graph.AddWorldParam(World, SLWorldParams::WetBySun) }, { TEXT("Fills"), Graph.AddWorldParam(World, SLWorldParams::FillBySun) },
		{ TEXT("Share01"), Graph.AddScalar(SLMaterialParams::WetnessShare01, 1.0f) }, { TEXT("ObjectWet"), Graph.AddObjectState(ESLSurfaceState::Wetness) },
		{ TEXT("Roof"), Graph.AddWorldParam(World, SLWorldParams::RoofMap) }, { TEXT("RoofMap"), Graph.AddTextureObject(SLMaterialParams::RoofTexture, RoofMap) },
		{ TEXT("Tires"), Graph.AddWorldParam(World, SLWorldParams::TireMap) }, { TEXT("TireMap"), Graph.AddTextureObject(SLMaterialParams::TireTexture, TireMap) },
		{ TEXT("TireClear01"), Graph.AddWorldParam(World, SLWorldParams::TireClear) }
	});
	const FSLPin Wetness = Graph.Mask(Water, TEXT("R"));

	// Wasser füllt die Poren: Poröses wird dunkler, die Oberfläche glatt.
	const FSLPin Darkening = Graph.Product(Graph.Product(Wetness, Porosity), Graph.AddScalar(TEXT("WetDarkening01"), 0.3f));
	const FSLPin WetColor = Graph.Lerp(Color, Graph.Constant(0.0f), Darkening);
	const FSLPin WetRoughness = Graph.Lerp(Roughness, Graph.AddScalar(TEXT("WetRoughness"), 0.1f), Wetness);

	Graph.AddOutput(SLMaterialParams::BaseColor, Graph.Max(WetColor, Graph.Constant(MinColor)));
	Graph.AddOutput(SLFunctionPins::Roughness, WetRoughness);
	Graph.AddOutput(SLFunctionPins::Wetness, Wetness);
	Graph.AddOutput(SLFunctionPins::Open, Graph.Mask(Water, TEXT("G")));
	Graph.AddOutput(SLFunctionPins::Fill, Graph.Mask(Water, TEXT("B")));
	return FinishFunction(Function, Graph, TEXT("Nasse Oberflaeche: dunkler nach Porositaet, glatter nach Naesse, trocken unter Daechern"));
}

bool FSLMaterialFunctions::BuildPuddle(UMaterialFunction& Function, UMaterialParameterCollection& World, UTexture& PuddleMap, UTexture& RainRipple)
{
	FSLMaterialGraph Graph(Function);
	const FSLPin Color = Graph.AddInput(SLMaterialParams::BaseColor, FunctionInput_Vector3);
	const FSLPin Normal = Graph.AddInput(SLMaterialParams::Normal, FunctionInput_Vector3);
	const FSLPin Roughness = Graph.AddInput(SLFunctionPins::Roughness, FunctionInput_Scalar);
	const FSLPin Open = Graph.AddInput(SLFunctionPins::Open, FunctionInput_Scalar);
	const FSLPin LocalFill = Graph.AddInput(SLFunctionPins::Fill, FunctionInput_Scalar);

	Graph.SetGroup(TEXT("2 Naesse"));
	// Nur Böden bekommen Pfützen. Sonst läge auf jeder Bank eine, die zufällig über einer Senke steht.
	const FSLPin Fill = Graph.Product(LocalFill, Graph.AddScalar(SLMaterialParams::PuddleShare01, 0.0f));
	const FSLPin Water = Graph.AddCode(TEXT("Wasser in den Senken"), SLMaterialCode::Puddle, CMOT_Float4,
	{
		{ TEXT("Position"), Graph.Add<UMaterialExpressionWorldPosition>() }, { TEXT("SurfaceNormal"), Graph.Add<UMaterialExpressionVertexNormalWS>() },
		{ TEXT("Fill01"), Fill }, { TEXT("Open01"), Open }, { TEXT("Rings01"), Graph.AddWorldParam(World, SLWorldParams::RainRings) },
		{ TEXT("WindMs"), Graph.AddWorldParam(World, SLWorldParams::WindMs) }, { TEXT("TimeSec"), Graph.Add<UMaterialExpressionTime>() },
		{ TEXT("ViewCm"), Graph.Add<UMaterialExpressionPixelDepth>() },
		{ TEXT("Hollows"), Graph.AddWorldParam(World, SLWorldParams::PuddleMap) }, { TEXT("PuddleMap"), Graph.AddTextureObject(SLMaterialParams::PuddleTexture, PuddleMap) },
		{ TEXT("RingMap"), Graph.AddTextureObject(SLMaterialParams::RainRipple, RainRipple) }
	});
	const FSLPin Share = Graph.Mask(Water, TEXT("B"));

	// Durch das Wasser kommt weniger Licht vom Grund zurück.
	const FSLPin Darkening = Graph.Product(Share, Graph.AddScalar(TEXT("PuddleDarkening01"), 0.25f));
	// Der Boden liegt eben, deshalb passen die Achsen der Textur und der Welt bis auf eine Drehung zusammen.
	const FSLPin Flat = Graph.Append(Graph.Mask(Water, TEXT("RG")), Graph.Constant(1.0f));
	Graph.AddOutput(SLMaterialParams::BaseColor, Graph.Max(Graph.Lerp(Color, Graph.Constant(0.0f), Darkening), Graph.Constant(MinColor)));
	Graph.AddOutput(SLMaterialParams::Normal, Graph.Lerp(Normal, Flat, Share));
	Graph.AddOutput(SLFunctionPins::Roughness, Graph.Lerp(Roughness, Graph.Mask(Water, TEXT("A")), Share));
	return FinishFunction(Function, Graph, TEXT("Pfuetzen in den Senken, mit Tropfenringen und Wind"));
}

bool FSLMaterialFunctions::BuildPrints(UMaterialFunction& Function, UMaterialParameterCollection& World, UTexture& PrintMap)
{
	FSLMaterialGraph Graph(Function);
	const FSLPin Color = Graph.AddInput(SLMaterialParams::BaseColor, FunctionInput_Vector3);
	const FSLPin Normal = Graph.AddInput(SLMaterialParams::Normal, FunctionInput_Vector3);
	const FSLPin Roughness = Graph.AddInput(SLFunctionPins::Roughness, FunctionInput_Scalar);

	Graph.SetGroup(TEXT("3 Schmutz und Alter"));
	// XY = Neigung in Weltachsen, Z = Tiefe von 0 bis 1, W = Fleck: über 0 Matsch, unter 0 Gummi.
	const FSLPin Print = Graph.AddCode(TEXT("Abdruecke"), SLMaterialCode::Prints, CMOT_Float4,
	{
		{ TEXT("Position"), Graph.Add<UMaterialExpressionWorldPosition>() }, { TEXT("SurfaceNormal"), Graph.Add<UMaterialExpressionVertexNormalWS>() },
		{ TEXT("Prints"), Graph.AddWorldParam(World, SLWorldParams::PrintMap) }, { TEXT("PrintMap"), Graph.AddTextureObject(SLMaterialParams::PrintTexture, PrintMap) },
		{ TEXT("Share01"), Graph.AddScalar(SLMaterialParams::PrintShare01, 0.0f) }
	});
	const FSLPin Stain = Graph.Mask(Print, TEXT("A"));
	const FSLPin Mud = Graph.Product(AddSaturate(Graph, Stain), Graph.AddScalar(TEXT("MudCover01"), 0.9f));
	const FSLPin Rubber = Graph.Product(AddSaturate(Graph, Graph.Product(Stain, Graph.Constant(-1.0f))), Graph.AddScalar(TEXT("RubberCover01"), 0.8f));

	// In der Tiefe ist der Boden dunkler, weil er feuchter ist und weniger Himmel sieht.
	const FSLPin Pressed = Graph.Lerp(Color, Graph.Constant(MinColor), Graph.Product(Graph.Mask(Print, TEXT("B")), Graph.AddScalar(TEXT("PrintDarkening01"), 0.45f)));
	const FSLPin Marked = Graph.Lerp(Pressed, Graph.Constant(MinColor), Rubber);
	Graph.AddOutput(SLMaterialParams::BaseColor, Graph.Lerp(Marked, Graph.AddVector(TEXT("MudColor"), FLinearColor(0.115f, 0.08f, 0.05f)), Mud));

	auto* const ToTangent = Graph.Add<UMaterialExpressionTransform>();
	if (ToTangent != nullptr)
	{
		ToTangent->TransformSourceType = TRANSFORMSOURCE_World;
		ToTangent->TransformType = TRANSFORM_Tangent;
		Graph.Link(ToTangent->Input, Graph.Append(Graph.Mask(Print, TEXT("RG")), Graph.Constant(0.0f)));
	}
	Graph.AddOutput(SLMaterialParams::Normal, Graph.Sum(Normal, ToTangent));
	Graph.AddOutput(SLFunctionPins::Roughness, Graph.Lerp(Roughness, Graph.Constant(0.9f), Mud));
	return FinishFunction(Function, Graph, TEXT("Fussabdruecke, Reifenprofil, Matsch und Gummi rund um die Kamera"));
}

bool FSLMaterialFunctions::BuildDirt(UMaterialFunction& Function, UMaterialParameterCollection& World, UTexture& DirtMask)
{
	FSLMaterialGraph Graph(Function);
	const FSLPin Color = Graph.AddInput(SLMaterialParams::BaseColor, FunctionInput_Vector3);
	const FSLPin Roughness = Graph.AddInput(SLFunctionPins::Roughness, FunctionInput_Scalar);
	const FSLPin UvM = Graph.AddInput(SLFunctionPins::UvM, FunctionInput_Vector2);

	Graph.SetGroup(TEXT("3 Schmutz und Alter"));
	// Alter: Sonne bleicht die Farbe aus und macht glatte Flächen stumpf.
	const FSLPin Age = AddState(Graph, World, SLWorldParams::Age, SLMaterialParams::AgeShare01, ESLSurfaceState::Age);
	auto* const Faded = Graph.Add<UMaterialExpressionDesaturation>();
	if (Faded != nullptr)
	{
		Graph.Link(Faded->Input, Color);
		Graph.Link(Faded->Fraction, Graph.Product(Age, Graph.AddScalar(TEXT("AgeFade01"), 0.5f)));
	}
	const FSLPin AgedRoughness = Graph.Lerp(Roughness, Graph.Constant(1.0f), Graph.Product(Age, Graph.AddScalar(TEXT("AgeDulling01"), 0.3f)));

	// Schmutz: Bei 0,5 sind die Vertiefungen der Maske voll, bei 1 ist alles bedeckt.
	const FSLPin Dirt = AddState(Graph, World, SLWorldParams::Dirt, SLMaterialParams::DirtShare01, ESLSurfaceState::Dirt);
	const FSLPin Mask = Graph.AddTexture(TEXT("DirtMask"), DirtMask, Graph.Quotient(UvM, Graph.AddScalar(TEXT("DirtSizeM"), 3.0f)));
	const FSLPin MaskRed(Mask.Node, 1);
	const FSLPin Cover = Graph.Product(AddSaturate(Graph, AddDifference(Graph, Graph.Product(Dirt, Graph.Constant(2.0f)), MaskRed)), Graph.AddScalar(TEXT("DirtCover01"), 0.8f));

	Graph.AddOutput(SLMaterialParams::BaseColor, Graph.Lerp(Faded, Graph.AddVector(TEXT("DirtColor"), FLinearColor(0.26f, 0.235f, 0.185f)), Cover));
	Graph.AddOutput(SLFunctionPins::Roughness, Graph.Lerp(AgedRoughness, Graph.AddScalar(TEXT("DirtRoughness"), 0.95f), Cover));
	Graph.AddOutput(SLFunctionPins::Dirt, Cover);
	return FinishFunction(Function, Graph, TEXT("Ausgebleichte und verschmutzte Oberflaeche"));
}

bool FSLMaterialFunctions::BuildTriplanar(UMaterialFunction& Function)
{
	FSLMaterialGraph Graph(Function);
	struct FMap
	{
		const TCHAR* Name;
		EMaterialSamplerType Sampler;
		FSLPin Texture = {};
		FSLPin Samples[3] = {};
	};
	FMap Maps[] = { { SLMaterialParams::BaseColor, SAMPLERTYPE_Color }, { SLMaterialParams::Normal, SAMPLERTYPE_Normal }, { SLMaterialParams::Orm, SAMPLERTYPE_Masks } };
	for (FMap& Map : Maps)
	{
		Map.Texture = Graph.AddInput(Map.Name, FunctionInput_Texture2D);
	}
	const FSLPin SizeM = Graph.AddInput(SLMaterialParams::TextureSizeM, FunctionInput_Scalar);

	constexpr float CmPerM = 100.0f;
	const FSLPin SurfaceNormal = Graph.Add<UMaterialExpressionVertexNormalWS>();
	const FSLPin Position = Graph.Quotient(Graph.Add<UMaterialExpressionWorldPosition>(), Graph.Product(SizeM, Graph.Constant(CmPerM)));
	const FSLPin Weights = Graph.AddCode(TEXT("Anteile der drei Seiten"), SLMaterialCode::TriplanarWeights, CMOT_Float3, { { TEXT("SurfaceNormal"), SurfaceNormal } });

	// Blick entlang X, Y und Z
	const TCHAR* const Planes[] = { TEXT("GB"), TEXT("RB"), TEXT("RG") };
	const TCHAR* const Axes[] = { TEXT("R"), TEXT("G"), TEXT("B") };
	FSLPin Shares[3];
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		const FSLPin Uv = Graph.Mask(Position, Planes[Axis]);
		Shares[Axis] = Graph.Mask(Weights, Axes[Axis]);
		for (FMap& Map : Maps)
		{
			auto* const Sample = Graph.Add<UMaterialExpressionTextureSample>();
			if (Sample != nullptr)
			{
				Sample->SamplerType = Map.Sampler;
				Sample->SamplerSource = SSM_Wrap_WorldGroupSettings;
				Graph.Link(Sample->TextureObject, Map.Texture);
				Graph.Link(Sample->Coordinates, Uv);
			}
			Map.Samples[Axis] = Sample;
		}
	}
	const auto AddMix = [&Graph, &Shares](const FMap& Map)
	{
		return Graph.Sum(Graph.Sum(Graph.Product(Map.Samples[0], Shares[0]), Graph.Product(Map.Samples[1], Shares[1])), Graph.Product(Map.Samples[2], Shares[2]));
	};
	const FSLPin Normal = Graph.AddCode(TEXT("Normalen der drei Seiten"), SLMaterialCode::TriplanarNormal, CMOT_Float3,
	{
		{ TEXT("SurfaceNormal"), SurfaceNormal }, { TEXT("Weights"), Weights },
		{ TEXT("AlongX"), Maps[1].Samples[0] }, { TEXT("AlongY"), Maps[1].Samples[1] }, { TEXT("AlongZ"), Maps[1].Samples[2] }
	});

	Graph.AddOutput(SLMaterialParams::BaseColor, AddMix(Maps[0]));
	Graph.AddOutput(SLMaterialParams::Normal, Normal);
	Graph.AddOutput(SLMaterialParams::Orm, AddMix(Maps[2]));
	return FinishFunction(Function, Graph, TEXT("Texturen von drei Seiten statt ueber die UV, fuer Felsen und Mauern ohne UV"));
}
