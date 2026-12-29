// Konsolenbefehle sl.Power.Off, sl.Power.On, sl.Power.Status und sl.Light.Fill.

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "SLLampComponent.h"
#include "SLLog.h"
#include "SLNightLightSettings.h"
#include "SLNightLightSubsystem.h"

namespace
{
	USLNightLightSubsystem* FindNightLight(UWorld* World)
	{
		USLNightLightSubsystem* const Lights = World != nullptr ? World->GetSubsystem<USLNightLightSubsystem>() : nullptr;
		if (Lights == nullptr)
		{
			UE_LOG(LogSLRender, Error, TEXT("Das Stromnetz gibt es nur im Spiel. Zuerst Play druecken"));
		}
		return Lights;
	}

	void SwitchPower(const TArray<FString>& Args, UWorld* World, bool bOn)
	{
		USLNightLightSubsystem* const Lights = FindNightLight(World);
		if (Lights == nullptr)
		{
			return;
		}
		if (Args.Num() != 1 || !Lights->SetPower(FName(*Args[0]), bOn))
		{
			TArray<FString> Names;
			for (const FName Group : Lights->GetGroupNames())
			{
				Names.Add(Group.ToString());
			}
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf: sl.Power.%s <Viertel>. Hier gibt es: %s"), bOn ? TEXT("On") : TEXT("Off"), *FString::Join(Names, TEXT(", ")));
			return;
		}
		UE_LOG(LogSLRender, Display, TEXT("%s: Strom %s, %d Lichter"), *Args[0], bOn ? TEXT("an") : TEXT("aus"), Lights->GetLightCount(FName(*Args[0])));
	}

	void RunPowerOff(const TArray<FString>& Args, UWorld* World)
	{
		SwitchPower(Args, World, /*bOn*/ false);
	}

	void RunPowerOn(const TArray<FString>& Args, UWorld* World)
	{
		SwitchPower(Args, World, /*bOn*/ true);
	}

	void RunPowerStatus(UWorld* World)
	{
		if (const USLNightLightSubsystem* const Lights = FindNightLight(World))
		{
			UE_LOG(LogSLRender, Display, TEXT("Laternen %s"), Lights->IsDark() ? TEXT("an") : TEXT("aus"));
			for (const FName Group : Lights->GetGroupNames())
			{
				UE_LOG(LogSLRender, Display, TEXT("%s: Strom %s, %d Lichter geladen"), *Group.ToString(), Lights->IsGroupPowered(Group) ? TEXT("an") : TEXT("aus"), Lights->GetLightCount(Group));
			}
		}
	}

	/** Viele Lampen vor der Kamera, um die Grafikkarte zu messen. Sie brennen immer und verschwinden mit dem Ende des Spiels. */
	void RunLightFill(const TArray<FString>& Args, UWorld* World)
	{
		constexpr int32 MaxCount = 4000;
		const int32 Count = Args.Num() == 1 && Args[0].IsNumeric() ? FCString::Atoi(*Args[0]) : 0;
		const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		const USLLightDef* const Light = USLNightLightSubsystem::LoadSettings().ShopLight;
		if (Count < 1 || Count > MaxCount || Player == nullptr || Light == nullptr)
		{
			UE_LOG(LogSLRender, Warning, TEXT("Aufruf im Spiel: sl.Light.Fill 1000, hoechstens %d. Braucht DA_NightLightSettings"), MaxCount);
			return;
		}
		FVector View;
		FRotator Rotation;
		Player->GetPlayerViewPoint(View, Rotation);
		const FTransform Front(FRotator(0.0, Rotation.Yaw, 0.0), View);
		AActor* const Holder = World->SpawnActor<AActor>();
		if (Holder == nullptr)
		{
			return;
		}
		USceneComponent* const Root = NewObject<USceneComponent>(Holder);
		Holder->SetRootComponent(Root);
		Root->RegisterComponent();
		constexpr double StepCm = 500.0;
		constexpr double HeightCm = 200.0;
		const int32 ColumnCount = FMath::CeilToInt32(FMath::Sqrt(static_cast<double>(Count)));
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FVector Place((1.0 + Index / ColumnCount) * StepCm, (Index % ColumnCount - ColumnCount / 2.0) * StepCm, HeightCm);
			USLLampComponent* const Lamp = NewObject<USLLampComponent>(Holder);
			Lamp->SetupAttachment(Root);
			Lamp->SetRelativeTransform(FTransform(FRotator(-90.0, 0.0, 0.0), Front.TransformPosition(Place)));
			Lamp->SetLightDef(Light);
			Lamp->RegisterComponent();
		}
		UE_LOG(LogSLRender, Display, TEXT("%d Lampen vor der Kamera"), Count);
	}

	const FAutoConsoleCommandWithWorldAndArgs LightFillCommand(
		TEXT("sl.Light.Fill"),
		TEXT("Haengt so viele Lampen vor die Kamera, um MegaLights zu messen, z. B. sl.Light.Fill 1000"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunLightFill));

	const FAutoConsoleCommandWithWorldAndArgs PowerOffCommand(
		TEXT("sl.Power.Off"),
		TEXT("Schaltet einem Viertel den Strom ab, z. B. sl.Power.Off PortHalden_03"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPowerOff));

	const FAutoConsoleCommandWithWorldAndArgs PowerOnCommand(
		TEXT("sl.Power.On"),
		TEXT("Schaltet einem Viertel den Strom wieder ein, z. B. sl.Power.On PortHalden_03"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPowerOn));

	const FAutoConsoleCommandWithWorld PowerStatusCommand(
		TEXT("sl.Power.Status"),
		TEXT("Schreibt alle Viertel mit Strom und Lichtern ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunPowerStatus));
}

#endif
