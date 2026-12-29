#include "SLMasterMaterials.h"

#include "Data/SLSurfaceTable.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionLandscapeLayerBlend.h"
#include "Materials/MaterialExpressionLandscapeLayerCoords.h"
#include "Materials/MaterialExpressionMaterialFunctionCall.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "Materials/MaterialExpressionSubstrate.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionTransform.h"
#include "Materials/MaterialExpressionTransformPosition.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLMaterialCode.h"
#include "SLMaterialFunctions.h"
#include "SLMaterialGraph.h"
#include "SLPartActor.h"
#include "SLSurfaceTypes.h"

namespace
{
	/** Ausgang A einer Textur. */
	constexpr int32 AlphaOutput = 4;

	/** Vorgaben eines Mastermaterials, jede Instanz kann sie ändern. */
	struct FLook
	{
		FLinearColor Color = FLinearColor(0.5f, 0.5f, 0.5f);
		float Roughness = 0.6f;
		float Porosity01 = 0.5f;
		float TextureSizeM = 2.0f;
	};

	/** Eingänge der Substrate-Knoten. */
	struct FSurface
	{
		/** Texturkoordinate in Metern. */
		FSLPin UvM;
		FSLPin Color;
		FSLPin Alpha;
		FSLPin Normal;
		FSLPin Roughness;
		/** Verdeckung, Rauheit, Metall. */
		FSLPin Orm;
		/** Leer heißt: ORM mal MetallicFactor. */
		FSLPin Metallic;
		FSLPin Porosity01;

		// Erst nach AddWeathering
		FSLPin Dirt;
		FSLPin Wetness;
		FSLPin Open;
		FSLPin Fill;
	};

	struct FTextures
	{
		FSLPin Color;
		FSLPin Alpha;
		FSLPin Normal;
		FSLPin Orm;
	};

	const TCHAR* const SurfaceGroup = TEXT("1 Oberflaeche");
	const TCHAR* const SpecialGroup = TEXT("4 Besonderes");

	FSLPin AddPartData(FSLMaterialGraph& Graph, ESLPartData Data)
	{
		return Graph.AddInstanceValue(static_cast<int32>(Data));
	}

	/** Prefix ist der Name einer Bodenebene oder leer. */
	FTextures AddTextures(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts, FSLPin Uv, const FString& Prefix = FString())
	{
		FTextures Textures;
		Textures.Color = Graph.AddTexture(Prefix + SLMaterialParams::BaseColor, Parts.BaseColor, Uv);
		Textures.Alpha = FSLPin(Textures.Color.Node, AlphaOutput);
		Textures.Normal = Graph.AddTexture(Prefix + SLMaterialParams::Normal, Parts.Normal, Uv);
		Textures.Orm = Graph.AddTexture(Prefix + SLMaterialParams::Orm, Parts.Orm, Uv);
		return Textures;
	}

	FSLPin AddRoughness(FSLMaterialGraph& Graph, FSLPin Orm, const FLook& Look)
	{
		return Graph.Product(Graph.Mask(Orm, TEXT("G")), Graph.AddScalar(SLMaterialParams::RoughnessFactor, Look.Roughness));
	}

	/** Texturen mal Faktoren. */
	FSurface Combine(FSLMaterialGraph& Graph, const FTextures& Textures, FSLPin Tint, const FLook& Look)
	{
		FSurface Surface;
		Surface.Color = Graph.Product(Textures.Color, Tint);
		Surface.Alpha = Textures.Alpha;
		Surface.Normal = Textures.Normal;
		Surface.Orm = Textures.Orm;
		Surface.Roughness = AddRoughness(Graph, Textures.Orm, Look);
		Surface.Porosity01 = Graph.AddScalar(SLMaterialParams::Porosity01, Look.Porosity01);
		return Surface;
	}

	/** Der übliche Anfang: Textur über die UV des Meshes, eingefärbt mit Color. */
	FSurface AddSurface(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts, const FLook& Look)
	{
		Graph.SetGroup(SurfaceGroup);
		const FSLPin UvM = Graph.Add<UMaterialExpressionTextureCoordinate>();
		const FSLPin Uv = Graph.Quotient(UvM, Graph.AddScalar(SLMaterialParams::TextureSizeM, Look.TextureSizeM));
		const FTextures Textures = AddTextures(Graph, Parts, Uv);
		FSurface Surface = Combine(Graph, Textures, Graph.AddVector(SLMaterialParams::Color, Look.Color), Look);
		Surface.UvM = UvM;
		return Surface;
	}

	void AddWetness(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts, FSurface& Surface)
	{
		UMaterialExpressionMaterialFunctionCall* const Call = Graph.AddCall(Parts.Wetness,
		{
			{ SLMaterialParams::BaseColor, Surface.Color }, { SLFunctionPins::Roughness, Surface.Roughness }, { SLMaterialParams::Porosity01, Surface.Porosity01 }
		});
		Surface.Color = Graph.GetOutput(Call, SLMaterialParams::BaseColor);
		Surface.Roughness = Graph.GetOutput(Call, SLFunctionPins::Roughness);
		Surface.Wetness = Graph.GetOutput(Call, SLFunctionPins::Wetness);
		Surface.Open = Graph.GetOutput(Call, SLFunctionPins::Open);
		Surface.Fill = Graph.GetOutput(Call, SLFunctionPins::Fill);
	}

