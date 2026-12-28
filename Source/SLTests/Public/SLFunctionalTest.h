// Funktionstest in einer Testkarte L_Test_<Nr>: feste Uhrzeit, festes Wetter, fester Zufallswert, Zeitgrenze und Messwerte.
//
// Neue Testkarte: L_Test_Template kopieren, Blueprint von dieser Klasse anlegen, „Only Check Map“ ausschalten und im Ereignis
// „Start Test“ den Ablauf bauen. Er endet mit „Finish Test“.

#pragma once

#include "CoreMinimal.h"
#include "FunctionalTest.h"
#include "SLTypes.h"

#include "SLFunctionalTest.generated.h"

class FSLMeasureFile;

UCLASS(Blueprintable)
class SLTESTS_API ASLFunctionalTest : public AFunctionalTest
{
	GENERATED_BODY()

public:
	/** Testkarten sind klein und müssen schnell laden. */
	static constexpr double MaxMapLoadSec = 10.0;

	ASLFunctionalTest();

	/** Hält einen Messwert fest: im Testbericht und in Saved/Messwerte. Außerhalb der Grenzen schlägt der Test am Ende fehl. */
	UFUNCTION(BlueprintCallable, Category = "SL|Test")
	void AddMeasurement(const FString& What, float Value, const FString& Unit, float Min, float Max);

	virtual void PrepareTest() override;
	virtual void StartTest() override;
	virtual void FinishTest(EFunctionalTestResult TestResult, const FString& Message) override;

protected:
	/** Wartet, bis Shader, Texturen und die Umgebung des Tests bereit sind. */
	virtual bool IsReady_Implementation() override;

	/** Spielzeit zu Beginn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Test", meta = (ClampMin = "0", ClampMax = "23.99", Units = "Hours"))
	float StartHour = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Test")
	ESLWeather Weather = ESLWeather::Clear;

	/** Fester Zufallswert, damit jeder Lauf gleich abläuft. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Test", meta = (ClampMin = "0", ClampMax = "1000000"))
	int32 SeedNumber = 8;

	/** Endet nach der Prüfung der Karte: Boden unter dem Test, Licht und Ladezeit. Aus, sobald die Karte einen eigenen Ablauf hat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Test")
	bool bOnlyCheckMap = true;

private:
	void CheckMap();

	TSharedPtr<FSLMeasureFile> Measurements;
	int32 OutOfRangeCount = 0;
};
