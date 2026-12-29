// Legt die Knoten eines Materials oder einer Material Function an, verbindet sie und merkt sich, ob etwas fehlt.

#pragma once

#include "CoreMinimal.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionFunctionInput.h"
#include "SLMaterialParams.h"

class UMaterialExpressionMaterialFunctionCall;
class UMaterialFunction;
class UMaterialParameterCollection;
class UTexture;

/** Ein Ausgang eines Knotens. nullptr heißt: Der Knoten ließ sich nicht anlegen. */
struct FSLPin
{
	FSLPin() = default;
	FSLPin(UMaterialExpression* InNode, int32 InOutput = 0) : Node(InNode), Output(InOutput) {}

	UMaterialExpression* Node = nullptr;
	int32 Output = 0;
};

/** Eingang mit Namen, für eigenes HLSL und für Material Functions. */
struct FSLNamedPin
{
	const TCHAR* Name;
	FSLPin Pin;
};

class FSLMaterialGraph
{
public:
	explicit FSLMaterialGraph(UMaterial& InMaterial) : Material(&InMaterial) {}
	explicit FSLMaterialGraph(UMaterialFunction& InFunction) : Function(&InFunction) {}

	/** nullptr, wenn es die Klasse nicht gibt. */
	UMaterialExpression* Add(UClass* NodeClass);

	template <typename NodeType>
	NodeType* Add()
	{
		return Cast<NodeType>(Add(NodeType::StaticClass()));
	}

	/** Alle Parameter danach stehen im Editor unter dieser Überschrift, in der Reihenfolge ihrer Entstehung. */
	void SetGroup(const TCHAR* Name) { Group = Name; }

	// Parameter
	FSLPin AddScalar(const FString& Name, float Value);
	FSLPin AddVector(const FString& Name, const FLinearColor& Value);
	/** Die Sampler teilen sich alle Texturen, sonst reichen die 16 der Grafikkarte nicht. */
	FSLPin AddTexture(const FString& Name, UTexture& DefaultTexture, FSLPin Uv);
	/** Textur als Eingang für MF_Triplanar. */
	FSLPin AddTextureObject(const FString& Name, UTexture& DefaultTexture);
	/** Static Switch. Jeder verdoppelt die Shader des Materials, deshalb höchstens einer je Mastermaterial. */
	FSLPin AddSwitch(const FString& Name, FSLPin WhenOn, FSLPin WhenOff);
	/** Wert aus MPC_World. */
	FSLPin AddWorldParam(UMaterialParameterCollection& Collection, const TCHAR* Name);
	/** Wert des einzelnen Objekts, siehe USLMaterialParameterSubsystem::SetObjectState. */
	FSLPin AddObjectState(ESLSurfaceState State);
	/** Zahl aus Custom Primitive Data an diesem Platz, z. B. aus SLGlowData. Ohne eigenen Wert 0. */
	FSLPin AddObjectScalar(const TCHAR* Name, int32 DataIndex);
	/** Vier Zahlen aus Custom Primitive Data ab diesem Platz. */
	FSLPin AddObjectVector(const TCHAR* Name, int32 DataIndex);
	/** Zahl der einzelnen Instanz eines Instanced Static Mesh. */
	FSLPin AddInstanceValue(int32 DataIndex);

	// Rechnen
	FSLPin Constant(float Value);
	FSLPin Sum(FSLPin A, FSLPin B);
	FSLPin Product(FSLPin A, FSLPin B);
	FSLPin Quotient(FSLPin A, FSLPin B);
	FSLPin Max(FSLPin A, FSLPin B);
	FSLPin Append(FSLPin A, FSLPin B);
	FSLPin Lerp(FSLPin A, FSLPin B, FSLPin Alpha);
	/** Channels z. B. „RGB“ oder „A“. */
	FSLPin Mask(FSLPin Input, const TCHAR* Channels);
	FSLPin AddCode(const TCHAR* Description, const TCHAR* Code, ECustomMaterialOutputType Type, TConstArrayView<FSLNamedPin> Inputs);

	/** Deckkraft, die auslaufen lässt, was dem Hintergrund näher kommt als DistanceCm. Sonst schnitte Rauch hart durch den Boden. */
	FSLPin AddSoftEdge(FSLPin Opacity, FSLPin DistanceCm);

	// Material Functions
	FSLPin AddInput(const TCHAR* Name, EFunctionInputType Type);
	void AddOutput(const TCHAR* Name, FSLPin Pin);
	UMaterialExpressionMaterialFunctionCall* AddCall(UMaterialFunction& Called, TConstArrayView<FSLNamedPin> Inputs);
	FSLPin GetOutput(UMaterialExpressionMaterialFunctionCall* Call, const TCHAR* Name);

	/** Verbindet einen Ausgang mit einem Eingang. */
	void Link(FExpressionInput& Input, FSLPin Pin);
	/** Verbindet einen Ausgang mit dem Material selbst. */
	void Connect(FSLPin Pin, EMaterialProperty Property);

	/** Ordnet die Knoten in Spalten. false mit Log-Fehler, wenn ein Knoten oder eine Verbindung fehlt. */
	bool Finish();

private:
	template <typename NodeType>
	FSLPin AddMath(FSLPin A, FSLPin B);

	template <typename NodeType>
	void SetUpParameter(NodeType& Node, const FString& Name);

	void Fail(const FString& Problem);

	UMaterial* Material = nullptr;
	UMaterialFunction* Function = nullptr;
	TArray<UMaterialExpression*> Nodes;
	TArray<FString> Problems;
	FName Group;
	int32 ParameterCount = 0;
	int32 PinCount = 0;
};
