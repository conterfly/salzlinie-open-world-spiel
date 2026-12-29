#include "SLMaterialGraph.h"

#include "Engine/Texture.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionCollectionParameter.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionDepthFade.h"
#include "Materials/MaterialExpressionDivide.h"
#include "Materials/MaterialExpressionFunctionOutput.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMaterialFunctionCall.h"
#include "Materials/MaterialExpressionMax.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionStaticSwitchParameter.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialFunction.h"
#include "Materials/MaterialParameterCollection.h"
#include "SLLog.h"

namespace
{
	/** Spalte des Knotens, von links gezählt: eins weiter rechts als sein am weitesten rechts stehender Eingang. */
	int32 GetColumn(UMaterialExpression& Node, TMap<UMaterialExpression*, int32>& Columns)
	{
		if (const int32* const Known = Columns.Find(&Node))
		{
			return *Known;
		}
		int32 Column = 0;
		for (FExpressionInputIterator It{ &Node }; It; ++It)
		{
			if (It->Expression != nullptr)
			{
				Column = FMath::Max(Column, GetColumn(*It->Expression, Columns) + 1);
			}
		}
		Columns.Add(&Node, Column);
		return Column;
	}
}

UMaterialExpression* FSLMaterialGraph::Add(UClass* NodeClass)
{
	UMaterialExpression* Node = nullptr;
	if (NodeClass != nullptr)
	{
		Node = Material != nullptr
			? UMaterialEditingLibrary::CreateMaterialExpression(Material, NodeClass)
			: UMaterialEditingLibrary::CreateMaterialExpressionInFunction(Function, NodeClass);
	}
	if (Node == nullptr)
	{
		Fail(FString::Printf(TEXT("Knoten %s nicht anlegbar"), *GetNameSafe(NodeClass)));
		return nullptr;
	}
	Nodes.Add(Node);
	return Node;
}

template <typename NodeType>
void FSLMaterialGraph::SetUpParameter(NodeType& Node, const FString& Name)
{
	Node.ParameterName = FName(*Name);
	Node.Group = Group;
	Node.SortPriority = ParameterCount++;
}