	/** Pfützen liegen über allem anderen. Braucht AddWetness davor. */
	void AddPuddle(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts, FSurface& Surface)
	{
		UMaterialExpressionMaterialFunctionCall* const Call = Graph.AddCall(Parts.Puddle,
		{
			{ SLMaterialParams::BaseColor, Surface.Color }, { SLMaterialParams::Normal, Surface.Normal },
			{ SLFunctionPins::Roughness, Surface.Roughness }, { SLFunctionPins::Open, Surface.Open }, { SLFunctionPins::Fill, Surface.Fill }
		});
		Surface.Color = Graph.GetOutput(Call, SLMaterialParams::BaseColor);
		Surface.Normal = Graph.GetOutput(Call, SLMaterialParams::Normal);
		Surface.Roughness = Graph.GetOutput(Call, SLFunctionPins::Roughness);
	}

	/** Fuß- und Reifenspuren liegen unter dem Wasser, deshalb vor AddWetness. */
	void AddPrints(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts, FSurface& Surface)
	{
		UMaterialExpressionMaterialFunctionCall* const Call = Graph.AddCall(Parts.Prints,
		{
			{ SLMaterialParams::BaseColor, Surface.Color }, { SLMaterialParams::Normal, Surface.Normal }, { SLFunctionPins::Roughness, Surface.Roughness }
		});
		Surface.Color = Graph.GetOutput(Call, SLMaterialParams::BaseColor);
		Surface.Normal = Graph.GetOutput(Call, SLMaterialParams::Normal);
		Surface.Roughness = Graph.GetOutput(Call, SLFunctionPins::Roughness);
	}

	/** Erst Alter und Schmutz, dann Nässe: Regen macht auch den Schmutz nass. */
	void AddWeathering(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts, FSurface& Surface)
	{
		UMaterialExpressionMaterialFunctionCall* const Call = Graph.AddCall(Parts.Dirt,
		{
			{ SLMaterialParams::BaseColor, Surface.Color }, { SLFunctionPins::Roughness, Surface.Roughness }, { SLFunctionPins::UvM, Surface.UvM }
		});
		Surface.Color = Graph.GetOutput(Call, SLMaterialParams::BaseColor);
		Surface.Roughness = Graph.GetOutput(Call, SLFunctionPins::Roughness);
		Surface.Dirt = Graph.GetOutput(Call, SLFunctionPins::Dirt);
		AddWetness(Graph, Parts, Surface);
	}

	/** Slab BSDF, die Grundschicht fast aller Materialien. */
	UMaterialExpressionSubstrateSlabBSDF* AddSlab(FSLMaterialGraph& Graph, const FSurface& Surface)
	{
		auto* const Split = Graph.Add<UMaterialExpressionSubstrateMetalnessToDiffuseAlbedoF0>();
		auto* const Slab = Graph.Add<UMaterialExpressionSubstrateSlabBSDF>();
		if (Split == nullptr || Slab == nullptr)
		{
			return nullptr;
		}
		const bool bOwnMetallic = Surface.Metallic.Node != nullptr;
		Graph.Link(Split->BaseColor, Surface.Color);
		Graph.Link(Split->Metallic, bOwnMetallic ? Surface.Metallic : Graph.Product(Graph.Mask(Surface.Orm, TEXT("B")), Graph.AddScalar(SLMaterialParams::MetallicFactor, 0.0f)));
		Graph.Link(Slab->DiffuseAlbedo, FSLPin(Split, 0));
		Graph.Link(Slab->F0, FSLPin(Split, 1));
		Graph.Link(Slab->Roughness, Surface.Roughness);
		Graph.Link(Slab->Normal, Surface.Normal);
		Slab->SubSurfaceType = MSS_None;
		return Slab;
	}

	/** Licht, das durch eine Schicht hindurchkommt, als freie Weglänge. Ausgang 1 ist die passende Schichtdicke. */
	UMaterialExpressionSubstrateTransmittanceToMFP* AddFreePath(FSLMaterialGraph& Graph, FSLPin Transmittance)
	{
		auto* const Path = Graph.Add<UMaterialExpressionSubstrateTransmittanceToMFP>();
		if (Path != nullptr)
		{
			Graph.Link(Path->TransmittanceColor, Transmittance);
		}
		return Path;
	}

	/** Klare Schicht wie Glas oder Klarlack. */
	UMaterialExpressionSubstrateSlabBSDF* AddClearSlab(FSLMaterialGraph& Graph, FSLPin Diffuse, FSLPin FreePath, FSLPin Roughness, FSLPin Normal)
	{
		auto* const Slab = Graph.Add<UMaterialExpressionSubstrateSlabBSDF>();
		if (Slab != nullptr)
		{
			Graph.Link(Slab->DiffuseAlbedo, Diffuse);
			Graph.Link(Slab->SSSMFP, FreePath);
			Graph.Link(Slab->Roughness, Roughness);
			Graph.Link(Slab->Normal, Normal);
			Slab->SubSurfaceType = MSS_SimpleVolume;
		}
		return Slab;
	}

	void ConnectSurface(FSLMaterialGraph& Graph, FSLPin Front, const FSurface& Surface)
	{
		Graph.Connect(Front, MP_FrontMaterial);
		Graph.Connect(Graph.Mask(Surface.Orm, TEXT("R")), MP_AmbientOcclusion);
	}

