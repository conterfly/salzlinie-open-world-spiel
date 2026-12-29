// Tests für Modul 025 (Materialien). Start über Tools/Test.ps1 -Filter SL.Render.025 -Graphics

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCollectionParameter.h"
#include "Materials/MaterialExpressionFunctionOutput.h"
#include "Materials/MaterialExpressionMaterialFunctionCall.h"
#include "Materials/MaterialFunction.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "SLMaterialAssets.h"
#include "SLMaterialAudit.h"
#include "SLMaterialParameterSubsystem.h"
#include "SLTestGame.h"
#include "StaticMeshCompiler.h"

namespace SLMaterialTests
{
	constexpr int32 MasterCount = 12;

	/** Leer mit Testfehler, wenn CreateAssets noch nicht gelaufen ist. */
	TArray<UMaterialInterface*> LoadMaterials(FAutomationTestBase& Test)
	{
		if (!FPackageName::DoesPackageExist(FSLMaterialAssets::GetFolder() / TEXT("M_Opaque")))
		{
			Test.AddError(TEXT("Assets fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
			return {};
		}
		return USLMaterialAudit::LoadMaterials();
	}

	TArray<UMaterial*> FindMasters(const TArray<UMaterialInterface*>& Materials)
	{
		TArray<UMaterial*> Masters;
		for (UMaterialInterface* const Material : Materials)
		{
			UMaterial* const Master = Cast<UMaterial>(Material);
			if (Master != nullptr && USLMaterialAudit::IsMaster(*Master))
			{
				Masters.Add(Master);
			}
		}
		return Masters;
	}

	/** Sucht von einem Ausgang aus rückwärts durch den Graphen und die aufgerufenen Funktionen nach einem Wert aus MPC_World. */
	bool ReadsWorldParam(const FExpressionInput& Input, FName Name, TSet<TPair<UMaterialExpression*, int32>>& Visited)
	{
		UMaterialExpression* const Node = Input.Expression;
		if (Node == nullptr || Visited.Contains({ Node, Input.OutputIndex }))
		{
			return false;
		}
		Visited.Add({ Node, Input.OutputIndex });
		if (const auto* const Param = Cast<UMaterialExpressionCollectionParameter>(Node))
		{
			return Param->ParameterName == Name;
		}
		if (auto* const Call = Cast<UMaterialExpressionMaterialFunctionCall>(Node))
		{
			TArray<FFunctionExpressionInput> Inputs;
			TArray<FFunctionExpressionOutput> Outputs;
			Call->MaterialFunction->GetInputsAndOutputs(Inputs, Outputs);
			if (Outputs.IsValidIndex(Input.OutputIndex) && ReadsWorldParam(Outputs[Input.OutputIndex].ExpressionOutput->A, Name, Visited))
			{
				return true;
			}
		}
		for (FExpressionInputIterator It{ Node }; It; ++It)
		{
			if (ReadsWorldParam(*It.Input, Name, Visited))
			{
				return true;
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLAlbedoRangeTest, "SL.Render.025.AlbedoRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLAlbedoRangeTest::RunTest(const FString& Parameters)
{
	int32 MeasuredCount = 0;
	for (UMaterialInterface* const Material : SLMaterialTests::LoadMaterials(*this))
	{
		const USLMaterialAudit::FColorRange Range = USLMaterialAudit::MeasureColor(*Material);
		MeasuredCount += Range.SampleCount > 0 ? 1 : 0;
		TestEqual(FString::Printf(TEXT("%s, Grundfarbe %.3f bis %.3f, Werte ausserhalb"), *Material->GetName(), Range.Min, Range.Max), Range.OutsideCount, 0);
	}
	TestTrue(TEXT("Mindestens ein Material mit Textur gemessen"), MeasuredCount > 0);
	AddInfo(FString::Printf(TEXT("%d Materialien gemessen"), MeasuredCount));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLTexelDensityTest, "SL.Render.025.TexelDensity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLTexelDensityTest::RunTest(const FString& Parameters)
{
	// Gemessen wird jedes Mesh mit jedem seiner Materialien, zusammen mindestens 100 Paare.
	constexpr int32 MinPairCount = 100;
	if (SLMaterialTests::LoadMaterials(*this).IsEmpty())
	{
		return false;
	}
	const TArray<UStaticMesh*> Meshes = USLMaterialAudit::LoadMeshes();
	// Die Dichte steht erst fest, wenn der Editor die Meshes fertig gebaut hat.
	FStaticMeshCompilingManager::Get().FinishAllCompilation();
	const TArray<USLMaterialAudit::FDensity> Densities = USLMaterialAudit::MeasureDensity(Meshes);
	int32 GoodCount = 0;
	for (const USLMaterialAudit::FDensity& Density : Densities)
	{
		GoodCount += Density.bInRange ? 1 : 0;
		if (!Density.bInRange)
		{
			AddInfo(FString::Printf(TEXT("%s mit %s: %.0f px/m"), *Density.Mesh, *Density.Material, Density.PxPerM));
		}
	}
	TestTrue(FString::Printf(TEXT("%d Paare aus Mesh und Material, noetig sind %d"), Densities.Num(), MinPairCount), Densities.Num() >= MinPairCount);
	TestTrue(FString::Printf(TEXT("%d von %d Paaren mit 512 oder 1.024 px/m, noetig sind 95 Prozent"), GoodCount, Densities.Num()), GoodCount >= Densities.Num() * USLMaterialAudit::MinDensityShare01);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLPermutationLimitTest, "SL.Render.025.PermutationLimit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLPermutationLimitTest::RunTest(const FString& Parameters)
{
	const TArray<UMaterialInterface*> Materials = SLMaterialTests::LoadMaterials(*this);
	const TArray<UMaterial*> Masters = SLMaterialTests::FindMasters(Materials);
	TestEqual(TEXT("Mastermaterialien unter /Game/SL"), Masters.Num(), SLMaterialTests::MasterCount);
	for (UMaterial* const Master : Masters)
	{
		const int32 Count = USLMaterialAudit::CountPermutations(*Master, Materials);
		AddInfo(FString::Printf(TEXT("%s: %d Permutationen"), *Master->GetName(), Count));
		TestTrue(FString::Printf(TEXT("%s hat uebersetzte Shader"), *Master->GetName()), Count > 0);
		TestTrue(FString::Printf(TEXT("%s hat hoechstens %d Permutationen"), *Master->GetName(), USLMaterialAudit::MaxPermutationCount), Count <= USLMaterialAudit::MaxPermutationCount);
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessParamTest, "SL.Render.025.WetnessParam",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWetnessParamTest::RunTest(const FString& Parameters)
{
	const TArray<UMaterial*> Masters = SLMaterialTests::FindMasters(SLMaterialTests::LoadMaterials(*this));
	if (Masters.IsEmpty())
	{
		return false;
	}

	// Der Regler ändert den Wert, den die Grafikkarte bekommt.
	const FSLTestGame Game;
	USLMaterialParameterSubsystem* const Params = Game.GetWorld()->GetSubsystem<USLMaterialParameterSubsystem>();
	if (!TestNotNull(TEXT("Subsystem"), Params))
	{
		return false;
	}
	for (const ESLSurfaceState State : { ESLSurfaceState::Wetness, ESLSurfaceState::Dirt, ESLSurfaceState::Age })
	{
		const TCHAR* const Name = USLMaterialParameterSubsystem::GetParameterName(State);
		TestEqual(FString::Printf(TEXT("%s am Anfang"), Name), Params->GetWorldState(State), 0.0f);
		Params->SetWorldState(State, 1.0f);
		TestEqual(FString::Printf(TEXT("%s nach dem Setzen"), Name), Params->GetWorldState(State), 1.0f);
		Params->SetWorldState(State, 7.0f);
		TestEqual(FString::Printf(TEXT("%s bleibt hoechstens 1"), Name), Params->GetWorldState(State), 1.0f);
	}

	UStaticMeshComponent* const Object = NewObject<UStaticMeshComponent>();
	USLMaterialParameterSubsystem::SetObjectState(*Object, ESLSurfaceState::Age, 0.5f);
	const TArray<float>& ObjectData = Object->GetCustomPrimitiveData().Data;
	const int32 AgeIndex = static_cast<int32>(ESLSurfaceState::Age);
	TestTrue(TEXT("Alter eines einzelnen Objekts"), ObjectData.IsValidIndex(AgeIndex) && ObjectData[AgeIndex] == 0.5f);

	// Jedes Mastermaterial liest den Wert auf dem Weg zu seinem Ausgang.
	int32 ReactingCount = 0;
	for (UMaterial* const Master : Masters)
	{
		TSet<TPair<UMaterialExpression*, int32>> Visited;
		const FExpressionInput* const Front = Master->GetExpressionInputForProperty(MP_FrontMaterial);
		const bool bReacts = Front != nullptr && SLMaterialTests::ReadsWorldParam(*Front, SLWorldParams::WetBySun, Visited);
		TestTrue(FString::Printf(TEXT("%s reagiert auf Naesse"), *Master->GetName()), bReacts);
		ReactingCount += bReacts ? 1 : 0;
	}
	TestEqual(TEXT("Mastermaterialien, die auf Naesse reagieren"), ReactingCount, SLMaterialTests::MasterCount);
	return !HasAnyErrors();
}

#endif
