#include "SLRoadTestNet.h"

#if WITH_EDITOR

#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "SLJunctionShape.h"
#include "SLRoadAssets.h"
#include "SLRoadGraphBuilder.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadPlan.h"
#include "SLRoadSettings.h"
#include "SLRoadType.h"

FSLRoadProfile FSLRoadTestNet::LoadProfile(FAutomationTestBase& Test, const TCHAR* Name)
{
	const USLRoadType* const Type = FSLRoadAssets::LoadType(Name);
	if (Type == nullptr)
	{
		Test.AddError(FString::Printf(TEXT("DA_RoadType_%s fehlt. Tools/CreateAssets.ps1 ausfuehren"), Name));
		return FSLRoadProfile();
	}
	return Type->MakeProfile();
}

FSLRoadTestNet FSLRoadTestNet::MakeVeyara(FAutomationTestBase& Test)
{
	FSLRoadTestNet Net;
	Net.Rules = USLRoadGraphSubsystem::LoadSettings().MakeRules();
	const USLRoadPlan* const Plan = USLRoadPlan::Load();
	if (Plan == nullptr)
	{
		Test.AddError(TEXT("Der Strassenplan in SourceData/011_Strassennetz ist nicht lesbar"));
		return Net;
	}
	for (const FSLPlannedJunction& Planned : Plan->Junctions)
	{
		FSLJunctionRecord& Junction = Net.Junctions.AddDefaulted_GetRef();
		Junction.Id = FGuid::NewGuid();
		Junction.Name = Planned.Name.ToString();
		Junction.Position = Planned.GetPlace();
		Junction.bHasLights = Planned.bHasLights;
		Junction.OffsetSec = Planned.LightOffsetSec;
		for (const FSLPlannedArm& Arm : Plan->Arms)
		{
			if (Arm.Junction == Planned.Name)
			{
				Junction.Arms.Add({ Arm.YawDeg, LoadProfile(Test, *Arm.RoadType.ToString()), Arm.bInbound, Arm.bSidewalk });
			}
		}
		Junction.SortArms();
	}
	for (const FSLPlannedRoad& Planned : Plan->Roads)
	{
		FSLRoadRecord& Road = Net.Roads.AddDefaulted_GetRef();
		Road.Id = FGuid::NewGuid();
		Road.Name = Planned.Name.ToString();
		Road.Profile = LoadProfile(Test, *Planned.RoadType.ToString());
		Road.Knots = Plan->GetKnots(Planned.Name);
		Road.LeftEdge = Planned.LeftEdge;
		Road.RightEdge = Planned.RightEdge;
	}
	Net.Build();
	return Net;
}

