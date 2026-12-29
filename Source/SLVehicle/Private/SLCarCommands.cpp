// Konsolenbefehle zum Prüfen der Autos (042).
//
//   sl.Car.Spawn Salto_GT    ein Auto dieses Modells vor den Spieler stellen
//   sl.Car.All 1             alle Modelle nebeneinander aufstellen, Zahl der Reihen von 1 bis 8
//   sl.Car.Check             erkannte Räder, Türen, Lampen und Anzeigen aller Autos ins Log
//   sl.Car.Open 1            Türen, Klappen und Scheiben des nächsten Autos öffnen, 0 schließen
//   sl.Car.Fuel 5            so viele Liter in den Tank des nächsten Autos
//   sl.Car.Blink 3           0 aus, 1 links, 2 rechts, 3 Warnblinker
//   sl.Car.Dirt 100          Schmutz des nächsten Autos in Prozent

#include "CoreMinimal.h"

#if WITH_SL_DEBUG

#include "Debug/SLDebugPresets.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#include "SLCar.h"
#include "SLCarLightsComponent.h"
#include "SLCarLookComponent.h"
#include "SLCarModel.h"
#include "SLCarNames.h"
#include "SLFuelComponent.h"
#include "SLLog.h"
#include "SLSeatLayout.h"
#include "SLVehicleSeatComponent.h"
#include "UObject/SoftObjectPath.h"

namespace
{
	const TCHAR* const CarNames[] = {
		TEXT("Halden_Kiesel"),
		TEXT("Salto_Mino"),
		TEXT("Brasa_Corrente"),
		TEXT("Halden_Kontor"),
		TEXT("Nordkai_Lotse"),
		TEXT("Brasa_Cumbre"),
		TEXT("Nordkai_Frachter"),
		TEXT("Halden_Packer"),
		TEXT("Salto_GT"),
		TEXT("Brasa_Fulgor")
	};

	/** So weit vor dem Spieler steht das erste Auto. */
	constexpr double FirstRowCm = 800.0;
	constexpr int32 MaxCarRows = 8;

	const APawn* FindViewer(UWorld* World)
	{
		const APlayerController* const Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		const APawn* const Pawn = Player != nullptr ? Player->GetPawn() : nullptr;
		if (Pawn == nullptr)
		{
			UE_LOG(LogSLVehicle, Error, TEXT("Kein Spieler. Erst Play druecken"));
		}
		return Pawn;
	}

	/** Das eigene Auto, sonst das nächste. */
	ASLCar* FindNearestCar(UWorld* World)
	{
		const APawn* const Viewer = FindViewer(World);
		if (Viewer == nullptr)
		{
			return nullptr;
		}
		ASLCar* Nearest = nullptr;
		for (TActorIterator<ASLCar> It(World); It; ++It)
		{
			if (Nearest == nullptr || Viewer->GetSquaredDistanceTo(*It) < Viewer->GetSquaredDistanceTo(Nearest))
			{
				Nearest = *It;
			}
		}
		if (Nearest == nullptr)
		{
			UE_LOG(LogSLVehicle, Error, TEXT("Kein Auto da. Erst sl.Car.All"));
		}
		return Nearest;
	}

	/** Zahl im erlaubten Bereich. Leer mit Warnung, wenn sie fehlt oder nicht passt. */
	TOptional<double> ReadNumber(const TArray<FString>& Args, double Min, double Max, const TCHAR* Usage)
	{
		if (Args.Num() == 1 && Args[0].IsNumeric())
		{
			const double Value = FCString::Atod(*Args[0]);
			if (Value >= Min && Value <= Max)
			{
				return Value;
			}
		}
		UE_LOG(LogSLVehicle, Warning, TEXT("%s"), Usage);
		return {};
	}

