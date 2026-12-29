#include "SLStaticMeshWriter.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/BodySetup.h"
#include "SLLog.h"
#include "SLMeshShape.h"
#include "SLPlantMesh.h"
#include "StaticMeshAttributes.h"

namespace
{
	void FillDescription(FMeshDescription& Description, const FSLMeshShape& Shape)
	{
		FStaticMeshAttributes Attributes(Description);
		Attributes.Register();
		TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector2f> Uvs = Attributes.GetVertexInstanceUVs();
		TVertexInstanceAttributesRef<FVector4f> Colors = Attributes.GetVertexInstanceColors();
		TPolygonGroupAttributesRef<FName> SlotNames = Attributes.GetPolygonGroupMaterialSlotNames();

		TArray<FVertexID> Vertices;
		for (const FVector& Point : Shape.Points)
		{
			const FVertexID Vertex = Description.CreateVertex();
			Positions[Vertex] = FVector3f(Point);
			Vertices.Add(Vertex);
		}

		TMap<FName, FPolygonGroupID> Groups;
		for (const FName Slot : Shape.GetSlots())
		{
			const FPolygonGroupID Group = Description.CreatePolygonGroup();
			SlotNames[Group] = Slot;
			Groups.Add(Slot, Group);
		}

		const TArray<FVector> CornerNormals = Shape.GetCornerNormals();
		int32 NextNormal = 0;
		for (const FSLMeshShape::FFace& Face : Shape.Faces)
		{
			// Eigene Eckpunkte je Fläche, damit harte Kanten hart bleiben.
			TArray<FVertexInstanceID> Corners;
			for (int32 Index = 0; Index < Face.Corners.Num(); ++Index)
			{
				const int32 Point = Face.Corners[Index];
				const FVertexInstanceID Corner = Description.CreateVertexInstance(Vertices[Point]);
				Normals[Corner] = FVector3f(CornerNormals[NextNormal++]);
				Uvs.Set(Corner, 0, FVector2f(FSLMeshShape::GetUv(Shape.Points[Point], Face)));
				if (Face.Colors.IsValidIndex(Index))
				{
					// Der Import speichert linear und wandelt beim Bauen zurück. Im Material kommt genau der Wert aus Colors an.
					Colors[Corner] = FVector4f(FLinearColor(Face.Colors[Index]));
				}
				Corners.Add(Corner);
			}
			for (const FSLMeshShape::FTriangle& Triangle : Shape.Triangulate(Face))
			{
				const FVertexInstanceID TriangleCorners[] = { Corners[Triangle.X], Corners[Triangle.Y], Corners[Triangle.Z] };
				Description.CreateTriangle(Groups[Face.Slot], TriangleCorners);
			}
		}
	}

	void FillDescription(FMeshDescription& Description, const FSLPlantMesh& Plant)
	{
		FStaticMeshAttributes Attributes(Description);
		Attributes.Register();
		TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector2f> Uvs = Attributes.GetVertexInstanceUVs();
		TVertexInstanceAttributesRef<FVector4f> Colors = Attributes.GetVertexInstanceColors();
		TPolygonGroupAttributesRef<FName> SlotNames = Attributes.GetPolygonGroupMaterialSlotNames();
		Uvs.SetNumChannels(2);

		// Ein Baum hat über eine Million Dreiecke. Den Platz auf einmal zu holen, spart Minuten.
		const int32 PointCount = Plant.Vertices.Num();
		Description.ReserveNewVertices(PointCount);
		Description.ReserveNewVertexInstances(PointCount);
		Description.ReserveNewTriangles(Plant.Triangles.Num());
		Description.ReserveNewEdges(PointCount + Plant.Triangles.Num());

		TArray<FVertexInstanceID> Corners;
		Corners.Reserve(PointCount);
		for (const FSLPlantVertex& Point : Plant.Vertices)
		{
			const FVertexID Vertex = Description.CreateVertex();
			Positions[Vertex] = Point.Place;
			const FVertexInstanceID Corner = Description.CreateVertexInstance(Vertex);
			Normals[Corner] = Point.Normal;
			Uvs.Set(Corner, 0, Point.Uv);
			Uvs.Set(Corner, 1, FVector2f(Point.Tone01, Plant.Limbs[Point.Limb].Seed01));
			Colors[Corner] = FVector4f(FLinearColor(Point.Motion));
			Corners.Add(Corner);
		}

		TArray<FPolygonGroupID> Groups;
		for (const FName Slot : Plant.Slots)
		{
			const FPolygonGroupID Group = Description.CreatePolygonGroup();
			SlotNames[Group] = Slot;
			Groups.Add(Group);
		}
		for (const FSLPlantMesh::FTriangle& Triangle : Plant.Triangles)
		{
			const FVertexInstanceID TriangleCorners[] = { Corners[Triangle.Corners.X], Corners[Triangle.Corners.Y], Corners[Triangle.Corners.Z] };
			Description.CreateTriangle(Groups[Triangle.Slot], TriangleCorners);
		}
	}

