// Legt die Karte L_M1 an und füllt sie mit Gelände (009), Straßenblock (013) und Beleuchtung (021).
//
// Konsolenbefehl im Editor: sl.Map.Create
// Mit „sl.Map.Create Quit“ beendet sich der Editor danach selbst, so ruft ihn Tools/CreateMap.ps1 auf.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "UObject/Object.h"

#include "SLMapTool.generated.h"

class UWorld;

UCLASS()
class SLEDITOR_API USLMapTool : public UObject
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* MapPackageName = TEXT("/Game/SL/World/L_M1");

	/** Startplatz auf dem Gehweg an Seite 0 des Blocks, auf halber Breite und knapp über dem Boden. */
	static FVector GetStartLocation();

	/** Stellt Gelände, Straßenblock, Beleuchtung und Startplatz in eine leere Karte. false mit Grund, wenn etwas fehlt. */
	static bool Fill(UWorld& World, FString& OutProblem);

	/**
	 * Öffnet eine neue Karte mit World Partition, füllt sie und speichert sie als L_M1.
	 * false mit Grund, wenn es L_M1 schon gibt oder ein Schritt scheitert. Dann wird nichts gespeichert.
	 */
	static bool Create(FString& OutProblem);

	/**
	 * Öffnet eine neue leere Karte, füllt sie mit FillMap und speichert sie unter PackageName. Für alle Karten, die ein Werkzeug anlegt.
	 * false mit Grund, wenn es die Karte schon gibt oder ein Schritt scheitert. Dann wird nichts gespeichert.
	 */
	static bool CreateNew(const TCHAR* PackageName, bool bPartitioned, TFunctionRef<bool(UWorld&, FString&)> FillMap, FString& OutProblem);

	/** Ablauf eines Konsolenbefehls, der eine Karte anlegt: Ergebnis ins Log, und mit dem Argument Quit endet der Editor. */
	static void RunCommand(const TCHAR* PackageName, const TArray<FString>& Arguments, TFunctionRef<bool(FString&)> CreateMap);

	/** Vergleicht eine geladene Karte mit dem Stand, den Create liefert. Leer, wenn alles da ist und die Figur frei steht. */
	static TArray<FString> FindProblems(UWorld& World);
};
