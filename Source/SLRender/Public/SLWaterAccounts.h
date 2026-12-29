// Vier Wasserkonten für die ganze Welt: eines im Schatten und je eines, das nur vormittags, mittags oder nachmittags Sonne bekommt.
//
// Jede Stelle mischt daraus ihren eigenen Stand nach FSLSunExposure. So trocknet der Südhang zuerst, und hinter dem Haus bleibt
// es lange nass, ohne dass die Welt je Quadratmeter etwas speichern muss.

#pragma once

#include "CoreMinimal.h"
#include "SLSunExposure.h"
#include "SLWaterBalance.h"

class SLRENDER_API FSLWaterAccounts
{
public:
	explicit FSLWaterAccounts(const USLWetnessSettings& Settings);

	/** Lässt echte Sekunden vergehen. Air gilt für offenen Boden, ToSun ist die Richtung zur Sonne. */
	void Advance(double Seconds, double RainMmH, const FSLDryingAir& Air, const FVector& ToSun);

	/** Lässt Spielstunden vergehen. Im Schatten verdunstet weniger. */
	void AdvanceSoil(double GameHours, double RainMm, double TemperatureC);

	/** Ohne Angabe gilt offener, ebener Boden. */
	double GetWet01(const FSLSunExposure& Exposure = FSLSunExposure()) const { return Mix(Exposure, [](const FSLWaterBalance& Account) { return Account.GetWet01(); }); }
	double GetFill01(const FSLSunExposure& Exposure = FSLSunExposure()) const { return Mix(Exposure, [](const FSLWaterBalance& Account) { return Account.GetFill01(); }); }
	double GetSoilMm(const FSLSunExposure& Exposure = FSLSunExposure()) const { return Mix(Exposure, [](const FSLWaterBalance& Account) { return Account.GetSoilMm(); }); }
	double GetDrought01(const FSLSunExposure& Exposure = FSLSunExposure()) const;

	/** Tiefe des Wassers über einer Senke. */
	double GetDepthCm(double HollowCm, const FSLSunExposure& Exposure = FSLSunExposure()) const { return FSLWaterBalance::GetDepthCm(HollowCm, GetFill01(Exposure)); }

	/** Schatten, Vormittag, Mittag, Nachmittag. Für das Material. */
	FLinearColor GetWetBySun() const;
	FLinearColor GetFillBySun() const;

	/** Gilt danach überall. */
	void SetWater(double Wet01, double Fill01);
	void SetSoil(double SoilMm, double Drought01);

	void Serialize(FArchive& Ar);

private:
	static constexpr int32 AccountCount = FSLSunExposure::PartCount + 1;

	/** Der Schatten verliert nur wenig. Jeder Teil des Tages nimmt so viel mehr weg, wie die Stelle dort Sonne hat. */
	double Mix(const FSLSunExposure& Exposure, TFunctionRef<double(const FSLWaterBalance&)> GetValue) const;

	/** Reihenfolge fürs Material: Schatten, vormittags, mittags, nachmittags. */
	FLinearColor Pack(TFunctionRef<double(const FSLWaterBalance&)> GetValue) const;

	/** DA_WetnessSettings, gehalten vom Besitzer. */
	const USLWetnessSettings* Settings;
	TArray<FSLWaterBalance, TInlineAllocator<AccountCount>> Accounts;
};