	void BuildOpaque(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		const FLook Look;
		Graph.SetGroup(SurfaceGroup);
		// Jedes Bauteil bringt seine Verschiebung mit, so laufen Texturen über Teilegrenzen hinweg.
		const FSLPin Offset = Graph.Append(AddPartData(Graph, ESLPartData::UvOffsetU), AddPartData(Graph, ESLPartData::UvOffsetV));
		const FSLPin UvM = Graph.Sum(Graph.Add<UMaterialExpressionTextureCoordinate>(), Offset);
		const FSLPin SizeM = Graph.AddScalar(SLMaterialParams::TextureSizeM, Look.TextureSizeM);
		FTextures Textures = AddTextures(Graph, Parts, Graph.Quotient(UvM, SizeM));

		UMaterialExpressionMaterialFunctionCall* const Projected = Graph.AddCall(Parts.Triplanar,
		{
			{ SLMaterialParams::BaseColor, Graph.AddTextureObject(SLMaterialParams::BaseColor, Parts.BaseColor) },
			{ SLMaterialParams::Normal, Graph.AddTextureObject(SLMaterialParams::Normal, Parts.Normal) },
			{ SLMaterialParams::Orm, Graph.AddTextureObject(SLMaterialParams::Orm, Parts.Orm) },
			{ SLMaterialParams::TextureSizeM, SizeM }
		});
		auto* const ToTangent = Graph.Add<UMaterialExpressionTransform>();
		if (ToTangent != nullptr)
		{
			ToTangent->TransformSourceType = TRANSFORMSOURCE_World;
			ToTangent->TransformType = TRANSFORM_Tangent;
			Graph.Link(ToTangent->Input, Graph.GetOutput(Projected, SLMaterialParams::Normal));
		}
		Textures.Color = Graph.AddSwitch(SLMaterialParams::UseTriplanar, Graph.GetOutput(Projected, SLMaterialParams::BaseColor), Textures.Color);
		Textures.Normal = Graph.AddSwitch(SLMaterialParams::UseTriplanar, ToTangent, Textures.Normal);
		Textures.Orm = Graph.AddSwitch(SLMaterialParams::UseTriplanar, Graph.GetOutput(Projected, SLMaterialParams::Orm), Textures.Orm);

		// Zweite Wandfarbe je Gebäude
		const FSLPin Tint = Graph.Lerp(Graph.AddVector(SLMaterialParams::Color, Look.Color), Graph.AddVector(SLMaterialParams::SecondColor, Look.Color), AddPartData(Graph, ESLPartData::ColorMix));
		FSurface Surface = Combine(Graph, Textures, Tint, Look);
		Surface.UvM = UvM;
		AddPrints(Graph, Parts, Surface);
		AddWeathering(Graph, Parts, Surface);
		AddPuddle(Graph, Parts, Surface);
		ConnectSurface(Graph, AddSlab(Graph, Surface), Surface);
	}

	void BuildMasked(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FSurface Surface = AddSurface(Graph, Parts, FLook());
		AddWeathering(Graph, Parts, Surface);
		ConnectSurface(Graph, AddSlab(Graph, Surface), Surface);
		Graph.Connect(Surface.Alpha, MP_OpacityMask);
	}

	/** Autoscheiben und Glasscherben. Hausfenster sind M_Emissive mit Zimmer, das ist deckend und viel billiger. */
	void BuildGlass(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FLook Look;
		Look.Color = FLinearColor(0.82f, 0.88f, 0.86f);
		Look.Roughness = 0.03f;
		Look.Porosity01 = 0.0f;
		FSurface Surface = AddSurface(Graph, Parts, Look);

		// Sauberes Glas streut nichts, nur der Schmutz darauf hat eine eigene Farbe.
		const FSLPin Tint = Surface.Color;
		Surface.Color = Graph.Product(Tint, Graph.Constant(0.0f));
		AddWeathering(Graph, Parts, Surface);
		const FSLPin Transmittance = Graph.Lerp(Tint, Graph.Constant(0.05f), Surface.Dirt);
		Graph.Connect(AddClearSlab(Graph, Surface.Color, AddFreePath(Graph, Transmittance), Surface.Roughness, Surface.Normal), MP_FrontMaterial);
	}

