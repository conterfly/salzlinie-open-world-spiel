#include "SLLightDef.h"
#include "SLNightLight.h"

namespace
{
	constexpr uint32 DelaySalt = 27;
	constexpr uint32 FlickerSalt = 271;
	constexpr uint32 FlickerStepSalt = 2711;

	/** Zustand einer flackernden Lampe wechselt so oft. */
	constexpr double FlickerStepSec = 0.07;

	/** Eine Lampe, die flackert, tut das nicht ständig: meist brennt sie, dann zuckt sie einige Male. */
	double GetFlicker01(uint32 Seed, double Sec)
	{
		constexpr double PhaseSec = 4.0;
		constexpr double RestlessShare = 0.35;
		const uint32 Phase = static_cast<uint32>(FMath::FloorToInt64(Sec / PhaseSec) & MAX_int32);
		if (FSLLampSwitch::GetRandom01(Seed + Phase, FlickerSalt) > RestlessShare)
		{
			return 1.0;
		}
		const uint32 Step = static_cast<uint32>(FMath::FloorToInt64(Sec / FlickerStepSec) & MAX_int32);
		const double Random01 = FSLLampSwitch::GetRandom01(Seed + Step, FlickerStepSalt);
		return Random01 < 0.4 ? 0.12 : Random01 < 0.6 ? 0.55 : 1.0;
	}

	/** Liegt die Stunde in der Pause von Close bis Open? Close und Open dürfen gleich sein, dann gibt es keine. */
	bool IsClosed(double Hour, double Close, double Open)
	{
		return Close <= Open ? Hour >= Close && Hour < Open : Hour >= Close || Hour < Open;
	}
}

double FSLLampSwitch::GetRandom01(uint32 Seed, uint32 Salt)
{
	constexpr uint32 StepCount = 1u << 20;
	return static_cast<double>(MurmurFinalize32(HashCombineFast(Seed, Salt)) % StepCount) / StepCount;
}

double FSLLampSwitch::GetDelay01(uint32 Seed)
{
	return GetRandom01(Seed, DelaySalt);
}

bool FSLLampSwitch::IsFlickering(const USLLightDef& Def, uint32 Seed)
{
	return GetRandom01(Seed, FlickerStepSalt) < Def.FlickerShare01;
}

uint32 FSLLampSwitch::MakeSeed(const FVector& Place)
{
	// Auf ganze Dezimeter gerundet: Kleine Rechenfehler beim Laden ändern nichts.
	constexpr double StepCm = 10.0;
	const FIntVector Cell(FMath::RoundToInt32(Place.X / StepCm), FMath::RoundToInt32(Place.Y / StepCm), FMath::RoundToInt32(Place.Z / StepCm));
	return GetTypeHash(Cell);
}

double FSLLampSwitch::GetRoomShift01(int32 Night)
{
	// Goldener Schnitt: Aufeinanderfolgende Nächte liegen weit auseinander.
	constexpr double GoldenShare = 0.6180339887;
	return FMath::Frac(Night * GoldenShare);
}

bool FSLLampSwitch::IsRoomLit(double RoomSeed, double LitShare01, double RoomShift01)
{
	return FMath::Frac(RoomSeed + RoomShift01) < LitShare01;
}

FSLLampLevel FSLLampSwitch::GetLamp(const USLLightDef& Def, const FSLLightWorld& World, uint32 Seed, double SpreadSec)
{
	// Wer nach der Uhr schaltet, schaut so oft hin. Eine Spielminute dauert 2 Sekunden.
	constexpr double ClockStepSec = 1.0;
	if (Def.Switch == ESLLightSwitch::Manual)
	{
		return { 1.0, FSLLightWorld::LongAgoSec };
	}

	const double DelaySec = SpreadSec * GetDelay01(Seed);
	FSLLampLevel Result{ 0.0, FSLLightWorld::LongAgoSec };
	double OnSec = 0.0;
	if (World.bDark)
	{
		OnSec = World.DarkSec - DelaySec;
		if (OnSec < 0.0)
		{
			return { 0.0, -OnSec };
		}
	}
	else
	{
		// Am Morgen gehen die Lampen genauso verteilt aus.
		const double LeftSec = DelaySec - World.DarkSec;
		if (LeftSec <= 0.0)
		{
			return Result;
		}
		OnSec = FSLLightWorld::LongAgoSec;
		Result.NextSec = LeftSec;
	}
	if (Def.Switch == ESLLightSwitch::Evening)
	{
		// Nicht jeder Laden schließt auf die Minute genau.
		constexpr double SpreadHour = 0.5;
		const double ShiftHour = SpreadHour * (GetRandom01(Seed, FlickerSalt) - 0.5);
		if (IsClosed(World.Hour, Def.CloseHour + ShiftHour, Def.OpenHour + ShiftHour))
		{
			return { 0.0, ClockStepSec };
		}
		Result.NextSec = FMath::Min(Result.NextSec, ClockStepSec);
	}

	if (World.bPowered && World.PowerSec < FSLLightWorld::LongAgoSec)
	{
		OnSec = FMath::Min(OnSec, World.PowerSec - Def.RestrikeSec);
		if (OnSec < 0.0)
		{
			return { 0.0, FMath::Min(Result.NextSec, -OnSec) };
		}
	}
	const double Warm01 = Def.WarmUpSec > 0.0f ? FMath::Clamp(OnSec / Def.WarmUpSec, 0.0, 1.0) : 1.0;
	Result.Level01 = FMath::Lerp(static_cast<double>(Def.StartShare01), 1.0, FMath::SmoothStep(0.0, 1.0, Warm01));
	Result.NextSec = Warm01 < 1.0 ? 0.0 : Result.NextSec;

	if (IsFlickering(Def, Seed))
	{
		Result.Level01 *= GetFlicker01(Seed, World.DarkSec);
		Result.NextSec = 0.0;
	}
	if (!World.bPowered)
	{
		Result.Level01 *= FMath::Clamp(1.0 - World.PowerSec / PowerFadeSec, 0.0, 1.0);
		Result.NextSec = Result.Level01 > 0.0 ? 0.0 : FSLLightWorld::LongAgoSec;
	}
	return Result;
}
