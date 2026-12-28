#include "SLWeatherValues.h"

FSLWeatherValues FSLWeatherValues::Blend(const FSLWeatherValues& From, const FSLWeatherValues& To, double Alpha01)
{
	const float Alpha = static_cast<float>(FMath::Clamp(Alpha01, 0.0, 1.0));
	const auto LerpRatio = [Alpha](float A, float B)
	{
		return FMath::Exp(FMath::Lerp(FMath::Loge(FMath::Max(A, UE_KINDA_SMALL_NUMBER)), FMath::Loge(FMath::Max(B, UE_KINDA_SMALL_NUMBER)), Alpha));
	};
	FSLWeatherValues Mixed;
	Mixed.RainMmH = FMath::Lerp(From.RainMmH, To.RainMmH, Alpha);
	Mixed.WindMs = FMath::Lerp(From.WindMs, To.WindMs, Alpha);
	Mixed.SightM = LerpRatio(From.SightM, To.SightM);
	Mixed.FogFalloffFactor = LerpRatio(From.FogFalloffFactor, To.FogFalloffFactor);
	Mixed.AirColor = FMath::Lerp(From.AirColor, To.AirColor, Alpha);
	Mixed.OffsetC = FMath::Lerp(From.OffsetC, To.OffsetC, Alpha);
	Mixed.Dust01 = FMath::Lerp(From.Dust01, To.Dust01, Alpha);
	Mixed.Storm01 = FMath::Lerp(From.Storm01, To.Storm01, Alpha);
	return Mixed;
}

void FSLWeatherValues::Serialize(FArchive& Ar)
{
	Ar << RainMmH << WindMs << SightM << FogFalloffFactor << AirColor << OffsetC << Dust01 << Storm01;
}