	/** Zwei Schichten: Lack mit Metallplättchen, darüber Klarlack. */
	void BuildCarPaint(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FLook Look;
		Look.Color = FLinearColor(0.05f, 0.12f, 0.3f);
		Look.Roughness = 0.35f;
		Look.Porosity01 = 0.0f;
		FSurface Base = AddSurface(Graph, Parts, Look);

		Graph.SetGroup(SpecialGroup);
		const FSLPin Flakes = Graph.AddCode(TEXT("Metallplaettchen"), SLMaterialCode::Flakes, CMOT_Float4,
		{
			{ TEXT("UvM"), Base.UvM }, { TEXT("DepthCm"), Graph.Add<UMaterialExpressionPixelDepth>() },
			{ TEXT("FlakesPerM"), Graph.AddScalar(TEXT("FlakesPerM"), 500.0f) },
			{ TEXT("Density01"), Graph.AddScalar(SLMaterialParams::FlakeDensity01, 0.3f) },
			{ TEXT("TiltShare01"), Graph.AddScalar(TEXT("FlakeTilt01"), 0.25f) }
		});
		const FSLPin FlakeShare = Graph.Mask(Flakes, TEXT("A"));
		const FSLPin CoatNormal = Base.Normal;
		Base.Color = Graph.Lerp(Base.Color, Graph.AddVector(TEXT("FlakeColor"), FLinearColor(0.7f, 0.7f, 0.72f)), FlakeShare);
		Base.Metallic = FlakeShare;
		Base.Normal = Graph.Mask(Flakes, TEXT("RGB"));

		// Schmutz und Wasser liegen auf dem Klarlack, sie verändern dessen Rauheit und nicht die des Lacks.
		FSurface Coat = Base;
		Coat.Roughness = Graph.AddScalar(SLMaterialParams::ClearCoatRoughness, 0.05f);
		AddWeathering(Graph, Parts, Coat);
		Base.Color = Coat.Color;

		UMaterialExpressionSubstrateTransmittanceToMFP* const Path = AddFreePath(Graph, Graph.AddVector(TEXT("CoatTint"), FLinearColor(0.98f, 0.98f, 0.98f)));
		const FSLPin CoatSlab = AddClearSlab(Graph, Graph.Constant(0.0f), Path, Coat.Roughness, CoatNormal);
		auto* const Layers = Graph.Add<UMaterialExpressionSubstrateVerticalLayering>();
		if (Layers != nullptr)
		{
			Graph.Link(Layers->Top, CoatSlab);
			Graph.Link(Layers->Base, AddSlab(Graph, Base));
			Graph.Link(Layers->Thickness, FSLPin(Path, 1));
		}
		ConnectSurface(Graph, Layers, Base);
	}

	/** Licht dringt in die Haut ein und tritt daneben wieder aus. Zwei Glanzschichten für Fett und Haut. */
	void BuildSkin(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FLook Look;
		Look.Color = FLinearColor(0.42f, 0.24f, 0.17f);
		Look.Roughness = 0.45f;
		Look.Porosity01 = 0.2f;
		Look.TextureSizeM = 1.0f;
		FSurface Surface = AddSurface(Graph, Parts, Look);
		AddWeathering(Graph, Parts, Surface);

		Graph.SetGroup(SpecialGroup);
		UMaterialExpressionSubstrateSlabBSDF* const Slab = AddSlab(Graph, Surface);
		if (Slab != nullptr)
		{
			Slab->SubSurfaceType = MSS_Diffusion;
			// Streuweite in cm je Farbe, gemessen für helle Haut (Jensen und andere, 2001)
			Graph.Link(Slab->SSSMFP, Graph.AddVector(TEXT("ScatterCm"), FLinearColor(0.367f, 0.137f, 0.068f)));
			Graph.Link(Slab->SecondRoughness, Graph.Product(Surface.Roughness, Graph.AddScalar(TEXT("GreaseRoughnessFactor"), 0.6f)));
			Graph.Link(Slab->SecondRoughnessWeight, Graph.AddScalar(TEXT("GreaseShare01"), 0.2f));
		}
		ConnectSurface(Graph, Slab, Surface);
	}

	void BuildCloth(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FLook Look;
		Look.Color = FLinearColor(0.2f, 0.22f, 0.26f);
		Look.Roughness = 0.8f;
		Look.Porosity01 = 1.0f;
		Look.TextureSizeM = 1.0f;
		FSurface Surface = AddSurface(Graph, Parts, Look);
		AddWeathering(Graph, Parts, Surface);

		Graph.SetGroup(SpecialGroup);
		UMaterialExpressionSubstrateSlabBSDF* const Slab = AddSlab(Graph, Surface);
		if (Slab != nullptr)
		{
			// Feine Härchen, die am Rand aufleuchten. Nass liegen sie an.
			const FSLPin Fuzz = Graph.AddScalar(TEXT("FuzzAmount01"), 0.4f);
			Graph.Link(Slab->FuzzAmount, Graph.Lerp(Fuzz, Graph.Constant(0.0f), Surface.Wetness));
			Graph.Link(Slab->FuzzColor, Surface.Color);
		}
		ConnectSurface(Graph, Slab, Surface);
	}

	/** Fußpunkt der einzelnen Pflanze in der Welt, auch wenn Tausende in einer Komponente stecken. */
	FSLPin AddPivot(FSLMaterialGraph& Graph)
	{
		auto* const Node = Graph.Add<UMaterialExpressionTransformPosition>();
		if (Node != nullptr)
		{
			Node->TransformSourceType = TRANSFORMPOSSOURCE_Instance;
			Node->TransformType = TRANSFORMPOSSOURCE_World;
			const FSLPin Zero = Graph.Constant(0.0f);
			Graph.Link(Node->Input, Graph.Append(Graph.Append(Zero, Zero), Zero));
		}
		return Node;
	}

	/** Trockenheit an einer Stelle, für Boden und Pflanzen gleich gerechnet. */
	FSLPin AddDryness(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts, FSLPin Position, FSLPin Endurance01)
	{
		return Graph.AddCode(TEXT("Duerre"), SLMaterialCode::Dryness, CMOT_Float1,
		{
			{ TEXT("Position"), Position }, { TEXT("Drought"), Graph.AddWorldParam(Parts.World, SLWorldParams::Drought) }, { TEXT("Endurance01"), Endurance01 }
		});
	}

