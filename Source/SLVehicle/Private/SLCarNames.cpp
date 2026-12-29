#include "SLCarNames.h"
#include "ReferenceSkeleton.h"

namespace
{
	/** Näher an der Mitte sitzt weder ein Rad noch eine Tür. */
	constexpr double MinSideCm = 25.0;

	bool HasAny(const FString& Text, TConstArrayView<const TCHAR*> Words)
	{
		return Words.ContainsByPredicate([&Text](const TCHAR* Word) { return Text.Contains(Word); });
	}

	/** Gesucht wird ohne Groß- und Kleinschreibung und ohne Trennzeichen: „Wheel_Front_L“ wird „wheelfrontl“. */
	FString Simplify(FName Name)
	{
		return Name.ToString().ToLower().Replace(TEXT("_"), TEXT("")).Replace(TEXT(" "), TEXT("")).Replace(TEXT("-"), TEXT(""));
	}

	/** Seite am Ende oder Anfang des Namens: „Blinker_L“, „LeftBlinker“, „Turn_Signal_Left“. */
	bool IsOnSide(FName Name, bool bLeft)
	{
		// In „Brightness“ steckt „right“, das ist keine Seite.
		const FString Text = Name.ToString().ToLower().Replace(TEXT("bright"), TEXT(""));
		const TCHAR* const Word = bLeft ? TEXT("left") : TEXT("right");
		const TCHAR* const End = bLeft ? TEXT("_l") : TEXT("_r");
		const TCHAR* const Middle = bLeft ? TEXT("_l_") : TEXT("_r_");
		return Text.Contains(Word) || Text.EndsWith(End) || Text.Contains(Middle);
	}

	/** Erster Knochen mit einem der Wörter und ohne ein ausgeschlossenes. Eltern kommen zuerst, deshalb gewinnt das ganze Teil. */
	FName FindBone(TConstArrayView<FSLCarBone> Bones, TConstArrayView<const TCHAR*> Words, TConstArrayView<const TCHAR*> Excluded = {})
	{
		const FSLCarBone* const Found = Bones.FindByPredicate([&](const FSLCarBone& Bone)
		{
			const FString Text = Simplify(Bone.Name);
			return HasAny(Text, Words) && !HasAny(Text, Excluded);
		});
		return Found != nullptr ? Found->Name : FName();
	}

	/** Ein Knochen je Ecke, vorn links zuerst. */
	TArray<FName> FindWheels(TConstArrayView<FSLCarBone> Bones)
	{
		const TArray<const FSLCarBone*> Candidates = [&Bones]
		{
			TArray<const FSLCarBone*> Result;
			for (const FSLCarBone& Bone : Bones)
			{
				const FString Text = Simplify(Bone.Name);
				if (HasAny(Text, { TEXT("wheel"), TEXT("tire"), TEXT("tyre"), TEXT("reifen") })
					&& !HasAny(Text, { TEXT("steer"), TEXT("well"), TEXT("arch"), TEXT("spare") }) && FMath::Abs(Bone.PlaceCm.Y) > MinSideCm)
				{
					Result.Add(&Bone);
				}
			}
			return Result;
		}();
		double FrontX = -UE_DOUBLE_BIG_NUMBER;
		double RearX = UE_DOUBLE_BIG_NUMBER;
		for (const FSLCarBone* const Bone : Candidates)
		{
			FrontX = FMath::Max(FrontX, Bone->PlaceCm.X);
			RearX = FMath::Min(RearX, Bone->PlaceCm.X);
		}

		TArray<FName> Result;
		for (const double CornerX : { FrontX, RearX })
		{
			for (const double Side : { -1.0, 1.0 })
			{
				const FSLCarBone* const* const Found = Candidates.FindByPredicate([&](const FSLCarBone* Bone)
				{
					const bool bFront = FMath::Abs(Bone->PlaceCm.X - FrontX) < FMath::Abs(Bone->PlaceCm.X - RearX);
					return Bone->PlaceCm.Y * Side > 0.0 && bFront == (CornerX == FrontX);
				});
				Result.Add(Found != nullptr ? (*Found)->Name : FName());
			}
		}
		return Result;
	}

