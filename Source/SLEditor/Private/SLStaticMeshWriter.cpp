#include "SLStaticMeshWriter.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/BodySetup.h"
#include "SLLog.h"
#include "SLMeshShape.h"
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

		for (const FSLMeshShape::FFace& Face : Shape.Faces)
		{
			// Eigene Eckpunkte je Fläche, damit die Kanten hart bleiben.
			TArray<FVertexInstanceID> Corners;
			for (int32 Index = 0; Index < Face.Corners.Num(); ++Index)
			{
				const int32 Point = Face.Corners[Index];
				const FVertexInstanceID Corner = Description.CreateVertexInstance(Vertices[Point]);
				Normals[Corner] = FVector3f(Face.Normal);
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

	void FillCollision(UBodySetup& Body, const FSLMeshShape& Shape, UPhysicalMaterial* Surface)
	{
		Body.AggGeom.EmptyElements();
		for (const TArray<FVector>& Points : Shape.Hulls)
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
}

bool FSLStaticMeshWriter::Write(UStaticMesh& Mesh, const FSLMeshShape& Shape, FMaterialSource Materials, UPhysicalMaterial* Surface, bool bFoliage)
{
	const TArray<FString> Problems = Shape.FindProblems();
	if (Shape.Faces.IsEmpty() || !Problems.IsEmpty())
	{
		UE_LOG(LogSLEditor, Error, TEXT("%s: %s"), *Mesh.GetName(), Problems.IsEmpty() ? TEXT("Die Form ist leer") : *Problems[0]);
		return false;
	}

	TArray<FStaticMaterial> Slots;
	for (const FName Slot : Shape.GetSlots())
	{
		UMaterialInterface* const Material = Materials(Slot);
		if (Material == nullptr)
		{
			UE_LOG(LogSLEditor, Error, TEXT("%s: Material fuer %s fehlt. Steht es in SLFacadeMaterials.csv?"), *Mesh.GetName(), *Slot.ToString());
			return false;
		}
		Slots.Add(FStaticMaterial(Material, Slot, Slot));
	}
	Mesh.SetStaticMaterials(Slots);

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
	if (!ensureMsgf(Description != nullptr, TEXT("%s: Der Editor legt keine Mesh-Beschreibung an"), *Mesh.GetName()))
	{
		return false;
	}
	FillDescription(*Description, Shape);
	Mesh.CommitMeshDescription(0);

	// [PRÜFEN] Get/SetNaniteSettings gibt es seit 5.7.
	FMeshNaniteSettings Nanite = Mesh.GetNaniteSettings();
	Nanite.bEnabled = true;
	Nanite.ShapePreservation = bFoliage ? ENaniteShapePreservation::PreserveArea : ENaniteShapePreservation::None;
	Mesh.SetNaniteSettings(Nanite);

	Mesh.CreateBodySetup();
	FillCollision(*Mesh.GetBodySetup(), Shape, Surface);
	Mesh.SetCustomizedCollision(true);
	Mesh.Build(/*bInSilent*/ true);
	return true;
}