FSLRoadTestNet FSLRoadTestNet::MakeGrid(FAutomationTestBase& Test, int32 CountPerSide, double SpacingCm)
{
	FSLRoadTestNet Net;
	Net.Rules = USLRoadGraphSubsystem::LoadSettings().MakeRules();
	const FSLRoadProfile Main = LoadProfile(Test, TEXT("Main"));
	const FSLRoadProfile Side = LoadProfile(Test, TEXT("Side"));
	const FSLRoadProfile Alley = LoadProfile(Test, TEXT("Alley"));
	const auto GetRow = [&](int32 Index) -> const FSLRoadProfile& { return Index % 3 == 0 ? Main : Side; };
	const auto GetColumn = [&](int32 Index) -> const FSLRoadProfile& { return Index % 7 == 4 ? Alley : GetRow(Index); };

	TArray<FSLJunctionShape> Shapes;
	for (int32 Y = 0; Y < CountPerSide; ++Y)
	{
		for (int32 X = 0; X < CountPerSide; ++X)
		{
			FSLJunctionRecord& Junction = Net.Junctions.AddDefaulted_GetRef();
			Junction.Id = FGuid::NewGuid();
			Junction.Name = FString::Printf(TEXT("Kreuzung_%d_%d"), X, Y);
			Junction.Position = FVector(X, Y, 0.0) * SpacingCm;
			Junction.bHasLights = (X + Y) % 2 == 0;
			const auto AddArm = [&Junction](double YawDeg, const FSLRoadProfile& Profile, bool bExists)
			{
				if (bExists)
				{
					// Einbahnstraßen führen nach Osten und Süden, also kommen sie im Westen und Norden an.
					Junction.Arms.Add({ YawDeg, Profile, /*bInbound*/ YawDeg >= 180.0, /*bSidewalk*/ false });
				}
			};
			AddArm(0.0, GetRow(Y), X < CountPerSide - 1);
			AddArm(90.0, GetColumn(X), Y < CountPerSide - 1);
			AddArm(180.0, GetRow(Y), X > 0);
			AddArm(270.0, GetColumn(X), Y > 0);
			FString Problem;
			FSLJunctionShape& Shape = Shapes.AddDefaulted_GetRef();
			if (!Shape.Make(Junction, Net.Rules, Problem))
			{
				Test.AddError(Problem);
				return FSLRoadTestNet();
			}
		}
	}

	const auto Connect = [&Net, &Shapes](int32 From, int32 To, double YawDeg, const FSLRoadProfile& Profile)
	{
		const auto GetSocket = [&Net, &Shapes](int32 Index, double SocketYawDeg)
		{
			const int32 Arm = Net.Junctions[Index].Arms.IndexOfByPredicate([SocketYawDeg](const FSLJunctionArm& Entry) { return Entry.YawDeg == SocketYawDeg; });
			return Shapes[Index].GetSocket(Arm);
		};
		FSLRoadRecord& Road = Net.Roads.AddDefaulted_GetRef();
		Road.Id = FGuid::NewGuid();
		Road.Name = FString::Printf(TEXT("Strasse_%d"), Net.Roads.Num());
		Road.Profile = Profile;
		Road.Knots = FSLRoadPath::MakeKnots({ GetSocket(From, YawDeg), GetSocket(To, YawDeg + 180.0) });
	};
	for (int32 Index = 0; Index < Net.Junctions.Num(); ++Index)
	{
		const int32 X = Index % CountPerSide;
		const int32 Y = Index / CountPerSide;
		if (X < CountPerSide - 1)
		{
			Connect(Index, Index + 1, 0.0, GetRow(Y));
		}
		if (Y < CountPerSide - 1)
		{
			Connect(Index, Index + CountPerSide, 90.0, GetColumn(X));
		}
	}
	Net.Build();
	return Net;
}

int32 FSLRoadTestNet::CountLights(const FSLJunctionRecord& Junction)
{
	return Junction.bHasLights ? Junction.Arms.FilterByPredicate([](const FSLJunctionArm& Arm) { return Arm.GetInLaneCount() > 0; }).Num() : 0;
}

void FSLRoadTestNet::Build()
{
	Paths.Reset();
	for (const FSLRoadRecord& Road : Roads)
	{
		Paths.Add(FSLRoadPath::Make(Road.Knots, Rules));
	}
	Problems.Reset();
	Graph = MakeShared<FSLRoadGraph>(FSLRoadGraphBuilder::Build(Roads, Junctions, Rules, Problems));
}

FVector FSLRoadTestNet::GetRandomPlace(FRandomStream& Random, double SideCm) const
{
	const FSLRoadGraphData& Data = Graph->GetData();
	const TConstArrayView<FVector3f> Points = Data.GetPoints(Data.Lanes[Random.RandHelper(Data.Lanes.Num())]);
	const int32 Segment = Random.RandHelper(Points.Num() - 1);
	const FVector Place = FMath::Lerp(FVector(Points[Segment]), FVector(Points[Segment + 1]), static_cast<double>(Random.GetFraction()));
	return Place + FVector(Random.FRandRange(-SideCm, SideCm), Random.FRandRange(-SideCm, SideCm), 0.0);
}

#endif
