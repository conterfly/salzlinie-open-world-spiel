#include "SLRoadSpline.h"

#include "Components/SplineComponent.h"
#include "SLLaneBuilder.h"
#include "SLLog.h"
#include "SLRoadGraphBuilder.h"
#include "SLRoadMeshBuilder.h"
#include "SLRoadNetwork.h"
#include "SLRoadPath.h"
#include "SLRoadSettings.h"
#include "SLRoadType.h"

namespace
{
	/** Neue Straßen sind so lang, damit man beide Enden greifen kann. */
	constexpr double StartLengthCm = 5000.0;

	constexpr ESplineCoordinateSpace::Type WorldSpace = ESplineCoordinateSpace::World;
}

ASLRoadSpline::ASLRoadSpline()
{
	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	Spline->SetupAttachment(GetRootComponent());
	Spline->SetMobility(EComponentMobility::Static);
	Spline->SetSplinePoints({ FVector::ZeroVector, FVector(StartLengthCm, 0.0, 0.0) }, ESplineCoordinateSpace::Local);
}

FSLRoadRecord ASLRoadSpline::MakeRecord(const USLRoadSettings& Settings) const
{
	FSLRoadRecord Record;
#if WITH_EDITOR
	Record.Id = GetActorGuid();
	Record.Name = GetActorLabel();
#endif
	const USLRoadType* const Type = RoadType != nullptr ? RoadType.Get() : Settings.DefaultType.Get();
	if (Type != nullptr)
	{
		Record.Profile = Type->MakeProfile();
		Record.LeftEdge = bOwnEdges ? LeftEdge : Type->DefaultEdge;
		Record.RightEdge = bOwnEdges ? RightEdge : Type->DefaultEdge;
	}
	for (int32 Index = 0; Index < Spline->GetNumberOfSplinePoints(); ++Index)
	{
		FSLRoadKnot& Knot = Record.Knots.AddDefaulted_GetRef();
		Knot.Position = Spline->GetLocationAtSplinePoint(Index, WorldSpace);
		Knot.ArriveTangent = Spline->GetArriveTangentAtSplinePoint(Index, WorldSpace);
		Knot.LeaveTangent = Spline->GetLeaveTangentAtSplinePoint(Index, WorldSpace);
	}
	return Record;
}

#if WITH_EDITOR
uint32 ASLRoadSpline::MakeKey(const USLRoadSettings& Settings) const
{
	return MakeRecord(Settings).GetKey();
}

void ASLRoadSpline::SetUp(USLRoadType& Type, TConstArrayView<FSLRoadKnot> Knots, ESLRoadEdge Left, ESLRoadEdge Right)
{
	Modify();
	Spline->Modify();
	RoadType = &Type;
	bOwnEdges = true;
	LeftEdge = Left;
	RightEdge = Right;
	TArray<FVector> Places;
	for (const FSLRoadKnot& Knot : Knots)
	{
		Places.Add(Knot.Position);
	}
	Spline->SetSplinePoints(Places, WorldSpace, /*bUpdateSpline*/ false);
	for (int32 Index = 0; Index < Knots.Num(); ++Index)
	{
		Spline->SetTangentsAtSplinePoint(Index, Knots[Index].ArriveTangent, Knots[Index].LeaveTangent, WorldSpace, /*bUpdateSpline*/ false);
	}
	Spline->UpdateSpline();
	Spline->bSplineHasBeenEdited = true;
}

void ASLRoadSpline::AttachEnd(bool bIsEnd, const FSLRoadSocket& Socket)
{
	const int32 Index = bIsEnd ? Spline->GetNumberOfSplinePoints() - 1 : 0;
	const FVector Old = bIsEnd ? Spline->GetArriveTangentAtSplinePoint(Index, WorldSpace) : Spline->GetLeaveTangentAtSplinePoint(Index, WorldSpace);
	// Am Anfang führt die Straße vom Anschluss weg, am Ende auf ihn zu.
	const FVector Tangent = Socket.Outward * (bIsEnd ? -Old.Size() : Old.Size());
	Modify();
	Spline->Modify();
	Spline->SetLocationAtSplinePoint(Index, Socket.Position, WorldSpace, /*bUpdateSpline*/ false);
	Spline->SetTangentsAtSplinePoint(Index, Tangent, Tangent, WorldSpace, /*bUpdateSpline*/ true);
	Spline->bSplineHasBeenEdited = true;
}

int32 ASLRoadSpline::SnapEnds(const ASLRoadNetwork& Network, const USLRoadSettings& Settings)
{
	int32 ConnectedCount = 0;
	const FSLRoadRules Rules = Settings.MakeRules();
	for (const bool bIsEnd : { false, true })
	{
		const FSLRoadRecord Record = MakeRecord(Settings);
		if (Record.Knots.Num() < 2)
		{
			return 0;
		}
		const FSLRoadSocket End = FSLRoadGraphBuilder::MakeRoadSocket(Record, bIsEnd);
		const FSLRoadSocket* Nearest = nullptr;
		const TArray<FSLRoadSocket> Sockets = Network.FindFreeSockets(End.Position, Settings.SnapM * 100.0, Record.Id);
		for (const FSLRoadSocket& Socket : Sockets)
		{
			const bool bIsNearer = Nearest == nullptr || FVector::Dist(Socket.Position, End.Position) < FVector::Dist(Nearest->Position, End.Position);
			if (bIsNearer && FSLRoadGraphBuilder::HasSameLanes(Socket, End))
			{
				Nearest = &Socket;
			}
		}
		if (Nearest == nullptr)
		{
			continue;
		}
		++ConnectedCount;
		if (!FSLRoadGraphBuilder::Fits(End, *Nearest, Rules) || !End.Position.Equals(Nearest->Position, 0.01))
		{
			AttachEnd(bIsEnd, *Nearest);
		}
	}
	return ConnectedCount;
}

uint32 ASLRoadSpline::Build(ASLRoadNetwork& Network, const USLRoadSettings& Settings)
{
	const int32 ConnectedCount = SnapEnds(Network, Settings);
	const FSLRoadRecord Record = MakeRecord(Settings);
	const FSLRoadRules Rules = Settings.MakeRules();
	const FSLRoadPath Path = FSLRoadPath::Make(Record.Knots, Rules);
	WriteMeshes(USLRoadMeshBuilder::BuildRoadway(Path, Record.Profile), USLRoadMeshBuilder::BuildEdges(Path, Record.Profile, Record.LeftEdge, Record.RightEdge),
		Record.Profile.Surface, Settings);
	WriteLanes({ Path.GetLine(/*OffsetCm*/ 0.0, /*bReverse*/ false) }, Record.Profile.ZoneProfile, Rules);
	Network.Set(Record);
	ShowState(Path, Record.Profile, ConnectedCount);
	return Record.GetKey();
}

void ASLRoadSpline::ShowState(const FSLRoadPath& Path, const FSLRoadProfile& Profile, int32 ConnectedCount)
{
	const TArray<FString> Problems = Path.FindProblems(Profile);
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("%s: %s"), *GetActorLabel(), *Problem);
	}
	const FLinearColor Color = !Problems.IsEmpty() ? FLinearColor::Red : ConnectedCount == 2 ? FLinearColor::Green : FLinearColor::Yellow;
	Spline->SetUnselectedSplineSegmentColor(Color);
	Spline->SetSelectedSplineSegmentColor(Color);
}
#endif