	void SpawnModel(UWorld& World, const FString& Name, const FVector& Place, const FRotator& Rotation)
	{
		const FString Path = FString::Printf(TEXT("/Game/SL/Vehicle/042_Autos/BP_Car_%s.BP_Car_%s_C"), *Name, *Name);
		UClass* const Class = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)) ? FSoftClassPath(Path).TryLoadClass<ASLCar>() : nullptr;
		if (Class == nullptr)
		{
			UE_LOG(LogSLVehicle, Error, TEXT("BP_Car_%s fehlt. Erst Pruefen.bat laufen lassen"), *Name);
			return;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ASLCar* const Car = World.SpawnActor<ASLCar>(Class, Place, Rotation, Params))
		{
			Car->PlaceAt(Place, Rotation);
		}
	}

	/** Straße vor dem Spieler. */
	FVector FindRoadAhead(const APawn& Viewer, const FRotator& Yaw, double AheadCm, double SideCm)
	{
		const FVector Place = Viewer.GetActorLocation() + Yaw.RotateVector(FVector(AheadCm, SideCm, 0.0));
		FHitResult Hit;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLCarSpawn), false, &Viewer);
		const bool bFound = Viewer.GetWorld()->LineTraceSingleByChannel(Hit, Place + FVector(0.0, 0.0, 500.0), Place - FVector(0.0, 0.0, 2000.0), ECC_Visibility, Params);
		return bFound ? Hit.ImpactPoint : Place - FVector(0.0, 0.0, Viewer.GetDefaultHalfHeight());
	}

	void RunCarSpawn(const TArray<FString>& Args, UWorld* World)
	{
		const FString* const Name = Args.Num() == 1 ? &Args[0] : nullptr;
		const bool bKnown = Name != nullptr && MakeArrayView(CarNames).ContainsByPredicate([Name](const TCHAR* Known) { return *Name == Known; });
		if (!bKnown)
		{
			UE_LOG(LogSLVehicle, Warning, TEXT("sl.Car.Spawn braucht ein Modell, z. B. Salto_GT. Alle stehen in SourceData/042_Autos/SLCarModel.csv"));
			return;
		}
		if (const APawn* const Viewer = FindViewer(World))
		{
			const FRotator Yaw(0.0, Viewer->GetControlRotation().Yaw, 0.0);
			SpawnModel(*World, *Name, FindRoadAhead(*Viewer, Yaw, FirstRowCm, 0.0), Yaw);
		}
	}

	void RunCarAll(const TArray<FString>& Args, UWorld* World)
	{
		const TOptional<double> Rows = Args.IsEmpty() ? TOptional<double>(1.0) : ReadNumber(Args, 1.0, MaxCarRows, TEXT("sl.Car.All braucht die Zahl der Reihen von 1 bis 8"));
		const APawn* const Viewer = Rows.IsSet() ? FindViewer(World) : nullptr;
		if (Viewer == nullptr)
		{
			return;
		}
		constexpr double SideStepCm = 400.0;
		constexpr double RowStepCm = 900.0;
		const FRotator Yaw(0.0, Viewer->GetControlRotation().Yaw, 0.0);
		const int32 Count = UE_ARRAY_COUNT(CarNames);
		for (int32 Row = 0; Row < FMath::FloorToInt32(*Rows); ++Row)
		{
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const double SideCm = (Index - (Count - 1) / 2.0) * SideStepCm;
				SpawnModel(*World, CarNames[Index], FindRoadAhead(*Viewer, Yaw, FirstRowCm + Row * RowStepCm, SideCm), Yaw);
			}
		}
	}

	FString JoinNames(const TArray<FName>& Names)
	{
		return Names.IsEmpty() ? FString(TEXT("-")) : FString::JoinBy(Names, TEXT(", "), [](FName Name) { return Name.IsNone() ? FString(TEXT("fehlt")) : Name.ToString(); });
	}

	void RunCarCheck(UWorld* World)
	{
		if (World == nullptr)
		{
			return;
		}
		for (TActorIterator<ASLCar> It(World); It; ++It)
		{
			const USLCarModel* const Model = It->GetModel();
			if (Model == nullptr || Model->Mesh == nullptr)
			{
				UE_LOG(LogSLVehicle, Warning, TEXT("%s: noch kein Automodell eingetragen"), *It->GetName());
				continue;
			}
			const FSLCarBones& Bones = It->GetBones();
			const FSLCarParams& Params = It->GetParams();
			UE_LOG(LogSLVehicle, Display, TEXT("%s mit %s"), *Model->GetName(), *Model->Mesh->GetName());
			UE_LOG(LogSLVehicle, Display, TEXT("  Raeder: %s | Tueren: %s | Scheiben: %s"), *JoinNames(Bones.Wheels), *JoinNames(Bones.Doors), *JoinNames(Bones.Windows));
			UE_LOG(LogSLVehicle, Display, TEXT("  Haube, Kofferraum, Lenkrad: %s | Nadeln: %s"), *JoinNames({ Bones.Hood, Bones.Trunk, Bones.SteeringWheel }),
				*JoinNames({ Bones.SpeedNeedle, Bones.RpmNeedle, Bones.FuelNeedle }));
			UE_LOG(LogSLVehicle, Display, TEXT("  Licht vorn: %s | hinten: %s | Bremse: %s | Blinker: %s / %s | Rueckfahrt: %s"), *JoinNames(Params.HeadLight), *JoinNames(Params.TailLight),
				*JoinNames(Params.BrakeLight), *JoinNames(Params.LeftBlinker), *JoinNames(Params.RightBlinker), *JoinNames(Params.ReverseLight));
			UE_LOG(LogSLVehicle, Display, TEXT("  Lack: %s | Schmutz: %s | Anzeigen: %s, %s, %s"), *JoinNames(Params.Paint), *JoinNames(Params.Dirt), *JoinNames(Params.Speed), *JoinNames(Params.Rpm),
				*JoinNames(Params.Fuel));
			TArray<FName> All;
			for (const FSLCarBone& Bone : FSLCarNames::ReadBones(Model->Mesh->GetRefSkeleton(), Model->MeshTurnDeg))
			{
				All.Add(Bone.Name);
			}
			UE_LOG(LogSLVehicle, Display, TEXT("  Alle Knochen: %s"), *JoinNames(All));
		}
	}

	void RunCarOpen(const TArray<FString>& Args, UWorld* World)
	{
		const TOptional<double> Value = ReadNumber(Args, 0.0, 1.0, TEXT("sl.Car.Open braucht 1 (auf) oder 0 (zu)"));
		ASLCar* const Car = Value.IsSet() ? FindNearestCar(World) : nullptr;
		if (Car == nullptr)
		{
			return;
		}
		const bool bOpen = *Value != 0.0;
		USLCarPartsComponent& Parts = Car->GetParts();
		Parts.SetLidOpen(ESLCarLid::Hood, bOpen);
		Parts.SetLidOpen(ESLCarLid::Trunk, bOpen);
		const USLSeatLayout& Layout = Car->GetSeats()->GetLayout();
		for (int32 Door = 0; Door < Layout.Doors.Num(); ++Door)
		{
			Car->GetSeats()->SetDoorDeg(Door, bOpen ? Layout.MaxDoorDeg : 0.0);
			Parts.SetWindow(Door, bOpen ? ESLCarWindow::Open : ESLCarWindow::Closed);
		}
	}

	void RunCarFuel(const TArray<FString>& Args, UWorld* World)
	{
		const TOptional<double> Value = ReadNumber(Args, 0.0, 500.0, TEXT("sl.Car.Fuel braucht Liter von 0 bis 500"));
		if (ASLCar* const Car = Value.IsSet() ? FindNearestCar(World) : nullptr)
		{
			Car->GetFuel().SetLiters(*Value);
			UE_LOG(LogSLVehicle, Display, TEXT("%s: %.1f von %.0f l im Tank"), *Car->GetName(), Car->GetFuel().GetLiters(), Car->GetFuel().GetTankL());
		}
	}

	void RunCarBlink(const TArray<FString>& Args, UWorld* World)
	{
		const TOptional<double> Value = ReadNumber(Args, 0.0, 3.0, TEXT("sl.Car.Blink braucht 0 aus, 1 links, 2 rechts oder 3 Warnblinker"));
		if (ASLCar* const Car = Value.IsSet() ? FindNearestCar(World) : nullptr)
		{
			Car->GetLights().SetIndicator(static_cast<ESLIndicator>(FMath::FloorToInt32(*Value)));
		}
	}

	void RunCarDirt(const TArray<FString>& Args, UWorld* World)
	{
		constexpr double PctPerOne = 100.0;
		const TOptional<double> Value = ReadNumber(Args, 0.0, PctPerOne, TEXT("sl.Car.Dirt braucht Prozent von 0 bis 100"));
		if (ASLCar* const Car = Value.IsSet() ? FindNearestCar(World) : nullptr)
		{
			Car->GetLook().SetDirt01(*Value / PctPerOne);
		}
	}

	const FSLDebugPresets CarSpawnPresets(TEXT("sl.Car.Spawn"), { TEXT("Brasa_Corrente"), TEXT("Nordkai_Lotse"), TEXT("Salto_GT") });
	const FSLDebugPresets CarAllPresets(TEXT("sl.Car.All"), { TEXT("1"), TEXT("8") });
	const FSLDebugPresets CarOpenPresets(TEXT("sl.Car.Open"), { TEXT("0"), TEXT("1") });
	const FSLDebugPresets CarFuelPresets(TEXT("sl.Car.Fuel"), { TEXT("0"), TEXT("5"), TEXT("500") });
	const FSLDebugPresets CarBlinkPresets(TEXT("sl.Car.Blink"), { TEXT("0"), TEXT("1"), TEXT("2"), TEXT("3") });
	const FSLDebugPresets CarDirtPresets(TEXT("sl.Car.Dirt"), { TEXT("0"), TEXT("50"), TEXT("100") });

	const FAutoConsoleCommandWithWorldAndArgs CarSpawnCommand(
		TEXT("sl.Car.Spawn"),
		TEXT("Stellt ein Auto dieses Modells vor den Spieler, z. B. Salto_GT"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunCarSpawn));

	const FAutoConsoleCommandWithWorldAndArgs CarAllCommand(
		TEXT("sl.Car.All"),
		TEXT("Stellt alle Automodelle vor den Spieler, Zahl der Reihen von 1 bis 8"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunCarAll));

	const FAutoConsoleCommandWithWorld CarCheckCommand(
		TEXT("sl.Car.Check"),
		TEXT("Schreibt die erkannten Raeder, Tueren, Lampen und Anzeigen aller Autos ins Log"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunCarCheck));

	const FAutoConsoleCommandWithWorldAndArgs CarOpenCommand(
		TEXT("sl.Car.Open"),
		TEXT("Tueren, Klappen und Scheiben des naechsten Autos: 1 auf, 0 zu"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunCarOpen));

	const FAutoConsoleCommandWithWorldAndArgs CarFuelCommand(
		TEXT("sl.Car.Fuel"),
		TEXT("Tankinhalt des naechsten Autos in Litern"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunCarFuel));

	const FAutoConsoleCommandWithWorldAndArgs CarBlinkCommand(
		TEXT("sl.Car.Blink"),
		TEXT("Blinker des naechsten Autos: 0 aus, 1 links, 2 rechts, 3 Warnblinker"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunCarBlink));

	const FAutoConsoleCommandWithWorldAndArgs CarDirtCommand(
		TEXT("sl.Car.Dirt"),
		TEXT("Schmutz des naechsten Autos in Prozent"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunCarDirt));
}

#endif
