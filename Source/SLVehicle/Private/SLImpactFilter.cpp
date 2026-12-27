#include "SLImpactFilter.h"

namespace
{
	/** So lange gilt dieselbe Berührung als ein Aufprall. */
	constexpr double RepeatSec = 0.5;

	/** Ein so viel stärkerer Schlag zählt trotzdem, z. B. wenn ein Auto erst streift und dann voll trifft. */
	constexpr double StrongerFactor = 1.5;
}

bool FSLImpactFilter::Accept(const UObject* Other, double SpeedKmh, double TimeSec)
{
	if (SpeedKmh < MinSpeedKmh)
	{
		return false;
	}
	for (TMap<FObjectKey, FImpact>::TIterator It = Recent.CreateIterator(); It; ++It)
	{
		if (TimeSec - It.Value().TimeSec >= RepeatSec)
		{
			It.RemoveCurrent();
		}
	}
	FImpact* const Last = Recent.Find(FObjectKey(Other));
	if (Last != nullptr && SpeedKmh < Last->SpeedKmh * StrongerFactor)
	{
		return false;
	}
	Recent.Add(FObjectKey(Other), FImpact{ TimeSec, SpeedKmh });
	return true;
}
