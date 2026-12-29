#include "SLWaterAccounts.h"

#include "SLWetnessSettings.h"

namespace
{
	/** Anteil der Verdunstung im Schatten. Der Rest kommt von der Sonne, das meiste davon mittags. */
	constexpr double ShadeLossShare = 0.5;
	constexpr double SunLossShares[FSLSunExposure::PartCount] = { 0.12, 0.26, 0.12 };
}

FSLWaterAccounts::FSLWaterAccounts(const USLWetnessSettings& InSettings)
	: Settings(&InSettings)
{
	Accounts.Init(FSLWaterBalance(InSettings), AccountCount);
}

void FSLWaterAccounts::Advance(double Seconds, double RainMmH, const FSLDryingAir& Air, const FVector& ToSun)
{
	// Im Schatten kommt höchstens so viel Licht an wie unter Wolken.
	const double ShadeLux = FMath::Min(Air.GroundLux, static_cast<double>(Settings->OvercastLx));
	const FSLSunExposure Now = FSLSunExposure::FromSun(ToSun);
	const double SunShares[AccountCount] = { 0.0, Now.Morning, Now.Noon, Now.Evening };
	for (int32 Index = 0; Index < AccountCount; ++Index)
	{
		FSLDryingAir Here = Air;
		Here.GroundLux = FMath::Lerp(ShadeLux, Air.GroundLux, SunShares[Index]);
		Accounts[Index].Advance(Seconds, RainMmH, Here);
	}
	// Ist es sogar im Schatten trocken, gibt es nichts mehr zu mischen.
	if (Accounts[0].GetWet01() <= 0.0 && Accounts[0].GetFill01() <= 0.0)
	{
		SetWater(0.0, 0.0);
	}
}

void FSLWaterAccounts::AdvanceSoil(double GameHours, double RainMm, double TemperatureC)
{
	Accounts[0].AdvanceSoil(GameHours, RainMm, TemperatureC, ShadeLossShare);
	for (int32 Part = 0; Part < FSLSunExposure::PartCount; ++Part)
	{
		Accounts[Part + 1].AdvanceSoil(GameHours, RainMm, TemperatureC, ShadeLossShare + SunLossShares[Part]);
	}
}

double FSLWaterAccounts::Mix(const FSLSunExposure& Exposure, TFunctionRef<double(const FSLWaterBalance&)> GetValue) const
{
	// Die sonnigen Konten dürfen unter 0 liegen. Nur so ist eine Stelle mit halber Sonne nach der halben Zeit trocken.
	const double Shade = FMath::Max(GetValue(Accounts[0]), 0.0);
	const FSLSunExposure Lost = { Shade - GetValue(Accounts[1]), Shade - GetValue(Accounts[2]), Shade - GetValue(Accounts[3]) };
	return FMath::Max(Shade - Exposure.Dot(Lost), 0.0);
}

double FSLWaterAccounts::GetDrought01(const FSLSunExposure& Exposure) const
{
	return FMath::Clamp(Mix(Exposure, [](const FSLWaterBalance& Account) { return Account.GetDrought01(); }), 0.0, 1.0);
}

FLinearColor FSLWaterAccounts::Pack(TFunctionRef<double(const FSLWaterBalance&)> GetValue) const
{
	// Im Schatten zählt nur, was da ist. Die anderen drei brauchen ihren Vorsprung, siehe Mix.
	return FLinearColor(
		static_cast<float>(FMath::Max(GetValue(Accounts[0]), 0.0)),
		static_cast<float>(GetValue(Accounts[1])),
		static_cast<float>(GetValue(Accounts[2])),
		static_cast<float>(GetValue(Accounts[3])));
}

FLinearColor FSLWaterAccounts::GetWetBySun() const
{
	return Pack([](const FSLWaterBalance& Account) { return Account.GetWet01(); });
}

FLinearColor FSLWaterAccounts::GetFillBySun() const
{
	return Pack([](const FSLWaterBalance& Account) { return Account.GetFill01(); });
}

void FSLWaterAccounts::SetWater(double Wet01, double Fill01)
{
	for (FSLWaterBalance& Account : Accounts)
	{
		Account.SetWater(Wet01, Fill01);
	}
}

void FSLWaterAccounts::SetSoil(double SoilMm, double Drought01)
{
	for (FSLWaterBalance& Account : Accounts)
	{
		Account.SetSoil(SoilMm, Drought01);
	}
}

void FSLWaterAccounts::Serialize(FArchive& Ar)
{
	for (FSLWaterBalance& Account : Accounts)
	{
		Account.Serialize(Ar);
	}
}