	void BuildFoliage(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FLook Look;
		Look.Color = FLinearColor(0.09f, 0.16f, 0.04f);
		Look.Porosity01 = 0.2f;
		Look.TextureSizeM = 1.0f;
		Graph.SetGroup(SurfaceGroup);
		const FSLPin UvM = Graph.Add<UMaterialExpressionTextureCoordinate>();
		const FTextures Textures = AddTextures(Graph, Parts, Graph.Quotient(UvM, Graph.AddScalar(SLMaterialParams::TextureSizeM, Look.TextureSizeM)));
		const FSLPin Fresh = Graph.AddVector(SLMaterialParams::Color, Look.Color);
		const FSLPin Second = Graph.AddVector(SLMaterialParams::SecondColor, Look.Color);

		Graph.SetGroup(SpecialGroup);
		auto* const LeafUv = Graph.Add<UMaterialExpressionTextureCoordinate>();
		if (LeafUv != nullptr)
		{
			// Zweiter Satz aus FSLStaticMeshWriter: Farbton des Blatts und Nummer des Asts.
			LeafUv->CoordinateIndex = 1;
		}
		const FSLPin Pivot = AddPivot(Graph);
		const FSLPin Tone = Graph.AddCode(TEXT("Eigener Ton"), SLMaterialCode::PlantTone, CMOT_Float2,
		{
			{ TEXT("Base"), Pivot }, { TEXT("LeafUv"), LeafUv }, { TEXT("Along01"), Graph.Mask(UvM, TEXT("G")) }
		});
		const FSLPin DryColor = Graph.AddVector(SLMaterialParams::DryColor, FLinearColor(0.42f, 0.31f, 0.13f));
		const FSLPin Dry = Graph.Product(AddDryness(Graph, Parts, Pivot, Graph.Mask(Tone, TEXT("G"))), Graph.AddScalar(SLMaterialParams::DryShare01, 0.0f));
		FSurface Surface = Combine(Graph, Textures, Graph.Lerp(Graph.Lerp(Fresh, Second, Graph.Mask(Tone, TEXT("R"))), DryColor, Dry), Look);
		Surface.UvM = UvM;
		AddWeathering(Graph, Parts, Surface);

		Graph.SetGroup(SpecialGroup);
		UMaterialExpressionSubstrateSlabBSDF* const Slab = AddSlab(Graph, Surface);
		if (Slab != nullptr)
		{
			Slab->SubSurfaceType = MSS_TwoSidedWrap;
			// Trockene Blätter lassen gelbes statt grünes Licht durch.
			Graph.Link(Slab->SSSMFP, AddFreePath(Graph, Graph.Lerp(Graph.AddVector(SLMaterialParams::LeafLight, FLinearColor(0.35f, 0.5f, 0.1f)), DryColor, Dry)));
		}
		ConnectSurface(Graph, Slab, Surface);
		Graph.Connect(Surface.Alpha, MP_OpacityMask);

		// Vom Knoten für Eckfarben: 0 = RGB, 4 = Alpha
		UMaterialExpression* const Colors = Graph.Add<UMaterialExpressionVertexColor>();
		UMaterialExpression* const Position = Graph.Add<UMaterialExpressionWorldPosition>();
		const FSLPin SwayShare = Graph.AddScalar(SLMaterialParams::SwayShare01, 1.0f);
		const FSLPin Sway = Graph.AddCode(TEXT("Schwanken im Wind"), SLMaterialCode::Sway, CMOT_Float3,
		{
			{ TEXT("Position"), Position }, { TEXT("Shares"), Graph.Append(FSLPin(Colors, 0), FSLPin(Colors, 4)) },
			{ TEXT("WindMs"), Graph.AddWorldParam(Parts.World, SLWorldParams::WindMs) }, { TEXT("WindTipCm"), Graph.AddWorldParam(Parts.World, SLWorldParams::WindTipCm) },
			{ TEXT("TimeSec"), Graph.Add<UMaterialExpressionTime>() }, { TEXT("SwayShare01"), SwayShare }
		});
		TArray<FSLNamedPin> PushInputs =
		{
			{ TEXT("Position"), Position }, { TEXT("Base"), Pivot }, { TEXT("Shares"), Graph.Append(FSLPin(Colors, 0), FSLPin(Colors, 4)) },
			{ SLWorldParams::Shake, Graph.AddWorldParam(Parts.World, SLWorldParams::Shake) },
			{ TEXT("SwayShare01"), SwayShare }
		};
		for (const TCHAR* const Name : SLWorldParams::Pushes)
		{
			PushInputs.Add({ Name, Graph.AddWorldParam(Parts.World, Name) });
		}
		const FSLPin Moved = Graph.Sum(Sway, Graph.AddCode(TEXT("Zweige weichen aus"), SLMaterialCode::Push, CMOT_Float3, PushInputs));
		const FSLPin Bend = Graph.AddCode(TEXT("Spuren im Gras"), SLMaterialCode::Bend, CMOT_Float3,
		{
			{ TEXT("Position"), Position }, { TEXT("Base"), Pivot },
			{ TEXT("Tracks"), Graph.AddWorldParam(Parts.World, SLWorldParams::GrassTracks) }, { TEXT("TrackMap"), Graph.AddTextureObject(SLMaterialParams::TrackMap, Parts.Tracks) }
		});
		Graph.Connect(Graph.AddSwitch(SLMaterialParams::UseTracks, Graph.Sum(Moved, Bend), Moved), MP_WorldPositionOffset);
	}