template <typename NodeType>
FSLPin FSLMaterialGraph::AddMath(FSLPin A, FSLPin B)
{
	NodeType* const Node = Add<NodeType>();
	if (Node != nullptr)
	{
		Link(Node->A, A);
		Link(Node->B, B);
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddScalar(const FString& Name, float Value)
{
	auto* const Node = Add<UMaterialExpressionScalarParameter>();
	if (Node != nullptr)
	{
		SetUpParameter(*Node, Name);
		Node->DefaultValue = Value;
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddVector(const FString& Name, const FLinearColor& Value)
{
	auto* const Node = Add<UMaterialExpressionVectorParameter>();
	if (Node != nullptr)
	{
		SetUpParameter(*Node, Name);
		Node->DefaultValue = Value;
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddTexture(const FString& Name, UTexture& DefaultTexture, FSLPin Uv)
{
	auto* const Node = Add<UMaterialExpressionTextureSampleParameter2D>();
	if (Node != nullptr)
	{
		SetUpParameter(*Node, Name);
		Node->Texture = &DefaultTexture;
		Node->AutoSetSampleType();
		Node->SamplerSource = SSM_Wrap_WorldGroupSettings;
		Link(Node->Coordinates, Uv);
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddTextureObject(const FString& Name, UTexture& DefaultTexture)
{
	auto* const Node = Add<UMaterialExpressionTextureObjectParameter>();
	if (Node != nullptr)
	{
		SetUpParameter(*Node, Name);
		Node->Texture = &DefaultTexture;
		Node->AutoSetSampleType();
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddSwitch(const FString& Name, FSLPin WhenOn, FSLPin WhenOff)
{
	auto* const Node = Add<UMaterialExpressionStaticSwitchParameter>();
	if (Node != nullptr)
	{
		SetUpParameter(*Node, Name);
		Node->DefaultValue = false;
		Link(Node->A, WhenOn);
		Link(Node->B, WhenOff);
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddWorldParam(UMaterialParameterCollection& Collection, const TCHAR* Name)
{
	auto* const Node = Add<UMaterialExpressionCollectionParameter>();
	if (Node != nullptr)
	{
		Node->Collection = &Collection;
		Node->ParameterName = Name;
		Node->ParameterId = Collection.GetParameterId(Name);
		if (!Node->ParameterId.IsValid())
		{
			Fail(FString::Printf(TEXT("%s fehlt in %s"), Name, *Collection.GetName()));
		}
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddObjectState(ESLSurfaceState State)
{
	const TCHAR* const Names[] = { TEXT("ObjectWetness"), TEXT("ObjectDirt"), TEXT("ObjectAge") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(ESLSurfaceState::Count));
	return AddObjectScalar(Names[static_cast<int32>(State)], static_cast<int32>(State));
}

FSLPin FSLMaterialGraph::AddObjectScalar(const TCHAR* Name, int32 DataIndex)
{
	const FSLPin Pin = AddScalar(Name, 0.0f);
	if (auto* const Node = Cast<UMaterialExpressionScalarParameter>(Pin.Node))
	{
		Node->bUseCustomPrimitiveData = true;
		Node->PrimitiveDataIndex = static_cast<uint8>(DataIndex);
	}
	return Pin;
}

FSLPin FSLMaterialGraph::AddObjectVector(const TCHAR* Name, int32 DataIndex)
{
	const FSLPin Pin = AddVector(Name, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	if (auto* const Node = Cast<UMaterialExpressionVectorParameter>(Pin.Node))
	{
		Node->bUseCustomPrimitiveData = true;
		Node->PrimitiveDataIndex = static_cast<uint8>(DataIndex);
	}
	return Pin;
}

FSLPin FSLMaterialGraph::AddInstanceValue(int32 DataIndex)
{
	// Die Engine exportiert StaticClass() dieses Knotens nicht, deshalb der Weg über den Namen.
	UClass* const Class = FindObject<UClass>(nullptr, TEXT("/Script/Engine.MaterialExpressionPerInstanceCustomData"));
	auto* const Node = static_cast<UMaterialExpressionPerInstanceCustomData*>(Add(Class));
	if (Node != nullptr)
	{
		// [PRÜFEN] Im Pixel-Shader nur bei Nanite erlaubt. Alle Bauteile sind Nanite.
		Node->DataIndex = static_cast<uint32>(DataIndex);
		Node->ConstDefaultValue = 0.0f;
	}
	return Node;
}

FSLPin FSLMaterialGraph::Constant(float Value)
{
	auto* const Node = Add<UMaterialExpressionConstant>();
	if (Node != nullptr)
	{
		Node->R = Value;
	}
	return Node;
}

FSLPin FSLMaterialGraph::Sum(FSLPin A, FSLPin B)
{
	return AddMath<UMaterialExpressionAdd>(A, B);
}

FSLPin FSLMaterialGraph::Product(FSLPin A, FSLPin B)
{
	return AddMath<UMaterialExpressionMultiply>(A, B);
}

FSLPin FSLMaterialGraph::Quotient(FSLPin A, FSLPin B)
{
	return AddMath<UMaterialExpressionDivide>(A, B);
}

FSLPin FSLMaterialGraph::Max(FSLPin A, FSLPin B)
{
	return AddMath<UMaterialExpressionMax>(A, B);
}

FSLPin FSLMaterialGraph::Append(FSLPin A, FSLPin B)
{
	return AddMath<UMaterialExpressionAppendVector>(A, B);
}

FSLPin FSLMaterialGraph::Lerp(FSLPin A, FSLPin B, FSLPin Alpha)
{
	const FSLPin Pin = AddMath<UMaterialExpressionLinearInterpolate>(A, B);
	if (auto* const Node = Cast<UMaterialExpressionLinearInterpolate>(Pin.Node))
	{
		Link(Node->Alpha, Alpha);
	}
	return Pin;
}

FSLPin FSLMaterialGraph::Mask(FSLPin Input, const TCHAR* Channels)
{
	auto* const Node = Add<UMaterialExpressionComponentMask>();
	if (Node != nullptr)
	{
		const FString Wanted = Channels;
		Node->R = Wanted.Contains(TEXT("R"));
		Node->G = Wanted.Contains(TEXT("G"));
		Node->B = Wanted.Contains(TEXT("B"));
		Node->A = Wanted.Contains(TEXT("A"));
		Link(Node->Input, Input);
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddCode(const TCHAR* Description, const TCHAR* Code, ECustomMaterialOutputType Type, TConstArrayView<FSLNamedPin> Inputs)
{
	auto* const Node = Add<UMaterialExpressionCustom>();
	if (Node != nullptr)
	{
		Node->Description = Description;
		Node->Code = Code;
		Node->OutputType = Type;
		Node->Inputs.Reset();
		for (const FSLNamedPin& Named : Inputs)
		{
			FCustomInput& Input = Node->Inputs.AddDefaulted_GetRef();
			Input.InputName = Named.Name;
			Link(Input.Input, Named.Pin);
		}
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddSoftEdge(FSLPin Opacity, FSLPin DistanceCm)
{
	// Die Engine exportiert StaticClass() dieses Knotens nicht, deshalb der Weg über den Namen.
	UClass* const Class = FindObject<UClass>(nullptr, TEXT("/Script/Engine.MaterialExpressionDepthFade"));
	auto* const Node = static_cast<UMaterialExpressionDepthFade*>(Add(Class));
	if (Node != nullptr)
	{
		Link(Node->InOpacity, Opacity);
		Link(Node->FadeDistance, DistanceCm);
	}
	return Node;
}

FSLPin FSLMaterialGraph::AddInput(const TCHAR* Name, EFunctionInputType Type)
{
	auto* const Node = Add<UMaterialExpressionFunctionInput>();
	if (Node != nullptr)
	{
		Node->InputName = Name;
		Node->InputType = Type;
		Node->SortPriority = PinCount++;
	}
	return Node;
}

void FSLMaterialGraph::AddOutput(const TCHAR* Name, FSLPin Pin)
{
	auto* const Node = Add<UMaterialExpressionFunctionOutput>();
	if (Node != nullptr)
	{
		Node->OutputName = Name;
		Node->SortPriority = PinCount++;
		Link(Node->A, Pin);
	}
}

UMaterialExpressionMaterialFunctionCall* FSLMaterialGraph::AddCall(UMaterialFunction& Called, TConstArrayView<FSLNamedPin> Inputs)
{
	auto* const Node = Add<UMaterialExpressionMaterialFunctionCall>();
	if (Node == nullptr || !Node->SetMaterialFunction(&Called))
	{
		Fail(FString::Printf(TEXT("%s nicht aufrufbar"), *Called.GetName()));
		return Node;
	}
	for (const FSLNamedPin& Named : Inputs)
	{
		FFunctionExpressionInput* const Input = Node->FunctionInputs.FindByPredicate([&Named](const FFunctionExpressionInput& Candidate)
		{
			return Candidate.ExpressionInput != nullptr && Candidate.ExpressionInput->InputName == Named.Name;
		});
		if (Input != nullptr)
		{
			Link(Input->Input, Named.Pin);
		}
		else
		{
			Fail(FString::Printf(TEXT("%s hat keinen Eingang %s"), *Called.GetName(), Named.Name));
		}
	}
	return Node;
}

FSLPin FSLMaterialGraph::GetOutput(UMaterialExpressionMaterialFunctionCall* Call, const TCHAR* Name)
{
	if (Call != nullptr)
	{
		const int32 Index = Call->FunctionOutputs.IndexOfByPredicate([Name](const FFunctionExpressionOutput& Output)
		{
			return Output.ExpressionOutput != nullptr && Output.ExpressionOutput->OutputName == Name;
		});
		if (Index != INDEX_NONE)
		{
			return FSLPin(Call, Index);
		}
	}
	Fail(FString::Printf(TEXT("Ausgang %s fehlt"), Name));
	return FSLPin();
}

void FSLMaterialGraph::Link(FExpressionInput& Input, FSLPin Pin)
{
	if (Pin.Node != nullptr)
	{
		Input.Connect(Pin.Output, Pin.Node);
	}
	else
	{
		Fail(TEXT("Verbindung ohne Quelle"));
	}
}

void FSLMaterialGraph::Connect(FSLPin Pin, EMaterialProperty Property)
{
	FExpressionInput* const Input = Material != nullptr ? Material->GetExpressionInputForProperty(Property) : nullptr;
	if (Input != nullptr)
	{
		Link(*Input, Pin);
	}
	else
	{
		Fail(FString::Printf(TEXT("Material hat keinen Eingang %d"), static_cast<int32>(Property)));
	}
}

bool FSLMaterialGraph::Finish()
{
	constexpr int32 ColumnWidth = 300;
	constexpr int32 RowHeight = 180;
	TMap<UMaterialExpression*, int32> Columns;
	int32 ColumnCount = 0;
	for (UMaterialExpression* const Node : Nodes)
	{
		ColumnCount = FMath::Max(ColumnCount, GetColumn(*Node, Columns) + 1);
	}
	TMap<int32, int32> RowCounts;
	for (UMaterialExpression* const Node : Nodes)
	{
		// Der Knoten des Materials steht bei null, alles andere links davon.
		const int32 Column = Columns[Node];
		Node->MaterialExpressionEditorX = (Column - ColumnCount) * ColumnWidth;
		Node->MaterialExpressionEditorY = RowCounts.FindOrAdd(Column)++ * RowHeight;
	}

	const UObject* const Owner = Material != nullptr ? static_cast<const UObject*>(Material) : Function;
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s: %s"), *GetNameSafe(Owner), *Problem);
	}
	return Problems.IsEmpty();
}

void FSLMaterialGraph::Fail(const FString& Problem)
{
	Problems.Add(Problem);
}
