#include "SLSkyDome.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "SLSkyImages.h"
#include "SLStarTable.h"
#include "StaticMeshAttributes.h"

namespace
{
	/** Teilung der Kugel. Grob reicht, das Material rechnet je Bildpunkt mit der Blickrichtung. */
	constexpr int32 DomeColumnCount = 32;
	constexpr int32 DomeRowCount = 16;

	/** Die Sterne liegen knapp vor der Kugel. Ihre Flächen sind auch in der Mitte noch weiter vorn als deren Vielecke. */
	constexpr double StarRadiusShare = 0.97;

	/** Ecken wie vom Mittelpunkt aus gesehen. Gegen den Uhrzeigersinn, dann ist diese Seite für die Engine die Vorderseite. */
	void AddQuad(TArray<FSLSkyDome::FQuad>& Quads, const FVector& TopLeft, const FVector& TopRight, const FVector& BottomRight, const FVector& BottomLeft, FColor Color)
	{
		Quads.Add({ { FVector3f(TopLeft), FVector3f(BottomLeft), FVector3f(BottomRight), FVector3f(TopRight) }, Color });
	}
}

FColor FSLSkyDome::PackStar(const FSLStarRow& Star)
{
	// Am Himmel wirken Sterne fast weiß, deshalb nur die halbe Farbe.
	const FLinearColor Glow = FLinearColor::MakeFromColorTemperature(Star.TemperatureK);
	const float Largest = FMath::Max3(Glow.R, Glow.G, Glow.B);
	const FLinearColor Color = FMath::Lerp(FLinearColor::White, Glow / Largest, 0.5f);
	const double Alpha01 = (FaintestMagnitude - Star.Magnitude) / MagnitudeRange;
	const auto ToByte8 = [](double Value01) { return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value01, 0.0, 1.0) * 255.0)); };
	return FColor(ToByte8(Color.R), ToByte8(Color.G), ToByte8(Color.B), FMath::Max<uint8>(1, ToByte8(Alpha01)));
}

double FSLSkyDome::UnpackMagnitude(uint8 Alpha)
{
	return FaintestMagnitude - MagnitudeRange * Alpha / 255.0;
}

TArray<FSLSkyDome::FQuad> FSLSkyDome::MakeQuads(TConstArrayView<FSLStarRow> Stars)
{
	TArray<FQuad> Quads;
	Quads.Reserve(DomeColumnCount * DomeRowCount + Stars.Num());
	const auto GetDomePoint = [](int32 Column, int32 Row)
	{
		return FSLSkyImages::GetSkyDirection(360.0 * (Column % DomeColumnCount) / DomeColumnCount, 90.0 - 180.0 * Row / DomeRowCount) * RadiusCm;
	};
	for (int32 Row = 0; Row < DomeRowCount; ++Row)
	{
		for (int32 Column = 0; Column < DomeColumnCount; ++Column)
		{
			// Von innen gesehen, Norden oben, liegt die größere Rektaszension links.
			AddQuad(Quads, GetDomePoint(Column + 1, Row), GetDomePoint(Column, Row), GetDomePoint(Column, Row + 1), GetDomePoint(Column + 1, Row + 1), FColor(0, 0, 0, 0));
		}
	}

	const double HalfSize = FMath::Tan(FMath::DegreesToRadians(StarHalfSizeDeg));
	for (const FSLStarRow& Star : Stars)
	{
		const FVector ToStar = FSLSkyImages::GetSkyDirection(Star.AscensionDeg, Star.DeclinationDeg);
		const FVector West = FSLSkyImages::GetSkyDirection(Star.AscensionDeg - 90.0, 0.0);
		const FVector North = FVector::CrossProduct(ToStar, West);
		const auto GetCorner = [&](double Right, double Up)
		{
			return (ToStar + (West * Right + North * Up) * HalfSize) * (RadiusCm * StarRadiusShare);
		};
		AddQuad(Quads, GetCorner(-1.0, 1.0), GetCorner(1.0, 1.0), GetCorner(1.0, -1.0), GetCorner(-1.0, -1.0), PackStar(Star));
	}
	return Quads;
}

bool FSLSkyDome::Write(UStaticMesh& Mesh, TConstArrayView<FQuad> Quads, UMaterialInterface& Material)
{
	const FName Slot(TEXT("Sky"));
	Mesh.SetStaticMaterials({ FStaticMaterial(&Material, Slot, Slot) });
	Mesh.SetNumSourceModels(1);
	FMeshBuildSettings& Settings = Mesh.GetSourceModel(0).BuildSettings;
	Settings.bRecomputeNormals = false;
	Settings.bRecomputeTangents = true;
	// An den beiden Polen fallen zwei Ecken zusammen, das ist hier gewollt.
	Settings.bRemoveDegenerates = true;
	Settings.bGenerateLightmapUVs = false;

	FMeshDescription* const Description = Mesh.CreateMeshDescription(0);
	if (!ensureMsgf(Description != nullptr, TEXT("%s: Der Editor legt keine Mesh-Beschreibung an"), *Mesh.GetName()))
	{
		return false;
	}
	FStaticMeshAttributes Attributes(*Description);
	Attributes.Register();
	TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector2f> Uvs = Attributes.GetVertexInstanceUVs();
	TVertexInstanceAttributesRef<FVector4f> Colors = Attributes.GetVertexInstanceColors();
	const FPolygonGroupID Group = Description->CreatePolygonGroup();
	Attributes.GetPolygonGroupMaterialSlotNames()[Group] = Slot;

	const FVector2f CornerUvs[] = { FVector2f(0.0f, 0.0f), FVector2f(0.0f, 1.0f), FVector2f(1.0f, 1.0f), FVector2f(1.0f, 0.0f) };
	for (const FQuad& Quad : Quads)
	{
		FVertexInstanceID Corners[4];
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FVertexID Vertex = Description->CreateVertex();
			Positions[Vertex] = Quad.Corners[Index];
			Corners[Index] = Description->CreateVertexInstance(Vertex);
			Normals[Corners[Index]] = -Quad.Corners[Index].GetSafeNormal();
			Uvs.Set(Corners[Index], 0, CornerUvs[Index]);
			// Der Import speichert linear und wandelt beim Bauen zurück. Im Material kommt genau der Wert aus Color an.
			Colors[Corners[Index]] = FVector4f(FLinearColor(Quad.Color));
		}
		const FVertexInstanceID First[] = { Corners[0], Corners[1], Corners[2] };
		const FVertexInstanceID Second[] = { Corners[0], Corners[2], Corners[3] };
		Description->CreateTriangle(Group, First);
		Description->CreateTriangle(Group, Second);
	}
	Mesh.CommitMeshDescription(0);

	// Für Himmelsmaterialien hat die Engine einen eigenen Durchgang ohne Nanite.
	FMeshNaniteSettings Nanite = Mesh.GetNaniteSettings();
	Nanite.bEnabled = false;
	Mesh.SetNaniteSettings(Nanite);
	Mesh.bGenerateMeshDistanceField = false;
	Mesh.Build(/*bInSilent*/ true);
	return true;
}