	/** Je Oberfläche eine Ebene mit eigenen Texturen und eigener Farbe, z. B. Asphalt_BaseColor und Asphalt_Color. */
	void BuildLandscape(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		const FLook Look;
		auto* const ColorBlend = Graph.Add<UMaterialExpressionLandscapeLayerBlend>();
		auto* const NormalBlend = Graph.Add<UMaterialExpressionLandscapeLayerBlend>();
		auto* const OrmBlend = Graph.Add<UMaterialExpressionLandscapeLayerBlend>();
		if (ColorBlend == nullptr || NormalBlend == nullptr || OrmBlend == nullptr)
		{
			return;
		}
		// Das Raster des Geländes ist 1 m, eine Einheit der Koordinaten entspricht also 1 m.
		Graph.SetGroup(SurfaceGroup);
		const FSLPin Uv = Graph.Quotient(Graph.Add<UMaterialExpressionLandscapeLayerCoords>(), Graph.AddScalar(SLMaterialParams::TextureSizeM, Look.TextureSizeM));
		const auto AddLayer = [&Graph](UMaterialExpressionLandscapeLayerBlend& Blend, const TCHAR* Name, FSLPin Input)
		{
			FLayerBlendInput& Layer = Blend.Layers.AddDefaulted_GetRef();
			Layer.LayerName = FName(Name);
			Layer.BlendType = LB_WeightBlend;
			// Nur für die Vorschaukugel im Material-Editor: Sie zeigt die erste Ebene.
			Layer.PreviewWeight = Blend.Layers.Num() == 1 ? 1.0f : 0.0f;
			Graph.Link(Layer.LayerInput, Input);
		};
		for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
		{
			const FString Prefix = FString(Type.Name) + TEXT("_");
			Graph.SetGroup(Type.Name);
			const FTextures Textures = AddTextures(Graph, Parts, Uv, Prefix);
			const FSLSurfaceRow* const Row = Parts.Surfaces.FindRow(Type.Tag);
			const FLinearColor Color = Row != nullptr ? Row->DustColor : FLinearColor::Gray;
			// Die dunkelste Stelle der Texturen halbiert die Farbe etwa, das Ergebnis soll über 0,02 bleiben.
			constexpr float MinTint = 0.04f;
			FSLPin Tint = Graph.AddVector(Prefix + SLMaterialParams::Color,
				FLinearColor(FMath::Max(Color.R, MinTint), FMath::Max(Color.G, MinTint), FMath::Max(Color.B, MinTint)));
			if (Type.Tag == SLTags::Surface_Grass)
			{
				// Der Boden unter den Halmen wird mit ihnen gelb, sonst sähe man zwischen trockenem Gras eine grüne Fläche.
				const FSLPin Dry = AddDryness(Graph, Parts, Graph.Add<UMaterialExpressionWorldPosition>(), Graph.Constant(0.5f));
				Tint = Graph.Lerp(Tint, Graph.AddVector(Prefix + SLMaterialParams::DryColor, FLinearColor(0.36f, 0.27f, 0.12f)), Dry);
			}
			AddLayer(*ColorBlend, Type.Name, Graph.Product(Textures.Color, Tint));
			AddLayer(*NormalBlend, Type.Name, Textures.Normal);
			AddLayer(*OrmBlend, Type.Name, Textures.Orm);
		}

		FSurface Surface;
		Graph.SetGroup(SurfaceGroup);
		Surface.Color = ColorBlend;
		Surface.Normal = NormalBlend;
		Surface.Orm = OrmBlend;
		Surface.Roughness = Graph.Mask(OrmBlend, TEXT("G"));
		Surface.Metallic = Graph.Constant(0.0f);
		Surface.Porosity01 = Graph.AddScalar(SLMaterialParams::Porosity01, 1.0f);
		// Schmutz ist beim Boden eine eigene Ebene, deshalb nur Nässe.
		AddPrints(Graph, Parts, Surface);
		AddWetness(Graph, Parts, Surface);
		AddPuddle(Graph, Parts, Surface);
		ConnectSurface(Graph, AddSlab(Graph, Surface), Surface);
	}

	/** Schilder, Flecken, Risse und Markierungen auf anderen Flächen. */
	void BuildDecal(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FLook Look;
		Look.TextureSizeM = 1.0f;
		FSurface Surface = AddSurface(Graph, Parts, Look);
		AddWeathering(Graph, Parts, Surface);

		Graph.SetGroup(SpecialGroup);
		auto* const Decal = Graph.Add<UMaterialExpressionSubstrateConvertToDecal>();
		if (Decal != nullptr)
		{
			Graph.Link(Decal->DecalMaterial, AddSlab(Graph, Surface));
			Graph.Link(Decal->Coverage, Graph.Product(Surface.Alpha, Graph.AddScalar(TEXT("Opacity01"), 1.0f)));
		}
		Graph.Connect(Decal, MP_FrontMaterial);
	}