	void FillCollision(UBodySetup& Body, const TArray<TArray<FVector>>& Hulls, UPhysicalMaterial* Surface)
	{
		Body.AggGeom.EmptyElements();
		for (const TArray<FVector>& Points : Hulls)
		{
			const FBox Bounds(Points);
			const bool bIsBox = Points.Num() == 8 && !Points.ContainsByPredicate([&Bounds](const FVector& Point)
			{
				const FVector ToCenter = (Point - Bounds.GetCenter()).GetAbs();
				return !ToCenter.Equals(Bounds.GetExtent());
			});
			if (bIsBox)
			{
				const FVector Size = Bounds.GetSize();
				FKBoxElem Box(static_cast<float>(Size.X), static_cast<float>(Size.Y), static_cast<float>(Size.Z));
				Box.Center = Bounds.GetCenter();
				Body.AggGeom.BoxElems.Add(Box);
			}
			else
			{
				FKConvexElem& Convex = Body.AggGeom.ConvexElems.AddDefaulted_GetRef();
				Convex.VertexData = Points;
				Convex.UpdateElemBox();
			}
		}
		// Nur die einfachen Körper, niemals einzelne Dreiecke.
		Body.CollisionTraceFlag = CTF_UseSimpleAsComplex;
		Body.PhysMaterial = Surface;
		Body.InvalidatePhysicsData();
		Body.CreatePhysicsMeshes();
	}

	bool SetSlots(UStaticMesh& Mesh, const TArray<FName>& Names, FSLStaticMeshWriter::FMaterialSource Materials, const TCHAR* TableName)
	{
		TArray<FStaticMaterial> Slots;
		for (const FName Name : Names)
		{
			UMaterialInterface* const Material = Materials(Name);
			if (Material == nullptr)
			{
				UE_LOG(LogSLEditor, Error, TEXT("%s: Material fuer %s fehlt. Steht es in %s?"), *Mesh.GetName(), *Name.ToString(), TableName);
				return false;
			}
			Slots.Add(FStaticMaterial(Material, Name, Name));
		}
		Mesh.SetStaticMaterials(Slots);
		return true;
	}

	/** nullptr mit Log-Fehler, wenn der Editor nichts anlegt. */
	FMeshDescription* StartBuild(UStaticMesh& Mesh)
	{
		Mesh.SetNumSourceModels(1);
		FMeshBuildSettings& Settings = Mesh.GetSourceModel(0).BuildSettings;
		Settings.bRecomputeNormals = false;
		Settings.bRecomputeTangents = true;
		Settings.bUseMikkTSpace = true;
		Settings.bRemoveDegenerates = false;
		// Lumen beleuchtet alles dynamisch, Lightmaps gibt es nicht.
		Settings.bGenerateLightmapUVs = false;
		// Texturkoordinaten sind Meter, halbe Genauigkeit wäre bei großen Teilen sichtbar.
		Settings.bUseFullPrecisionUVs = true;
		FMeshDescription* const Description = Mesh.CreateMeshDescription(0);
		ensureMsgf(Description != nullptr, TEXT("%s: Der Editor legt keine Mesh-Beschreibung an"), *Mesh.GetName());
		return Description;
	}

	void FinishBuild(UStaticMesh& Mesh, ENaniteShapePreservation Preservation, const TArray<TArray<FVector>>& Hulls, UPhysicalMaterial* Surface)
	{
		Mesh.CommitMeshDescription(0);

		// [PRÜFEN] Get/SetNaniteSettings gibt es seit 5.7.
		FMeshNaniteSettings Nanite = Mesh.GetNaniteSettings();
		Nanite.bEnabled = true;
		Nanite.ShapePreservation = Preservation;
		Mesh.SetNaniteSettings(Nanite);

		Mesh.CreateBodySetup();
		FillCollision(*Mesh.GetBodySetup(), Hulls, Surface);
		Mesh.SetCustomizedCollision(true);
		Mesh.Build(/*bInSilent*/ true);
	}
}

bool FSLStaticMeshWriter::Write(UStaticMesh& Mesh, const FSLMeshShape& Shape, FMaterialSource Materials, UPhysicalMaterial* Surface)
{
	const TArray<FString> Problems = Shape.FindProblems();
	if (Shape.Faces.IsEmpty() || !Problems.IsEmpty())
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s: %s"), *Mesh.GetName(), Problems.IsEmpty() ? TEXT("Die Form ist leer") : *Problems[0]);
		return false;
	}
	FMeshDescription* const Description = SetSlots(Mesh, Shape.GetSlots(), Materials, TEXT("SLFacadeMaterials.csv")) ? StartBuild(Mesh) : nullptr;
	if (Description == nullptr)
	{
		return false;
	}
	FillDescription(*Description, Shape);
	FinishBuild(Mesh, ENaniteShapePreservation::None, Shape.Hulls, Surface);
	return true;
}

bool FSLStaticMeshWriter::Write(UStaticMesh& Mesh, const FSLPlantMesh& Plant, FMaterialSource Materials)
{
	const TArray<FString> Problems = Plant.FindProblems();
	if (Plant.Triangles.IsEmpty() || !Problems.IsEmpty())
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s: %s"), *Mesh.GetName(), Problems.IsEmpty() ? TEXT("Die Pflanze ist leer") : *Problems[0]);
		return false;
	}
	FMeshDescription* const Description = SetSlots(Mesh, Plant.Slots, Materials, TEXT("SLPlantLooks.csv")) ? StartBuild(Mesh) : nullptr;
	if (Description == nullptr)
	{
		return false;
	}
	FMeshBuildSettings& Settings = Mesh.GetSourceModel(0).BuildSettings;
	// Bei gewachsenen Formen sieht man keinen Unterschied, bei Millionen Dreiecken dauert MikkTSpace aber lange.
	Settings.bUseMikkTSpace = false;
	if (Plant.Hulls.IsEmpty())
	{
		// Gras und Bodendecker sind für das Abstandsfeld von Lumen zu fein.
		Settings.DistanceFieldResolutionScale = 0.0f;
	}
	FillDescription(*Description, Plant);
	FinishBuild(Mesh, ENaniteShapePreservation::PreserveArea, Plant.Hulls, /*Surface*/ nullptr);
	return true;
}