	/** Zu jeder Tür der nächste passende Knochen auf ihrer Seite. */
	TArray<FName> FindAtDoors(TConstArrayView<FSLCarBone> Bones, TConstArrayView<FVector> DoorPlaces, TConstArrayView<const TCHAR*> Words, TConstArrayView<const TCHAR*> Excluded)
	{
		/** Weiter weg vom Scharnier gehört ein Knochen zu einer anderen Tür. Hintere Türen sind oft gut 1 m weiter hinten. */
		constexpr double MaxAwayCm = 75.0;
		TArray<FName> Result;
		for (const FVector& Door : DoorPlaces)
		{
			const FSLCarBone* Nearest = nullptr;
			double NearestCm = MaxAwayCm;
			for (const FSLCarBone& Bone : Bones)
			{
				const FString Text = Simplify(Bone.Name);
				const double AwayCm = FMath::Abs(Bone.PlaceCm.X - Door.X);
				if (HasAny(Text, Words) && !HasAny(Text, Excluded) && Bone.PlaceCm.Y * Door.Y > 0.0
					&& FMath::Abs(Bone.PlaceCm.Y) > MinSideCm && AwayCm < NearestCm && !Result.Contains(Bone.Name))
				{
					Nearest = &Bone;
					NearestCm = AwayCm;
				}
			}
			Result.Add(Nearest != nullptr ? Nearest->Name : FName());
		}
		return Result;
	}

	void FillEmpty(TArray<FName>& List, TConstArrayView<FName> Names, TFunctionRef<bool(const FString& Text, FName Name)> Matches)
	{
		if (!List.IsEmpty())
		{
			return;
		}
		for (const FName Name : Names)
		{
			if (Matches(Simplify(Name), Name))
			{
				List.AddUnique(Name);
			}
		}
	}
}

TArray<FSLCarBone> FSLCarNames::ReadBones(const FReferenceSkeleton& Skeleton, double MeshTurnDeg)
{
	const TArray<FTransform>& Pose = Skeleton.GetRefBonePose();
	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(MeshTurnDeg));
	TArray<FTransform> Places;
	TArray<FSLCarBone> Bones;
	for (int32 Index = 0; Index < Pose.Num(); ++Index)
	{
		// Eltern stehen im Skelett immer vor ihren Kindern.
		const int32 Parent = Skeleton.GetParentIndex(Index);
		Places.Add(Parent != INDEX_NONE ? Pose[Index] * Places[Parent] : Pose[Index]);
		Bones.Add({ Skeleton.GetBoneName(Index), Turn.RotateVector(Places[Index].GetLocation()) });
	}
	return Bones;
}

FSLCarBones FSLCarNames::FindBones(TConstArrayView<FSLCarBone> Bones, const FSLCarBones& Wanted, TConstArrayView<FVector> DoorPlaces)
{
	FSLCarBones Result = Wanted;
	if (Result.Wheels.IsEmpty())
	{
		Result.Wheels = FindWheels(Bones);
	}
	if (Result.Doors.IsEmpty())
	{
		Result.Doors = FindAtDoors(Bones, DoorPlaces, { TEXT("door"), TEXT("tuer") }, { TEXT("handle"), TEXT("window"), TEXT("glass"), TEXT("mirror"), TEXT("fuel"), TEXT("gas") });
	}
	if (Result.Windows.IsEmpty())
	{
		Result.Windows = FindAtDoors(Bones, DoorPlaces, { TEXT("window"), TEXT("glass"), TEXT("scheibe") }, { TEXT("windshield"), TEXT("mirror") });
	}
	Result.Hood = !Result.Hood.IsNone() ? Result.Hood : FindBone(Bones, { TEXT("hood"), TEXT("bonnet"), TEXT("haube") });
	Result.Trunk = !Result.Trunk.IsNone() ? Result.Trunk
		: FindBone(Bones, { TEXT("trunk"), TEXT("tailgate"), TEXT("liftgate"), TEXT("hatch"), TEXT("bootlid"), TEXT("decklid"), TEXT("kofferraum") }, { TEXT("handle") });
	Result.SteeringWheel = !Result.SteeringWheel.IsNone() ? Result.SteeringWheel : FindBone(Bones, { TEXT("steeringwheel"), TEXT("steering"), TEXT("lenkrad") }, { TEXT("column"), TEXT("knuckle") });
	Result.SpeedNeedle = !Result.SpeedNeedle.IsNone() ? Result.SpeedNeedle : FindBone(Bones, { TEXT("speedo"), TEXT("needlespeed"), TEXT("speedneedle") });
	Result.RpmNeedle = !Result.RpmNeedle.IsNone() ? Result.RpmNeedle : FindBone(Bones, { TEXT("tacho"), TEXT("rpm"), TEXT("needlerev"), TEXT("revneedle") });
	Result.FuelNeedle = !Result.FuelNeedle.IsNone() ? Result.FuelNeedle : FindBone(Bones, { TEXT("fuelneedle"), TEXT("needlefuel"), TEXT("fuelgauge") });
	return Result;
}