	/** Leuchten und Schilder. Mit UseRoom ein Hausfenster mit gerechnetem Zimmer dahinter, 8 Varianten ohne Geometrie. */
	void BuildEmissive(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FLook Look;
		Look.Roughness = 0.3f;
		Look.Porosity01 = 0.0f;
		Look.TextureSizeM = 1.0f;
		FSurface Surface = AddSurface(Graph, Parts, Look);

		Graph.SetGroup(SpecialGroup);
		auto* const ToCamera = Graph.Add<UMaterialExpressionTransform>();
		if (ToCamera != nullptr)
		{
			// [PRÜFEN] Instance liefert die Achsen des einzelnen Bauteils: X rechts, Y nach außen, Z oben.
			ToCamera->TransformSourceType = TRANSFORMSOURCE_World;
			ToCamera->TransformType = TRANSFORM_Instance;
			Graph.Link(ToCamera->Input, Graph.Add<UMaterialExpressionCameraVectorWS>());
		}
		// Breite einer Achse, übliche Zimmertiefe, Geschosshöhe ohne Decke, in m
		const FSLPin Room = Graph.AddCode(TEXT("Zimmer hinter dem Glas"), SLMaterialCode::Room, CMOT_Float3,
		{
			{ TEXT("Uv"), Surface.UvM }, { TEXT("ToCamera"), ToCamera }, { TEXT("Room"), AddPartData(Graph, ESLPartData::RoomSeed) },
			{ TEXT("RoomSize"), Graph.AddVector(SLMaterialParams::RoomSizeM, FLinearColor(3.0f, 4.0f, 2.9f)) }
		});
		// Ohne eigenen Wert, z. B. im Editor und in der Ferne, brennt so viel Licht wie um 21 Uhr.
		const FSLPin RoomLight = Graph.AddCode(TEXT("Lampe im Zimmer"), SLMaterialCode::RoomLight, CMOT_Float3,
		{
			{ TEXT("Room"), AddPartData(Graph, ESLPartData::RoomSeed) }, { TEXT("LitShare01"), Graph.AddScalar(SLMaterialParams::LitShare01, 0.35f) },
			{ TEXT("OwnShare01"), Graph.AddObjectScalar(TEXT("OwnLitShare01"), SLGlowData::LitShare01) },
			{ TEXT("Shift01"), Graph.AddObjectScalar(TEXT("RoomShift01"), SLGlowData::RoomShift01) }, { TEXT("TimeSec"), Graph.Add<UMaterialExpressionTime>() }
		});
		const FSLPin Light = Graph.AddSwitch(SLMaterialParams::UseRoom, Graph.Product(Room, RoomLight), Surface.Color);
		Surface.Color = Graph.AddSwitch(SLMaterialParams::UseRoom, Graph.Product(Room, Graph.AddScalar(SLMaterialParams::DayBrightness01, 0.35f)), Surface.Color);
		AddWeathering(Graph, Parts, Surface);

		Graph.SetGroup(SpecialGroup);
		UMaterialExpressionSubstrateSlabBSDF* const Slab = AddSlab(Graph, Surface);
		if (Slab != nullptr)
		{
			// Leuchtdichte in cd/m², 0 heißt aus. USLNightLightSubsystem dunkelt jedes Objekt einzeln ab.
			const FSLPin On01 = Graph.Lerp(Graph.Constant(1.0f), Graph.Constant(0.0f), Graph.AddObjectScalar(TEXT("Off01"), SLGlowData::Off01));
			Graph.Link(Slab->EmissiveColor, Graph.Product(Light, Graph.Product(Graph.AddScalar(SLMaterialParams::LitBrightness, 0.0f), On01)));
		}
		ConnectSurface(Graph, Slab, Surface);
	}

	/** Meer, Hafen und Kanäle. Color ist die Farbe des Lichts, das im Wasser gestreut wird. */
	void BuildWater(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FSurface Surface;
		Graph.SetGroup(SurfaceGroup);
		Surface.Color = Graph.AddVector(SLMaterialParams::Color, FLinearColor(0.05f, 0.22f, 0.2f));
		Surface.Roughness = Graph.AddScalar(SLMaterialParams::RoughnessFactor, 0.03f);
		Surface.Porosity01 = Graph.Constant(0.0f);
		AddWetness(Graph, Parts, Surface);

		Graph.SetGroup(SpecialGroup);
		auto* const Water = Graph.Add<UMaterialExpressionSubstrateSingleLayerWaterBSDF>();
		if (Water != nullptr)
		{
			constexpr float PerCm = 0.01f;
			Graph.Link(Water->Roughness, Surface.Roughness);
			Graph.Link(Water->WaterAlbedo, Surface.Color);
			// Verlust je Meter Wassertiefe: Rot verschwindet zuerst, so sieht Küstenwasser grün aus.
			Graph.Link(Water->WaterExtinction, Graph.Product(Graph.AddVector(TEXT("ExtinctionPerM"), FLinearColor(0.6f, 0.25f, 0.2f)), Graph.Constant(PerCm)));
			Graph.Link(Water->Normal, Graph.AddCode(TEXT("Wellen"), SLMaterialCode::Waves, CMOT_Float3,
			{
				{ TEXT("Position"), Graph.Add<UMaterialExpressionWorldPosition>() }, { TEXT("TimeSec"), Graph.Add<UMaterialExpressionTime>() },
				{ TEXT("WindMs"), Graph.AddWorldParam(Parts.World, SLWorldParams::WindMs) }, { TEXT("Rain01"), Surface.Wetness },
				{ TEXT("WaveSlope"), Graph.AddScalar(TEXT("WaveSlope"), 0.06f) }
			}));
		}
		Graph.Connect(Water, MP_FrontMaterial);
	}

