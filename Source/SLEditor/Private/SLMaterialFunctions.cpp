#include "SLMaterialFunctions.h"

#include "Materials/MaterialExpressionDesaturation.h"
#include "Materials/MaterialExpressionSaturate.h"
#include "Materials/MaterialExpressionSubtract.h"
#include "Materials/MaterialExpressionTextureSample.h"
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
	// Ohne Spiel liegt das Quadrat weit weg, im Editor steht deshalb alles Gras.
	FCollectionVectorParameter& Tracks = Collection.VectorParameters.AddDefaulted_GetRef();
	Tracks.ParameterName = SLWorldParams::GrassTracks;
	Tracks.DefaultValue = FLinearColor(1.0e9f, 1.0e9f, 0.0f, 4000.0f);
	Collection.PostEditChange();
}

bool FSLMaterialFunctions::BuildWetness(UMaterialFunction& Function, UMaterialParameterCollection& World)
{
	FSLMaterialGraph Graph(Function);
	const FSLPin Color = Graph.AddInput(SLMaterialParams::BaseColor, FunctionInput_Vector3);
	const FSLPin Roughness = Graph.AddInput(SLFunctionPins::Roughness, FunctionInput_Scalar);
	const FSLPin Porosity = Graph.AddInput(SLMaterialParams::Porosity01, FunctionInput_Scalar);

	Graph.SetGroup(TEXT("2 Naesse"));
	const FSLPin Wetness = AddState(Graph, World, SLWorldParams::Wetness, SLMaterialParams::WetnessShare01, ESLSurfaceState::Wetness);

	// Wasser füllt die Poren: Poröses wird dunkler, die Oberfläche glatt.
	const FSLPin Darkening = Graph.Product(Graph.Product(Wetness, Porosity), Graph.AddScalar(TEXT("WetDarkening01"), 0.3f));
	const FSLPin WetColor = Graph.Lerp(Color, Graph.Constant(0.0f), Darkening);
	const FSLPin WetRoughness = Graph.Lerp(Roughness, Graph.AddScalar(TEXT("WetRoughness"), 0.1f), Wetness);

	Graph.AddOutput(SLMaterialParams::BaseColor, Graph.Max(WetColor, Graph.Constant(MinColor)));
	Graph.AddOutput(SLFunctionPins::Roughness, WetRoughness);
	Graph.AddOutput(SLFunctionPins::Wetness, Wetness);
	return FinishFunction(Function, Graph, TEXT("Nasse Oberflaeche: dunkler nach Porositaet, glatter nach Naesse"));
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