FSLCarParams FSLCarNames::FindParams(TConstArrayView<FName> Scalars, TConstArrayView<FName> Colors, const FSLCarParams& Wanted)
{
	// Einstellungen wie „BrakeLightColorIntensity“ dürfen dabei sein, reine Formgrößen nicht.
	const auto IsLamp = [](const FString& Text) { return !HasAny(Text, { TEXT("rough"), TEXT("metal"), TEXT("tiling"), TEXT("scale"), TEXT("uv"), TEXT("disc"), TEXT("disk"), TEXT("normal") }); };
	const auto IsBlinker = [&IsLamp](const FString& Text)
	{
		return IsLamp(Text) && HasAny(Text, { TEXT("blink"), TEXT("turnsignal"), TEXT("turnlight"), TEXT("indicator"), TEXT("signalleft"), TEXT("signalright") });
	};

	FSLCarParams Result = Wanted;
	FillEmpty(Result.HeadLight, Scalars, [&](const FString& Text, FName) { return IsLamp(Text) && HasAny(Text, { TEXT("headlight"), TEXT("headlamp"), TEXT("frontlight"), TEXT("lowbeam") }); });
	FillEmpty(Result.TailLight, Scalars, [&](const FString& Text, FName) { return IsLamp(Text) && HasAny(Text, { TEXT("taillight"), TEXT("taillamp"), TEXT("rearlight"), TEXT("backlight") }); });
	FillEmpty(Result.BrakeLight, Scalars, [&](const FString& Text, FName) { return IsLamp(Text) && HasAny(Text, { TEXT("brake"), TEXT("stoplight") }); });
	FillEmpty(Result.LeftBlinker, Scalars, [&](const FString& Text, FName Name) { return IsBlinker(Text) && IsOnSide(Name, true); });
	FillEmpty(Result.RightBlinker, Scalars, [&](const FString& Text, FName Name) { return IsBlinker(Text) && IsOnSide(Name, false); });
	FillEmpty(Result.ReverseLight, Scalars, [&](const FString& Text, FName) { return IsLamp(Text) && HasAny(Text, { TEXT("reverse"), TEXT("backuplight") }); });
	FillEmpty(Result.Speed, Scalars, [](const FString& Text, FName) { return HasAny(Text, { TEXT("speedo"), TEXT("speedkmh"), TEXT("gaugespeed"), TEXT("speedgauge") }); });
	FillEmpty(Result.Rpm, Scalars, [](const FString& Text, FName) { return HasAny(Text, { TEXT("rpm"), TEXT("tacho") }); });
	FillEmpty(Result.Fuel, Scalars, [](const FString& Text, FName) { return HasAny(Text, { TEXT("fuel") }); });
	FillEmpty(Result.Dirt, Scalars, [](const FString& Text, FName) { return HasAny(Text, { TEXT("dirtamount"), TEXT("dirtiness"), TEXT("dirtintensity"), TEXT("dustamount"), TEXT("dustintensity") }) || Text == TEXT("dirt") || Text == TEXT("dust"); });
	FillEmpty(Result.Paint, Colors, [](const FString& Text, FName) { return HasAny(Text, { TEXT("paintcolor"), TEXT("colorpaint"), TEXT("carcolor"), TEXT("bodycolor"), TEXT("carpaint") }); });
	return Result;
}