	void BuildHair(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts)
	{
		FLook Look;
		Look.Color = FLinearColor(0.06f, 0.035f, 0.022f);
		Look.Roughness = 0.4f;
		Look.TextureSizeM = 1.0f;
		// Haare haben keine Normal Map, sie folgen der Richtung der Strähne.
		Graph.SetGroup(SurfaceGroup);
		FSurface Surface;
		Surface.UvM = Graph.Add<UMaterialExpressionTextureCoordinate>();
		const FSLPin Uv = Graph.Quotient(Surface.UvM, Graph.AddScalar(SLMaterialParams::TextureSizeM, Look.TextureSizeM));
		const FSLPin Texture = Graph.AddTexture(SLMaterialParams::BaseColor, Parts.BaseColor, Uv);
		Surface.Color = Graph.Product(Texture, Graph.AddVector(SLMaterialParams::Color, Look.Color));
		Surface.Alpha = FSLPin(Texture.Node, AlphaOutput);
		Surface.Orm = Graph.AddTexture(SLMaterialParams::Orm, Parts.Orm, Uv);
		Surface.Roughness = AddRoughness(Graph, Surface.Orm, Look);
		Surface.Porosity01 = Graph.AddScalar(SLMaterialParams::Porosity01, Look.Porosity01);
		AddWeathering(Graph, Parts, Surface);

		Graph.SetGroup(SpecialGroup);
		auto* const Hair = Graph.Add<UMaterialExpressionSubstrateHairBSDF>();
		if (Hair != nullptr)
		{
			Graph.Link(Hair->BaseColor, Surface.Color);
			Graph.Link(Hair->Roughness, Surface.Roughness);
			Graph.Link(Hair->Scatter, Graph.AddScalar(TEXT("Scatter01"), 0.5f));
			Graph.Link(Hair->Backlit, Graph.AddScalar(TEXT("Backlit01"), 0.5f));
		}
		ConnectSurface(Graph, Hair, Surface);
		Graph.Connect(Surface.Alpha, MP_OpacityMask);
	}

	/** Womit ein Material benutzt wird. Ohne Schalter fehlt die Variante im gepackten Spiel, jeder Schalter kostet Shader. */
	enum EUsage : uint8
	{
		NaniteMesh = 1,
		Instances = 2,
		Skeleton = 4,
		Strands = 8
	};

	struct FMaster
	{
		const TCHAR* Name;
		void (*Build)(FSLMaterialGraph& Graph, const FSLMaterialParts& Parts);
		EBlendMode Blend;
		uint8 Usage;
	};

	const FMaster Masters[] =
	{
		{ TEXT("M_Opaque"), &BuildOpaque, BLEND_Opaque, NaniteMesh | Instances | Skeleton },
		{ TEXT("M_Masked"), &BuildMasked, BLEND_Masked, NaniteMesh | Instances },
		{ TEXT("M_Glass"), &BuildGlass, BLEND_TranslucentColoredTransmittance, Skeleton },
		{ TEXT("M_CarPaint"), &BuildCarPaint, BLEND_Opaque, NaniteMesh | Skeleton },
		{ TEXT("M_Skin"), &BuildSkin, BLEND_Opaque, Skeleton },
		{ TEXT("M_Cloth"), &BuildCloth, BLEND_Opaque, Skeleton },
		{ TEXT("M_Foliage"), &BuildFoliage, BLEND_Masked, NaniteMesh | Instances },
		{ TEXT("M_Landscape"), &BuildLandscape, BLEND_Opaque, NaniteMesh },
		{ TEXT("M_Decal"), &BuildDecal, BLEND_Translucent, 0 },
		{ TEXT("M_Emissive"), &BuildEmissive, BLEND_Opaque, NaniteMesh | Instances | Skeleton },
		{ TEXT("M_Water"), &BuildWater, BLEND_Opaque, 0 },
		{ TEXT("M_Hair"), &BuildHair, BLEND_Masked, Skeleton | Strands }
	};
	static_assert(UE_ARRAY_COUNT(Masters) <= FSLMasterMaterials::MaxCount, "Mehr als 12 Mastermaterialien: lieber Instanzen anlegen");
}

TArray<FString> FSLMasterMaterials::GetNames()
{
	TArray<FString> Names;
	for (const FMaster& Master : Masters)
	{
		Names.Add(Master.Name);
	}
	return Names;
}

bool FSLMasterMaterials::Build(UMaterial& Material, const FString& Name, const FSLMaterialParts& Parts)
{
	const FMaster* Master = nullptr;
	for (const FMaster& Candidate : Masters)
	{
		Master = Name == Candidate.Name ? &Candidate : Master;
	}
	if (Master == nullptr)
	{
		UE_LOG(LogSLEditor, Error, TEXT("Kein Mastermaterial mit dem Namen %s"), *Name);
		return false;
	}

	const bool bDecal = Master->Build == &BuildDecal;
	Material.MaterialDomain = bDecal ? MD_DeferredDecal : MD_Surface;
	Material.BlendMode = Master->Blend;
	// Ausgeschnittenes ist dünn und von beiden Seiten zu sehen.
	Material.TwoSided = Master->Blend == BLEND_Masked;
	Material.TranslucencyLightingMode = TLM_SurfacePerPixelLighting;
	Material.bUsedWithNanite = (Master->Usage & NaniteMesh) != 0;
	Material.bUsedWithInstancedStaticMeshes = (Master->Usage & Instances) != 0;
	Material.bUsedWithSkeletalMesh = (Master->Usage & Skeleton) != 0;
	Material.bUsedWithMorphTargets = (Master->Usage & Skeleton) != 0;
	Material.bUsedWithHairStrands = (Master->Usage & Strands) != 0;

	FSLMaterialGraph Graph(Material);
	Master->Build(Graph, Parts);
	const bool bComplete = Graph.Finish();
	Material.PostEditChange();
	return bComplete;
}
