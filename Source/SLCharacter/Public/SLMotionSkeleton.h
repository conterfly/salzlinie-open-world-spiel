// Standardskelett, auf das alle Aufnahmen umgerechnet sind. Die Haltung einer Figur ist damit unabhängig von ihrem Mesh.

#pragma once

#include "CoreMinimal.h"

/** Gelenke in der Reihenfolge der Bewegungsdaten. Eltern stehen vor ihren Kindern. */
enum class ESLMotionJoint : uint8
{
	Pelvis,
	Spine1,
	Spine2,
	Spine3,
	Neck,
	Head,
	ClavicleL,
	UpperArmL,
	LowerArmL,
	HandL,
	ClavicleR,
	UpperArmR,
	LowerArmR,
	HandR,
	ThighL,
	CalfL,
	FootL,
	BallL,
	ThighR,
	CalfR,
	FootR,
	BallR,

	Count
};

/** Eine Haltung. Drehung 0 ist überall die T-Haltung mit Blick nach +X, die Arme zeigen zur Seite. */
struct FSLMotionPose
{
	static constexpr int32 JointCount = static_cast<int32>(ESLMotionJoint::Count);

	/** Gegenüber dem Elternteil, beim Becken gegenüber der Figur. */
	FQuat Local[JointCount];

	/** Ort des Beckens vom Punkt zwischen den Füßen aus, für die Beinlänge des Standardskeletts. */
	FVector PelvisCm = FVector::ZeroVector;
};

/** Dieselbe Haltung im Raum der Figur: X vorn, Y rechts, Z oben, Nullpunkt zwischen den Füßen. */
struct FSLMotionGlobals
{
	FQuat Rotation[FSLMotionPose::JointCount];
	FVector Location[FSLMotionPose::JointCount];
};

struct SLCHARACTER_API FSLMotionSkeleton
{
	static constexpr int32 SideCount = 2;

	/** Höhe des Fußgelenks über der Sohle. */
	static constexpr double AnkleCm = 8.0;

	/** Höhe des Ballens über der Sohle. */
	static constexpr double BallCm = 2.0;

	static constexpr double ThighCm = 43.0;
	static constexpr double CalfCm = 42.0;

	/** Elternteil oder INDEX_NONE. */
	static int32 GetParent(int32 Joint);

	/** Ort gegenüber dem Elternteil in der T-Haltung. */
	static const FVector& GetOffset(int32 Joint);

	/** Dasselbe Gelenk auf der anderen Seite. */
	static int32 GetMirrored(int32 Joint);

	/** Name des Knochens am MetaHuman und an den Mannequins der Engine. Fallback gilt für Skelette mit weniger Wirbeln. */
	static FName GetBoneName(int32 Joint, bool bFallback);

	static FSLMotionGlobals ToGlobals(const FSLMotionPose& Pose);

	/** Seite 0 ist links. */
	static int32 GetSide(ESLMotionJoint Left, int32 Side) { return Side == 0 ? static_cast<int32>(Left) : GetMirrored(static_cast<int32>(Left)); }
};
