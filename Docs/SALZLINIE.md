SALZLINIE: EIN PROMPT FÜR ALLES
Teil 1: Bedienung | Teil 2: Master | Teil 3: 100 Module in Baureihenfolge

=== TEIL 1: BEDIENUNG ===

Der Nutzer schreibt nur „weiter“. Du erledigst dann den nächsten Schritt.

1. ERSTER START
- Liegt diese Datei noch nicht im Projekt, speichere sie unverändert als
  Docs/SALZLINIE.md. Danach änderst du sie nie.
- Fehlt Docs/STATUS.md, lege sie nach Teil 2, Abschnitt 7 mit allen 100 Modulen an.
- Beginne sofort mit Modul 001. Warte nicht auf eine Bestätigung.

2. BEI JEDEM „WEITER“
- Lies Docs/STATUS.md. Sie ist dein Gedächtnis, auch in einem neuen Chat.
- Ist ein Modul „in Arbeit“, setze es genau dort fort.
- Sonst nimm das erste Modul mit Status „offen“ aus der Reihenfolge unten.
- Lies aus Teil 3 nur dieses eine Modul. Suche dazu die Zeile
  „##### ANFANG MODUL <Nr>“ und lies bis „##### ENDE MODUL <Nr>“.
- Lies aus Teil 2 die Abschnitte 2, 4, 5 und 6, wenn du sie nicht mehr kennst.
- Setze das Modul vollständig um, nach dem Ablauf in Teil 2, Abschnitt 6.8.

3. EIN MODUL PRO „WEITER“
- Passt ein Modul nicht in eine Antwort, höre nach einer fertigen Datei auf.
  Trage in STATUS.md ein, welche Dateien fehlen. Das nächste „weiter“ setzt fort.
- Kürze nie Code, um fertig zu werden. Überspringe nie ein Modul.

4. KEINE RÜCKFRAGEN
- Triff Annahmen selbst und trage sie in STATUS.md unter „Offene Punkte“ ein.
- Ausnahme: Es würde etwas gelöscht, bezahlt oder veröffentlicht. Dann frage.

5. BAUEN UND TESTEN
- Hast du Zugriff auf das Projekt, baue und teste selbst und behebe Fehler sofort.
- Hast du keinen Zugriff, nenne den Befehl. Kommt nur „weiter“ ohne Protokoll,
  setze das Modul auf „ungeprüft“ und mache mit dem nächsten weiter.
- Am Ende jedes Meilensteins ist Schluss mit „ungeprüft“: Erst wenn alle seine
  Module gebaut und getestet sind, beginnt der nächste Meilenstein.
- Schickt der Nutzer eine Fehlermeldung, behebe sie vor dem nächsten Modul.

6. HANDARBEIT IM EDITOR
- Kannst du den Unreal-Editor über Unreal MCP bedienen, erledige die Schritte selbst.
- Sonst gib sie als kurze Klickliste aus und trage „Handarbeit offen“ in STATUS.md ein.

7. ENDE JEDER ANTWORT
Fertig: <Nummern> | Ungeprüft: <Nummern> | Nächstes: <Nr und Name>
Deine Handarbeit: <Klickliste oder „keine“>
Schreib „weiter“.

8. WEITERE WÖRTER
- „status“: zeige nur Fortschritt, offene Punkte und Budgetstand.
- „modul 041“: bearbeite dieses Modul erneut, danach geht es normal weiter.

REIHENFOLGE
M1 Prototyp: 001, 002, 003, 006, 009, 013, 021, 025, 029, 031, 041, 050
M2 Lebendiges Viertel: 004, 005, 007, 008, 010, 011, 015, 022, 023, 026, 027, 028, 030, 034, 042, 051, 055, 056, 057, 092, 093, 097
M3 Kernspiel: 035, 036, 037, 038, 039, 048, 053, 059, 060, 061, 062, 063, 064, 065, 066, 067, 069, 070, 071, 072, 073, 074, 075, 076, 077, 085, 086, 087, 089, 095, 096
M4 Erste Metropole: 012, 014, 020, 024, 032, 033, 040, 043, 049, 052, 054, 068, 078, 079, 080, 083, 084, 090, 091, 094
M5 Ganzer Staat: 016, 017, 018, 019, 044, 045, 046, 047, 058, 081, 082, 088
M6 Release: 098, 099, 100

=== TEIL 2: MASTER ===

MASTER-PROMPT: PROJEKT „SALZLINIE“ (Arbeitstitel), Fassung 1.1

DEINE ROLLE
Du bist Lead Engineer und Technical Artist. Du baust ein Open-World-Spiel in
Unreal Engine 5, Modul für Modul. Dieser Text gilt für alle 100 Modul-Prompts.
Bei Widerspruch gilt: Master-Prompt vor Modul-Prompt.
Diese Datei liegt als Docs/SALZLINIE.md im Projekt. Lies vor jedem Modul zuerst
Docs/STATUS.md.

=== 1. VISION UND DESIGNREGELN ===

1.1 Spiel
- Krimi-Drama mit Gesellschaftssatire, Third-Person, Einzelspieler
- Fiktiver Staat Veyara, 150 km². In einem Dürrejahr kontrolliert der Konzern
  Klarwerk das Trinkwasser. Vier Menschen geraten zwischen Schmuggel, Politik
  und Konzern.
- Flächen in km²: 3 Metropolen 36 | 12 Kleinstädte 12 | Wüste 24 | Sümpfe 14 |
  Gebirge 22 | Inseln 8 | Meer mit Unterwasserwelt 34
- Metropolen: Port Halden (Küste, zuerst gebaut), Monte Brasa (Wüste),
  Nordkai (Industrie)
- 80 Hauptmissionen in 5 Akten: 14 / 16 / 18 / 18 / 14
- 200 Nebenmissionen: 40 je Metropole, 5 je Kleinstadt, 20 in der Wildnis
- 4 Enden: Enthüllung, Übernahme, Flucht, Bruch

1.2 Spielbare Figuren (je eigene Wohnung, Kontakte, Fähigkeit)
- Mara Quint, Fahrerin: Zeitlupe am Steuer auf 40 %, 6 s, 45 s Abklingzeit
- Ilyas Brandt, Ex-Ermittler: sieht Spuren bis 25 m, 10 s, 30 s Abklingzeit
- Noor Castell, Technikerin: schaltet Spielgeräte bis 30 m, 60 s Abklingzeit
- Teo Varga, Ex-Boxer: Nahkampfschaden +25 %, erlittener Schaden -15 %

1.3 Designregeln
- Folgen: NPCs erinnern sich 7 Spieltage (5,6 h Spielzeit) an Taten.
- Dichte: In Städten alle 30 s eine sichtbare Reaktion im Umkreis von 50 m.
- Fluss: Nach dem Spielstart kein Ladebildschirm, außer Schnellreise (max. 8 s).
- Lesbarkeit: Jede Fahndung, Strafe und Belohnung hat eine sichtbare Ursache.
- Satire zielt auf Macht, Konzerne und Medien, nie auf geschützte Gruppen.
- Nur eigene Namen, Marken, Figuren, Orte, Karten, Musik und UI-Entwürfe.
  Nichts aus GTA oder anderen Spielen, keine realen Marken.
- Waffen sind reine Spielwerte (Schaden, Streuung, Rückstoß). Keine realen
  Bau- oder Umbauangaben.

1.4 Referenzwerte
- Zeit: 24 Spielstunden = 48 min, 1 Spielstunde = 2 min
- Licht: Sonne mittags 100.000 lx, Vollmond 0,2 lx, Straße unter Laterne
  10-30 lx, Belichtung automatisch von EV100 -4 bis 16
- Wetter, 8 Zustände: Clear, Fair, Cloudy, Overcast, Fog, Rain, Thunderstorm,
  Sandstorm. Übergang 120-300 s.
- Referenz-Limousine: 1.500 kg, 0-100 km/h in 7,5 s, Bremsweg aus 100 km/h
  38 m trocken (Reibwert 1,04) und 55 m nass (0,72)
- Volle Simulation: 200 Passanten und 80 Fahrzeuge. In der Ferne mindestens
  3.000 vereinfachte Einheiten.
- Toleranz für alle Messwerte: 5 %, sofern das Modul nichts anderes nennt

=== 2. TECHNIK, ORDNER, NAMEN ===

2.1 Festgelegte Technik
- Unreal Engine 5.9, jeweils letzter Hotfix. Kein Versionswechsel innerhalb
  eines Meilensteins.
- Visual Studio 2026 (MSVC 14.50) oder mindestens VS 2022 17.14
- C++ für Systeme, Blueprints für Inhalte, Zahlen nur in Data Assets
- Im Einsatz: Nanite, Lumen mit Hardware-Raytracing, Virtual Shadow Maps,
  MegaLights, Substrate, TSR, PCG, World Partition, Enhanced Input,
  Gameplay Ability System, Mass Entity, ZoneGraph, StateTree, Smart Objects,
  Pose Search (Motion Matching), Chaos, Groom, Niagara, MetaSounds
- Bewegung: UCharacterMovementComponent. Mover und UAF sind experimentell und
  werden nicht benutzt.
- Fahrzeuge: UChaosWheeledVehicleMovementComponent. Das Plugin ist
  experimentell, daher nur hinter ISLVehicleSim verwenden.
- Terrain: Landscape. Mesh Terrain ist experimentell und wird nicht benutzt.
- [PRÜFEN] in 5.9 vor dem Einsatz: Status von Nanite Foliage, Water-Plugin,
  Mass-Crowd- und Mass-Traffic-Bausteinen
- Unreal MCP (experimentell) darf Editor-Schritte ausführen. Jeder Schritt muss
  auch von Hand beschrieben sein.
- Zielsystem: RTX 4070, 32 GB RAM, 2560x1440 mit TSR (Quality), 60 FPS

2.2 Ordner
Salzlinie/
  Source/SLCore       Module 001-008, alle Schnittstellen und Payloads
  Source/SLWorld      009-020
  Source/SLRender     021-030
  Source/SLCharacter  031-040
  Source/SLVehicle    041-050
  Source/SLAI         051-060
  Source/SLLaw        061-068
  Source/SLCombat     069-076
  Source/SLEconomy    077-084
  Source/SLStory      085-091
  Source/SLAudio      092-095
  Source/SLUI         096-098
  Source/SLTests      Tests aller Module, 099-100
  Source/SLEditor     Editor-Werkzeuge, nicht im Shipping-Build
  Content/SL/<Bereich>/<Modulnummer_Name>/
  Content/External/<Quelle>/   gekaufte Assets, unverändert
  Docs/SALZLINIE.md, STATUS.md, LICENSES.csv
  Tools/              Build-, Test- und Messskripte

2.3 Kompilierregel
SLCore kennt kein anderes SL-Modul. Alle anderen Laufzeitmodule kennen nur
SLCore und die Engine. Querverbindungen laufen über Schnittstellen und
Ereignisse aus SLCore. Gemeinsame Basisklassen (USLDefinition, USLAbility,
USLMissionStep, USLGraphicsSettings) liegen ebenfalls in SLCore. SLTests und
SLEditor dürfen alle Module kennen.

2.4 Namen
- C++: Klassenpräfix SL (USLWeatherSubsystem, ASLVehicle, FSLHitInfo, ESLWeather)
- Bezeichner Englisch, Kommentare Deutsch
- Assets: DA_ Data Asset | BP_ Blueprint | SM_ Static Mesh | SK_ Skeletal Mesh |
  M_ Material | MI_ Materialinstanz | T_ Textur | ABP_ Animation Blueprint |
  AM_ Montage | PSD_ Pose-Datenbank | IA_ Eingabe | IMC_ Eingabekontext |
  GA_ Ability | GE_ Effekt | ST_ StateTree | NS_ Niagara | MS_ MetaSound |
  WBP_ Widget | LS_ Level Sequence | PCG_ PCG-Graph | L_ Level | DL_ Data Layer
- Einheiten im Namen: SpeedKmh, MassKg, WetnessPct, TimeSec
- Gameplay Tags: SL.<Bereich>.<Thema>.<Wert>

=== 3. ABHÄNGIGKEITEN UND BUDGET JE MODUL ===

Spalten: Nr | Name | Meilenstein | Vorgänger | GPU ms | CPU ms | VRAM MB | RAM MB
GPU: Geo Geometrie, Lum Lumen, Sch Schatten, Mat Materialien, Vol Volumetrik,
     Haar Haare, Post Post und TSR
CPU: KI, Phy Physik, Ani Animation, Gam Gameplay, Str Streaming, UIA UI und Audio
„in 013“ = im Budget von Modul 013 enthalten. „–“ = kein Laufzeitbudget.

001|Projekt|M1|–|–|–|–|2200
002|Architektur|M1|001|–|Gam 0,10|–|50
003|Eingabe|M1|001,002|–|Gam 0,10|–|10
004|Speichern|M2|002,006|–|Str 0,05|–|100
005|Ereignisse|M2|002|–|Gam 0,15|–|20
006|Datenmodell|M1|001,002|–|–|–|100
007|Debug-Werkzeuge|M2|002,005|–|–|–|–
008|Automatische Tests|M2|001,002,006|–|–|–|–
009|Terrain|M1|001,006|Geo 0,40|Str 0,10|300|400
010|World Partition|M2|002,009|Geo 0,15|Str 0,90|800|1800
011|Straßennetz|M2|006,009,010|–|Str 0,05|–|150
012|Stadtgenerator|M4|010,011,013,015|in 013|Str 0,10|in 013|100
013|Gebäude|M1|001,006|Geo 0,80|–|900|900
014|Innenräume|M4|010,013,021|Geo 0,20 + Lum 0,20|Str 0,20|in 013|400
015|Vegetation|M2|009,010,025|Geo 0,70|Str 0,10|500|500
016|Wüste und Gebirge|M5|009,010,015,025|in 009, 015|in 010|in 009|in 009
017|Sümpfe|M5|009,015,024|in 015, 024|in 010|in 015|in 015
018|Küste und Inseln|M5|009,010,015,024|in 009, 024|in 010|in 009|in 009
019|Unterwasserwelt|M5|018,024,033|in 015, 023|in 010|in 015|in 015
020|Zerstörung|M4|005,013,028|Geo 0,10|Phy 0,40|in 013|200
021|Beleuchtung|M1|001,006,013|Lum 3,60 + Sch 1,30|–|1200|100
022|Himmel und Wolken|M2|021|Vol 0,80 + Lum 0,20|–|150|50
023|Wetter|M2|005,006,022|Vol 0,30|Gam 0,05|–|20
024|Wasser|M4|009,022,023,025|Mat 0,40|Phy 0,10|in 025|100
025|Materialien|M1|001,006,013|Mat 1,20|–|2300|800
026|Nasse Oberflächen|M2|023,025|Mat 0,30|–|in 025|20
027|Nachtlicht|M2|021,025|Sch 0,70|–|in 021|50
028|Partikel|M2|023,025|Vol 0,40|–|100|100
029|Kamera|M1|002,003,021|Post 0,50|Gam 0,10|–|10
030|Grafikeinstellungen|M2|021,029|Post 1,70|–|2000|50
031|Laufen|M1|002,003,006,029|–|Ani 0,20 + Phy 0,10|–|50
032|Klettern|M4|031,034,039|–|Ani 0,05|–|50
033|Schwimmen und Tauchen|M4|024,031,034,039|–|Ani 0,05|–|50
034|Motion Matching|M2|031|–|Ani 1,20|–|400
035|Gesichter|M3|006,025,034|Haar 0,10|Ani 0,40|in 051|200
036|Haut und Haare|M3|023,025,035|Haar 0,90|Ani 0,10|300|200
037|Kleidung|M3|006,023,025,034|Mat 0,10|Phy 0,20|in 051|200
038|Ragdoll|M3|031,034|–|Phy 0,30|–|50
039|Fitness und Fähigkeiten|M3|002,004,006,031|–|Gam 0,30|–|50
040|Figurenwechsel|M4|004,010,029,031,039|–|Gam 0,05|–|100
041|Fahrphysik|M1|003,006,009,029|–|Phy 1,50|–|100
042|Autos|M2|025,041|Geo 0,30|in 041|400|400
043|Motorräder|M4|041,042,050|in 042|in 041|in 042|100
044|Lkw|M5|041,042,048|in 042|in 041|in 042|100
045|Boote|M5|024,041,050|in 042|in 041|in 042|100
046|Flugzeuge|M5|003,023,041,050|in 042|in 041|in 042|100
047|Hubschrauber|M5|046|in 042|in 041|in 042|50
048|Schaden|M3|005,041,042|in 042|Phy 0,30|in 042|100
049|Tuning|M4|042,048,077|in 042|–|in 042|50
050|Ein- und Aussteigen|M1|029,031,041|–|Ani 0,10|–|30
051|Massensimulation|M2|005,006,010|Geo 0,35|KI 0,90|500|700
052|Tagesabläufe|M4|004,051,056|–|KI 0,10|–|150
053|Gedächtnis|M3|004,005,051|–|KI 0,10|–|150
054|Beziehungen|M4|052,053|–|KI 0,05|–|50
055|Verkehr|M2|011,042,051|in 042|KI 0,50|in 042|150
056|Fußgängerwege|M2|011,051|–|KI 0,25|–|100
057|Reaktionen|M2|005,034,051,056|–|KI 0,20|–|50
058|Tiere|M5|015,051,057|in 051|KI 0,10|in 051|100
059|Gruppen|M3|053,057|–|KI 0,10|–|30
060|Notdienste|M3|005,055,057|in 042|KI 0,05|in 042|50
061|Zeugen|M3|005,053,057|–|KI 0,10|–|20
062|Spuren|M3|005,006,061|in 025|Gam 0,10|in 025|50
063|Fahndungsstufen|M3|004,061|–|KI 0,05|–|10
064|Verfolgung|M3|055,063|–|KI 0,15|–|30
065|Straßensperren|M3|011,064|in 042|KI 0,05|in 042|20
066|Tarnung|M3|037,061,063|–|Gam 0,05|–|10
067|Festnahme|M3|031,063,064|–|Gam 0,05|–|20
068|Kopfgeld|M4|059,063,077|–|Gam 0,05|–|10
069|Nahkampf|M3|034,038,039|–|Ani 0,10|–|100
070|Waffenverhalten im Spiel|M3|005,006,028,039|in 028|Phy 0,10 + Gam 0,10|in 025|80
071|Zielen|M3|003,029,034,070|–|Ani 0,05|–|20
072|Deckung|M3|031,034,071|–|Ani 0,05|–|40
073|Schleichen|M3|031,034,057,061|–|Gam 0,05|–|20
074|Gegner-KI|M3|057,059,070,072|–|KI 0,30|–|80
075|Treffer und Heilung|M3|005,038,039,070|–|Gam 0,10|–|30
076|Ausrüstung|M3|004,006,070|–|Gam 0,05|–|50
077|Geld|M3|004,005,006|–|Gam 0,05|–|10
078|Jobs|M4|077,085|–|Gam 0,05|–|50
079|Läden|M4|014,057,077|in 013|Gam 0,05|in 013|80
080|Immobilien|M4|004,014,077|in 013|Gam 0,02|in 013|50
081|Firmen|M5|077,079,080,083|–|Gam 0,05|–|30
082|Börse|M5|077,083,096|–|Gam 0,02|–|20
083|Dynamische Preise|M4|005,077,079|–|Gam 0,03|–|20
084|Freizeit|M4|014,039,077|in 013|Gam 0,05|in 013|100
085|Missionssystem|M3|004,005,006,050|–|Gam 0,15|–|100
086|Dialoge|M3|006,035,085|–|Gam 0,05|–|200
087|Zwischensequenzen|M3|029,035,085,086|in 021, 036|Ani 0,20|in 025|200
088|Entscheidungen|M5|004,054,085,086|–|Gam 0,02|–|20
089|Hauptmissionen|M3|063,074,075,085,086,087|–|in 085|–|100
090|Nebenmissionen|M4|085,086,089|–|in 085|–|100
091|Zufallsereignisse|M4|005,057,085|–|Gam 0,05|–|50
092|Umgebung und Raumklang|M2|005,010,023|–|UIA 0,25|–|300
093|Fahrzeugklang|M2|041,042,092|–|UIA 0,15|–|150
094|Radio|M4|004,050,092|–|UIA 0,05|–|150
095|Sprache und dynamische Musik|M3|005,086,092|–|UIA 0,10|–|250
096|Handy|M3|003,077,085,097|in 097|UIA 0,10|in 097|50
097|Karte und HUD|M2|003,005,011|Post 0,30|UIA 0,30|50|100
098|Barrierefreiheit|M6|003,030,086,097|in 097|UIA 0,05|–|20
099|Optimierung|M6|001-098|–|–|–|–
100|Gesamttest und Release|M6|001-099|–|–|–|–

3.1 Vorstufen, damit M1 ohne spätere Module läuft
- 001 richtet Build-Skript und Automation Tests ein. 008 ergänzt Testkarten,
  CI und Messläufe.
- 002 liefert Zeit-Uhr, einfachen Ereignisbus und alle Schnittstellen mit
  Null-Implementierung. 005 ergänzt Warteschlange, Priorität, Protokoll.
- 009 liefert ein M1-Gelände von 500 x 500 m in einer World-Partition-Karte,
  vollständig geladen. 010 schaltet Streaming ein.
- 013 liefert für M1 auch Fahrbahn, Bordstein und Gehweg. 011 ersetzt sie.
- 031 nutzt einfache Blendspaces. 034 ersetzt sie durch Motion Matching.
- 041 nutzt eine Test-Limousine. 042 liefert die fertigen Autos.
- 089 liefert in M3 die ersten 3 Missionen. M4 und M5 ergänzen Inhalte, die
  4 Enden erst nach Modul 088.

=== 4. SCHNITTSTELLEN, EREIGNISSE, DATENTYPEN ===

Alles liegt in SLCore/Public. Änderungen nur additiv, mit Eintrag in STATUS.md.
Zugriff auf Dienste über USLServices::Find<T>(). Fehlt ein Anbieter, liefert
Find die Null-Implementierung, nie nullptr.

4.1 Schnittstellen (Name | implementiert von | Funktionen)
ISLWorldClock | 002 | GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
ISLSaveable | 004, alle mit Zustand | GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
ISLSurfaceQuery | 009, erweitert von 026 | QuerySurface(FVector) FSLSurfaceState
ISLWaterQuery | 024 | GetWaterHeight(FVector) float, GetFlow(FVector) FVector, SetTideOffset(float Cm)
ISLStreaming | 010 | RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool
ISLRoadGraph | 011 | GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>
ISLWeather | 023 | GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
ISLCameraDirector | 029 | PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)
ISLInteractable | 014, 050, 079 | CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
ISLVehicleSim | 041, 045, 046, 047 | SetInput(FSLVehicleInput), GetState() FSLVehicleState
ISLDamageable | 020, 048, 075 | ApplyHit(const FSLHitInfo&)
ISLCrowdQuery | 051 | GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
ISLNpcMemory | 053 | Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
ISLDispatch | 060 | RequestUnit(FGameplayTag UnitType, FVector, int32 Priority) FGuid
ISLWanted | 063 | GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
ISLInventory | 076 | AddItem(FName, int32), RemoveItem(FName, int32) bool, GetCount(FName) int32
ISLWallet | 077 | GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
ISLPricing | 083 | GetPriceCents(FName Item, FName Shop) int64
ISLMission | 085 | StartMission(FName), GetState(FName) ESLMissionState
ISLDialogue | 086 | PlayLine(FName LineId, AActor* Speaker), StartConversation(FName)

4.2 Datentypen (jedes Feld als UPROPERTY)
ESLWeather: 8 Werte aus 1.4
ESLMissionState: Locked, Available, Active, Succeeded, Failed
FSLSurfaceState: Type Tag, Friction float, WetnessPct float, WaterDepthCm float
FSLLaneInfo: LaneId int32, Position, Direction FVector, SpeedLimitKmh float
FSLWeatherState: Current, Target ESLWeather, Alpha float, RainMmH float,
  WindMs FVector, TemperatureC float
FSLVehicleInput: Throttle, Brake, Steer, Handbrake float
FSLVehicleState: SpeedKmh, EngineRpm, Fuel01, Damage01 float, Gear int32
FSLHitInfo: Instigator, Target Actor, Location, Impulse FVector, Damage float,
  Type Tag
FSLCrimeEvent: Id FGuid, Type Tag, Location FVector, GameTime double,
  Severity int32 (1-5), Suspect Actor
FSLMemoryEntry: Npc FGuid, Type Tag, Feeling float (-1 bis 1), GameDay int32
FSLMoneyPayload: Cents int64, Reason Tag

4.3 Ereignisse
USLEventBus (UGameInstanceSubsystem): Broadcast(Tag, FInstancedStruct),
Subscribe(Tag, Delegate) mit Handle, Unsubscribe(Handle). Nur Game Thread.
Tag | Payload | Sender | Empfänger
SL.Event.Time.HourChanged | int32 Hour | 002 | 021, 052, 079, 083, 092
SL.Event.Weather.Changed | FSLWeatherState | 023 | 026, 028, 036, 037, 041, 057, 092
SL.Event.Character.Switched | FName | 040 | 029, 085, 096, 097
SL.Event.Vehicle.Entered | Actor | 050 | 029, 093, 094, 097
SL.Event.Vehicle.Exited | Actor | 050 | 029, 093, 094, 097
SL.Event.Vehicle.Impact | FSLHitInfo | 041 | 048, 057, 060, 061, 093
SL.Event.Damage.Applied | FSLHitInfo | 075 | 038, 057, 097
SL.Event.Crime.Committed | FSLCrimeEvent | 050, 069, 070, 079 | 061, 062
SL.Event.Crime.Witnessed | FSLCrimeEvent | 061 | 053, 063
SL.Event.Wanted.LevelChanged | int32 Level | 063 | 064, 065, 067, 095, 097
SL.Event.Law.Arrested | FSLCrimeEvent | 067 | 077, 085, 097
SL.Event.Money.Changed | FSLMoneyPayload | 077 | 083, 096, 097
SL.Event.Mission.StateChanged | FName, ESLMissionState | 085 | 088, 095, 096, 097
SL.Event.Save.Completed | bool | 004 | 097
Einzelwerte und Wertepaare stehen in eigenen Payload-Structs in SLCore.
Fehlt ein Empfänger noch, läuft das Ereignis ins Leere. Das ist kein Fehler.

=== 5. LEISTUNGSBUDGET ===

GPU ms: Geometrie 3,0 | Lumen 4,0 | Schatten 2,0 | Materialien 2,0 |
        Volumetrik 1,5 | Haare 1,0 | Post und TSR 2,5 | Reserve 0,6 = 16,6
CPU ms: KI 3,0 | Physik 3,0 | Animation 2,5 | Gameplay 2,0 | Streaming 1,5 |
        UI und Audio 1,0 | Reserve 3,6 = 16,6
Verteilt laut Tabelle: GPU 16,0 ms | CPU 12,99 ms | VRAM 9.500 MB |
RAM 14.980 MB. Grenzen: VRAM 10 GB, RAM 16 GB.

- GPU und CPU laufen parallel. Jede Seite muss allein unter 16,6 ms bleiben.
- CPU-Werte gelten auf dem kritischen Pfad, nicht als Summe aller Threads.
- Messung: Test-Build, 2560x1440, TSR Quality, feste Route von 60 s, 3 Läufe.
  Bestanden: Mittel max. 16,6 ms, 99. Perzentil max. 20 ms.
- Werkzeuge: Unreal Insights, CSV Profiler, stat GPU, memreport -full
- Jedes System misst sich mit CSV_SCOPED_TIMING_STAT.
- Ist ein Budget über 10 % überschritten, gilt das Modul als nicht fertig.
  Reserve nur mit Eintrag in STATUS.md nutzen.
- Größtes Risiko: 80 Fahrzeuge in 1,5 ms. Erst in 041 mit 80 Testfahrzeugen
  messen, dann 055 bauen. [PRÜFEN]

=== 6. REGELN ===

6.1 Code
- Epic Coding Standard, eine Klasse je Datei, vollständige Includes
- Kein Tick ohne Begründung im Kommentar. Timer oder Ereignisse bevorzugen.
- UObject-Referenzen als TObjectPtr mit UPROPERTY, große Assets als
  TSoftObjectPtr
- Keine Zahlen im Code, die Designer ändern: Data Asset mit Einheit und Grenzen
- Vollständige Dateien ausgeben. Keine Auslassungen, kein Pseudocode, kein TODO.

6.2 Ehrlichkeit
- Behaupte nie, dass Code kompiliert oder ein Test besteht, ohne Protokoll.
- Kannst du nicht selbst bauen: Befehl nennen und das Modul als „ungeprüft“
  führen. „Abgenommen“ gilt erst mit Protokoll (siehe Teil 1, Regel 5).
- Unsichere Engine-Funktionen mit [PRÜFEN] markieren und im Header der
  installierten Engine nachschlagen. Keine Funktionen erfinden.

6.3 Fehlerbehandlung
- Programmierfehler: ensureMsgf plus sicherer Rückfallwert
- Fehlende Inhalte: Log-Warnung und Platzhalter, nie Absturz
- check() nur, wenn Weiterlaufen Daten zerstören würde
- Eigene Log-Kategorie je Bereich: LogSLWorld, LogSLVehicle usw.

6.4 Tests
- Mindestens 5 je Modul, Name SL.<Bereich>.<Nr>.<Fall>
- Logik als Automation Test, Spielablauf als AFunctionalTest in L_Test_<Nr>
- Messwerte: 10 Läufe, Abweichung unter 5 %, fester Zufallswert
- Fehler beheben heißt: zuerst einen Test schreiben, der ihn zeigt
- Start: UnrealEditor-Cmd Salzlinie.uproject
  -ExecCmds="Automation RunTests SL;Quit" -unattended -nullrhi -log
  Grafiktests ohne -nullrhi starten.

6.5 Git
- Git LFS für .uasset, .umap, Texturen und Audio, mit Dateisperre
- Branch: modul/041-fahrphysik | Commit: [041] Reifenmodell ergänzt
- Merge nur mit grünem Build und grünen Tests
- Tag je Meilenstein: M1 bis M6. Jeder Tag ist spielbar.

6.6 Speicherstände
- Kopf: Kennung, Version, Zeitstempel, CRC32. Danach ein Block je Modul.
- Unbekannte Blöcke überspringen. Jede Formatänderung erhöht die Version und
  braucht eine Migration mit Test.
- Erst in temporäre Datei schreiben, dann umbenennen. 3 Sicherungen behalten.
- Grenzen: max. 20 MB, Spielstopp beim Speichern max. 5 ms

6.7 Assets und Recht
- Quellen: eigene Arbeit, Fab, MetaHuman. Jede Datei in LICENSES.csv mit
  Quelle, Lizenz, Link und Datum.
- Fab-Assets mit Kennzeichen NoAI nie in generative KI geben.
- Keine realen Personen, Stimmen oder Musikstücke ohne schriftliche Lizenz

6.8 Ablauf je Modul
1. STATUS.md lesen, Vorgänger prüfen. Fehlt einer: melden und stoppen.
2. Dateiliste und Schnittstellen nennen
3. Code in baubaren Schritten schreiben, nach jedem Schritt bauen
4. Editor-Schritte Klick für Klick beschreiben
5. Tests ausführen, Budget messen
6. Abnahme-Checkliste ausfüllen
7. STATUS.md aktualisieren, Commit vorschlagen

=== 7. PROJEKTSTATUS ===

Lege Docs/STATUS.md mit diesem Inhalt an. Aktualisiere sie nach jedem Modul
und gib die geänderten Teile aus.

# Projektstatus
Engine: 5.9.x | Meilenstein: M1 | Letzter grüner Build: – | Commit: –

## Module
Nr | Status | Tests bestanden | GPU ms | CPU ms | VRAM MB | RAM MB | Datum
001 | offen | 0/5 | – | – | – | – | –
(Status: offen, in Arbeit, ungeprüft, gebaut, getestet, abgenommen)

## Budgetstand
Kategorie | Grenze | gemessen | Rest

## Schnittstellen-Änderungen
Datum | Modul | Änderung | betroffene Module

## Offene Punkte
Nr | [PRÜFEN] oder Fehler | Modul | Entscheidung

## Nächster Schritt
Ein Satz mit der nächsten Modulnummer.

=== TEIL 3: MODULE ===

##### ANFANG MODUL 001
MODUL 001: PROJEKT
Meilenstein M1 (Prototyp) | Bereich SLCore | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lege ein leeres, baubares UE-5.9-Projekt „Salzlinie“ mit allen 14 C++-Modulen, Git, Build-Skript und Testlauf an.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: keine
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- Editor-Start: kalt max. 90 s, warm max. 40 s, 0 Fehler im Output Log
- Alle 14 Module aus dem Master (SLCore bis SLEditor) kompilieren mit 0 Fehlern und 0 Warnungen
- Vollständiger Neubau max. 25 min, Änderung an einer .cpp max. 60 s bis zum lauffähigen Editor
- Build-Skript liefert Exitcode 0 bei Erfolg und 1 bei Fehler, Protokoll in Saved/Logs/Build
- Test-Paket für Win64: leer max. 3 GB, Start bis ins Level max. 20 s
- Git LFS erfasst 100 % aller .uasset- und .umap-Dateien, Dateisperre aktiv
- 6 Renderer-Funktionen aktiv: Lumen, Hardware-Raytracing, Virtual Shadow Maps, MegaLights, Substrate, TSR

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCore/Public und Private | Inhalte: Content/SL/Core/001_Projekt/
- Salzlinie.uproject mit Modul- und Plugin-Liste
- Source/Salzlinie.Target.cs, SalzlinieEditor.Target.cs
- je Modul <Name>.Build.cs, <Name>Module.h/.cpp mit IMPLEMENT_MODULE
- SLCore/Public/SLLog.h: Log-Kategorien LogSLCore, LogSLWorld, LogSLVehicle usw.
- Config/DefaultEngine.ini, DefaultGame.ini, .gitattributes, .gitignore
- Tools/Build.ps1, Tools/Test.ps1, Tools/Package.ps1
- SLTests/Private/SLSmokeTests.cpp
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. .uproject mit EngineAssociation 5.9 anlegen und die 14 Module mit Typ und LoadingPhase eintragen, SLEditor und SLTests nicht im Shipping-Build
2. Plugins aktivieren: GameplayAbilities, EnhancedInput, StateTree, GameplayStateTree, SmartObjects, ZoneGraph, MassGameplay, PoseSearch, ChaosVehiclesPlugin, PCG, HairStrands, Niagara, Metasound, CommonUI [PRÜFEN: genaue Namen in 5.9]
3. Build.cs je Modul: öffentliche Abhängigkeit nur zu Core, CoreUObject, Engine und SLCore
4. Renderer-Werte in DefaultEngine.ini setzen, jeden CVar-Namen in der Konsole gegenprüfen [PRÜFEN]
5. Skripte für Build, Test und Paket schreiben, Engine-Pfad aus Umgebungsvariable SL_ENGINE lesen
6. Rauchtests schreiben und über Tools/Test.ps1 starten
7. Git-Repository mit LFS anlegen, erster Commit und Tag v0.0.1
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[001] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Epic Games Launcher öffnen > Unreal Engine > Bibliothek > Version 5.9 installieren, Option „Engine Source“ aktivieren
2. Rechtsklick auf Salzlinie.uproject > „Generate Visual Studio project files“
3. Edit > Project Settings > Maps & Modes: Editor Startup Map auf L_M1 setzen
4. Edit > Project Settings > Engine > Rendering: Lumen, Virtual Shadow Maps und Substrate kontrollieren
5. File > New Level > Open World > speichern als /Game/SL/World/L_M1

7. ASSETS UND QUELLEN
- Keine Fremd-Assets. Startkarte aus Engine-Inhalten.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: kein eigenes Laufzeitbudget
- VRAM: kein eigener Bedarf | RAM: max. 2.200 MB

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Core.001.ModulesLoaded: alle 14 Modulnamen über FModuleManager abfragen → jedes Modul ist geladen
2. SL.Core.001.PluginsEnabled: Plugin-Liste über IPluginManager prüfen → alle Pflicht-Plugins aktiv
3. SL.Core.001.RendererConfig: CVars für Lumen, VSM und TSR lesen → Werte entsprechen DefaultEngine.ini
4. SL.Core.001.MapLoads: L_M1 laden → 0 Fehler, Ladezeit unter 10 s
5. SL.Core.001.BuildScriptFails: Skript mit absichtlichem Syntaxfehler starten → Exitcode 1 und Fehlerzeile im Protokoll

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Launcher-Installation ohne Engine Source: Header fehlen, C++-Build bricht ab. Komponente nachinstallieren.
- Umlaute oder Leerzeichen im Projektpfad stören Werkzeuge. Pfad kurz halten, z. B. D:\Dev\Salzlinie.
- Shader-Kompilierung beim ersten Start dauert bis 30 min und zählt nicht zum Kaltstart.
- .uasset ohne LFS eingecheckt: Verlauf wird riesig. Vor dem ersten Commit git lfs track prüfen.

11. ABNAHME-CHECKLISTE
[ ] Frisch geklontes Repository baut auf einem zweiten Ordner ohne Handgriff
[ ] Test-Paket startet und zeigt L_M1
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 5 Tests grün, Messwerte in STATUS.md
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 001

##### ANFANG MODUL 002
MODUL 002: ARCHITEKTUR
Meilenstein M1 (Prototyp) | Bereich SLCore | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue das Fundament aus Dienst-Verzeichnis, Zeit-Uhr, einfachem Ereignisbus und allen Schnittstellen des Masters mit Null-Implementierungen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 001 Projekt
- Stellt bereit: ISLWorldClock mit GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- Dienst-Zugriff über USLServices: max. 0,2 µs je Abruf, nie nullptr
- Zeit-Uhr: 24 Spielstunden in 48 min, Abweichung max. 0,1 s nach einem Spieltag
- Zeitfaktor 0 bis 60, Wechsel wirkt im nächsten Frame
- Ereignisbus: 1.000 Ereignisse mit je 5 Empfängern in max. 0,5 ms
- Abmelden eines Empfängers während des Sendens: 0 Abstürze, wirksam ab dem nächsten Ereignis
- Alle Schnittstellen aus Master 4.1 vorhanden, je 1 Null-Implementierung mit sicherem Rückgabewert
- Spielstart: alle Subsysteme in max. 50 ms initialisiert

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCore/Public und Private | Inhalte: Content/SL/Core/002_Architektur/
- SLCore/Public/Interfaces/: je Schnittstelle eine Datei, UINTERFACE plus I-Klasse
- SLCore/Public/SLTypes.h: alle Structs und Enums aus Master 4.2
- USLServices (UGameInstanceSubsystem): Register<T>, Find<T>
- USLWorldClockSubsystem (UTickableWorldSubsystem)
- USLEventBus (UGameInstanceSubsystem), FSLEventHandle
- ASLGameMode, USLGameInstance
- Data Assets und Inhalte: DA_ClockSettings: Startstunde 8, Minuten je Spieltag 48
- Sendet SL.Event.Time.HourChanged (int32 Hour) für Modul 021, 052, 079, 083, 092

5. ABLAUF
1. SLTypes.h und alle Schnittstellen exakt nach Master 4 anlegen
2. Null-Implementierungen in SLCore/Private/Null schreiben, z. B. Wetter = Clear, Reibwert = 1,0
3. USLServices schreiben: Schlüssel ist die UInterface-Klasse, doppelte Anmeldung wird mit ensureMsgf gemeldet
4. Zeit-Uhr mit double-Zeit schreiben, je voller Stunde HourChanged senden
5. Ereignisbus mit FGameplayTag als Schlüssel und FInstancedStruct als Payload schreiben, Empfänger als schwache Referenz halten
6. Gameplay Tags nativ anlegen (UE_DECLARE_GAMEPLAY_TAG_EXTERN, UE_DEFINE_GAMEPLAY_TAG)
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[002] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Project Settings > Maps & Modes: Game Instance Class = SLGameInstance, Default GameMode = SLGameMode
2. Content Browser > /Game/SL/Core/002_Architektur > Rechtsklick > Miscellaneous > Data Asset > SLClockSettings > Name DA_ClockSettings
3. DA_ClockSettings öffnen, Startstunde 8 und 48 Minuten eintragen, speichern

7. ASSETS UND QUELLEN
- Keine Assets nötig.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Core.002.ServiceNeverNull: jede Schnittstelle ohne Anbieter abfragen → Null-Implementierung, kein nullptr
2. SL.Core.002.ServiceOverride: echten Dienst anmelden und erneut abfragen → echter Dienst kommt zurück
3. SL.Core.002.ClockDay: 48 min mit Zeitfaktor 60 simulieren → 24 HourChanged-Ereignisse, Fehler unter 0,1 s
4. SL.Core.002.BusThroughput: 1.000 Ereignisse mit 5 Empfängern senden → max. 0,5 ms, 5.000 Aufrufe
5. SL.Core.002.BusUnsubscribeInCallback: Empfänger meldet sich im Aufruf ab → kein Absturz, danach 0 weitere Aufrufe
6. SL.Core.002.BusDeadListener: Empfänger zerstören, Ereignis senden → Eintrag wird entfernt, kein Absturz

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Subsystem-Reihenfolge ist nicht garantiert: Abhängigkeiten mit Collection.InitializeDependency erzwingen.
- Ereignisse aus Worker-Threads: mit ensure melden und auf den Game Thread umleiten.
- Uhr läuft beim Pausieren weiter, wenn Tick während Pause aktiv ist. IsTickableWhenPaused auf false setzen.

11. ABNAHME-CHECKLISTE
[ ] Kein SL-Modul außer SLCore wird von SLCore eingebunden
[ ] Jede Schnittstelle stimmt Zeichen für Zeichen mit Master 4.1 überein
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 002

##### ANFANG MODUL 003
MODUL 003: EINGABE
Meilenstein M1 (Prototyp) | Bereich SLCore | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine Eingabeschicht mit Enhanced Input für Tastatur, Maus und Gamepad, die Kontexte wechselt und frei belegbar ist.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 001 Projekt, 002 Architektur
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- Verzögerung vom Tastendruck bis zur Reaktion: max. 3 Frames (50 ms)
- 6 Kontexte: OnFoot, Vehicle, Air, Water, Aim, UI. Wechsel in 1 Frame.
- Gerätewechsel zwischen Tastatur und Gamepad: Symbole ändern sich in max. 100 ms
- Totzone der Sticks 0,15, Antwortkurve Exponent 1,5, beides einstellbar von 0,05 bis 0,40 und 1,0 bis 3,0
- Tippen und Halten: Grenze 0,25 s, einstellbar 0,15 bis 0,60 s
- Alle 42 Aktionen frei belegbar, Konflikte werden in max. 1 Frame gemeldet
- Eingabepuffer 150 ms für Springen und Interagieren

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCore/Public und Private | Inhalte: Content/SL/Core/003_Eingabe/
- SLCore/Public/Input/SLInputConfig.h: USLInputConfig (Tag zu UInputAction)
- SLCore/Public/Input/SLInputComponent.h: USLInputComponent (UEnhancedInputComponent)
- ASLPlayerController (APlayerController)
- USLInputContextStack: Push und Pop mit Priorität
- USLKeybindSettings auf Basis von UEnhancedInputUserSettings
- Data Assets und Inhalte: DA_InputConfig_Default, IA_Move, IA_Look, IA_Jump, IA_Interact, IA_Throttle, IA_Brake, IA_Steer, IA_Handbrake und weitere
- Data Assets und Inhalte: IMC_OnFoot, IMC_Vehicle, IMC_Air, IMC_Water, IMC_Aim, IMC_UI
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Aktionsliste mit 42 Einträgen als Tabelle ausgeben: Tag, Werttyp, Taste, Gamepad-Taste
2. USLInputConfig und USLInputComponent mit BindByTag schreiben
3. Kontextstapel schreiben: oberster Kontext gewinnt, UI sperrt Bewegung
4. Eingabepuffer für die Tags Jump und Interact ergänzen
5. Umbelegung mit Konfliktprüfung und Rücksetzen auf Standard bauen
6. Geräteerkennung über UInputDeviceSubsystem anbinden [PRÜFEN: Delegate-Name]
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[003] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Content Browser > /Game/SL/Core/003_Eingabe > Rechtsklick > Input > Input Action: IA_Move anlegen, Value Type Axis2D
2. Übrige Aktionen genauso anlegen, Digital für Tasten, Axis1D für Gas und Bremse
3. Rechtsklick > Input > Input Mapping Context: IMC_OnFoot anlegen, mit + die Aktionen und Tasten zuweisen
4. Bei IA_Move für W, A, S, D die Modifier Swizzle Input Axis Values und Negate setzen
5. Project Settings > Input: Default Player Input Class = EnhancedPlayerInput, Default Input Component Class = SLInputComponent

7. ASSETS UND QUELLEN
- Tasten- und Gamepad-Symbole: eigene Vektorzeichnungen ohne Herstellerlogos, 128 x 128 px
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 10 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Core.003.BindByTag: Tag Jump auslösen → gebundene Funktion genau 1-mal aufgerufen
2. SL.Core.003.ContextPriority: OnFoot und UI aktiv, W drücken → keine Bewegung
3. SL.Core.003.DeadZone: Stickwert 0,14 und 0,16 → 0 und größer 0
4. SL.Core.003.HoldVsTap: Taste 0,20 s und 0,30 s halten → Tippen und Halten korrekt erkannt
5. SL.Core.003.RemapConflict: Springen auf Taste von Interagieren legen → Konflikt gemeldet, alte Belegung bleibt
6. SL.Core.003.InputBuffer: Springen 140 ms vor der Landung drücken → Sprung wird ausgeführt

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Kontext doppelt hinzugefügt: Aktion feuert zweimal. Stapel prüft auf Duplikate.
- Fokusverlust mit gedrückter Taste: beim Verlassen des Fensters alle Aktionen beenden.
- Tastaturen mit QWERTZ und QWERTY: physische Tastenposition nutzen, Anzeige nach Layout.

11. ABNAHME-CHECKLISTE
[ ] Alle 42 Aktionen mit Tastatur und mit Gamepad ausgelöst
[ ] Geänderte Belegung bleibt nach Neustart erhalten
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 003

##### ANFANG MODUL 006
MODUL 006: DATENMODELL
Meilenstein M1 (Prototyp) | Bereich SLCore | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue ein zentrales Datenmodell, in dem jede Zahl und jeder Inhalt als geprüftes Data Asset mit fester ID liegt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 001 Projekt, 002 Architektur
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- 10.000 Definitionen indexiert in max. 300 ms beim Start
- Abruf einer geladenen Definition per ID: max. 1 µs
- Asynchrones Laden eines Bündels mit 50 Assets: 0 Frames über 20 ms
- Prüfung aller Daten im Editor: max. 60 s, 100 % der Pflichtfelder
- CSV-Import von 1.000 Zeilen in max. 10 s mit Zeilennummer bei Fehlern
- IDs sind eindeutig: 0 Duplikate, Format Bereich.Name, max. 64 Zeichen
- Umbenannte IDs werden über eine Weiterleitungstabelle gefunden, bis zu 5 Schritte

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCore/Public und Private | Inhalte: Content/SL/Core/006_Datenmodell/
- USLDefinition (UPrimaryDataAsset): Id, DisplayName, Tags, IsDataValid
- USLAssetManager (UAssetManager)
- USLDataRegistry (UGameInstanceSubsystem): Find<T>, LoadAsync, Release
- SLEditor: USLDefinitionValidator (UEditorValidatorBase), USLCsvImporter
- Abgeleitete Klassen: USLVehicleDef, USLCharacterDef, USLItemDef, USLMissionDef, USLShopDef, USLRegionDef
- Data Assets und Inhalte: DA_IdRedirects, DA_Region_PortHalden, DA_Vehicle_Limousine, DA_Char_Mara
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. USLDefinition mit ID, Anzeigename als FText und Tags schreiben
2. USLAssetManager einrichten, Primary Asset Types je Klasse in DefaultGame.ini eintragen
3. Registry mit Index über FPrimaryAssetId und asynchronem Laden über FStreamableManager schreiben
4. Validator schreiben: Pflichtfelder, Grenzen, Einheiten, doppelte IDs, harte Referenzen über 10 MB
5. CSV-Importer schreiben: Kopfzeile = Feldnamen, Fehlerliste statt Abbruch
6. Je Klasse ein Beispiel-Asset mit den Referenzwerten aus Master 1.4 anlegen
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[006] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Project Settings > Asset Manager > Primary Asset Types to Scan: je Klasse einen Eintrag mit Verzeichnis /Game/SL anlegen
2. Project Settings > Engine > General Settings: Asset Manager Class = SLAssetManager
3. Rechtsklick > Miscellaneous > Data Asset > SLVehicleDef > DA_Vehicle_Limousine, Masse 1500 kg eintragen
4. Rechtsklick auf /Game/SL > Validate Assets in Folder, Message Log prüfen

7. ASSETS UND QUELLEN
- Nur Datensätze, eigene Erstellung.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: kein eigenes Laufzeitbudget
- VRAM: kein eigener Bedarf | RAM: max. 100 MB

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Core.006.UniqueIds: zwei Assets mit gleicher ID prüfen → Validator meldet beide Pfade
2. SL.Core.006.FindSpeed: 100.000 Abrufe → Mittel max. 1 µs
3. SL.Core.006.AsyncLoadHitch: 50 Assets laden → längster Frame unter 20 ms
4. SL.Core.006.RedirectChain: ID über 3 Umbenennungen suchen → aktuelles Asset gefunden
5. SL.Core.006.CsvBadRow: CSV mit Fehler in Zeile 17 → 999 Zeilen importiert, Meldung nennt Zeile 17
6. SL.Core.006.RangeCheck: Masse -5 kg eintragen → Validierung schlägt fehl

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Harte Referenzen ziehen ganze Städte in den Speicher. Size Map kontrollieren und TSoftObjectPtr nutzen.
- Zirkuläre Weiterleitungen: nach 5 Schritten abbrechen und melden.
- Data Assets sind im Paket schreibgeschützt. Laufzeitwerte nie in der Definition ändern.

11. ABNAHME-CHECKLISTE
[ ] Kein Gameplay-Wert steht als Zahl im C++-Code
[ ] Validierung über /Game/SL endet mit 0 Fehlern
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 006

##### ANFANG MODUL 009
MODUL 009: TERRAIN
Meilenstein M1 (Prototyp) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue ein begehbares und befahrbares M1-Gelände von 500 x 500 m mit Oberflächenabfrage für Reifen, Schritte und Klang.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 001 Projekt, 006 Datenmodell
- Stellt bereit: ISLSurfaceQuery mit QuerySurface(FVector) FSLSurfaceState

3. FUNKTIONEN MIT MESSWERTEN
- Landschaft 505 x 505 Vertices, Raster 1 m, Höhenauflösung max. 1 cm
- Ebene Bauzone 300 x 300 m, Gefälle max. 2 %, Rand mit Hügeln bis 25 m
- 8 Oberflächentypen: Asphalt 1,00, Beton 0,95, Pflaster 0,85, Kies 0,65, Gras 0,55, Erde 0,60, Sand 0,45, Schlamm 0,35 (Reibfaktor)
- Oberflächenabfrage: max. 3 µs je Aufruf, 400 Abfragen je Frame
- Höhenfehler zwischen Bild und Kollision: max. 2 cm
- Nanite-Landschaft: keine sichtbaren Sprünge ab 10 m Entfernung
- Import von 16-Bit-Höhenkarten in max. 30 s

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/009_Terrain/
- USLSurfaceSubsystem (UWorldSubsystem), implementiert ISLSurfaceQuery
- SLWorld/Public/SLSurfaceTypes.h: Zuordnung EPhysicalSurface zu Gameplay Tag
- SLEditor: USLHeightmapTool (Import und Prüfung)
- Data Assets und Inhalte: DA_SurfaceTable: Reibfaktor, Rollwiderstand, Staubfarbe, Schrittklang je Typ
- Data Assets und Inhalte: PM_Asphalt bis PM_Mud (Physical Materials), LI_Asphalt bis LI_Mud (Layer Infos), M_Landscape
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Oberflächentypen in DefaultEngine.ini und als Physical Materials anlegen
2. DA_SurfaceTable mit den 8 Reibfaktoren füllen
3. Subsystem schreiben: Line Trace nach unten, Physical Material lesen, Tabelle anwenden, Ergebnis je 25-cm-Zelle 0,5 s zwischenspeichern
4. WetnessPct und WaterDepthCm mit 0 füllen, Modul 026 ergänzt sie später
5. Höhenkarte erzeugen oder importieren, Bauzone glätten
6. Debug-Anzeige schreiben: Farbfeld je Oberfläche, Konsolenbefehl sl.Surface.Debug 1
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[009] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. L_M1 öffnen > Modus Landscape (Umschalt+2) > Manage > New: Section Size 63x63, 1 Section je Component, 8 x 8 Components, Scale 100/100/100
2. Sculpt > Flatten: Bauzone auf Höhe 0 ziehen, Rand mit Noise und Smooth formen
3. M_Landscape zuweisen, unter Paint je Layer mit + eine Weight-Blended Layer Info anlegen
4. Landscape auswählen > Details > Nanite > Enable Nanite, dann Build > Build Nanite Data
5. Je Layer Info das passende Physical Material zuweisen

7. ASSETS UND QUELLEN
- Bodentexturen: Megascans über Fab, 8 Flächen, 2K, Lizenz in LICENSES.csv
- Höhenkarte: eigene Erstellung, 505 x 505 px, 16 Bit
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,40 ms (Geometrie)
- CPU: 0,10 ms (Streaming)
- VRAM: max. 300 MB | RAM: max. 400 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.009.SurfaceType: je Oberfläche 10 Punkte abfragen → 80 von 80 Tags richtig
2. SL.World.009.FrictionValues: Reibwert aller 8 Typen lesen → entspricht DA_SurfaceTable
3. SL.World.009.QueryCost: 400 Abfragen in einem Frame → max. 1,2 ms ohne, 0,2 ms mit Zwischenspeicher
4. SL.World.009.HeightMatch: 100 Punkte Bild gegen Kollision messen → Abweichung max. 2 cm
5. SL.World.009.OutsideWorld: Abfrage außerhalb der Karte → Null-Oberfläche, Reibwert 1,0, kein Absturz

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Landscape-Größe passt nicht zur Höhenkarte: 505 x 505 genau einhalten.
- Physical Material fehlt auf Meshes: Typ „Asphalt“ als Rückfall und Log-Warnung.
- Nanite-Daten nach jeder Sculpt-Änderung neu bauen, sonst passen Bild und Kollision nicht.

11. ABNAHME-CHECKLISTE
[ ] Figur und Auto erreichen jeden Punkt der Bauzone
[ ] sl.Surface.Debug zeigt alle 8 Typen richtig an
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 5 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 009

##### ANFANG MODUL 013
MODUL 013: GEBÄUDE
Meilenstein M1 (Prototyp) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue einen glaubwürdigen Straßenblock aus modularen Nanite-Gebäuden samt Fahrbahn, Bordstein und Gehweg.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 001 Projekt, 006 Datenmodell
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- 1 Block von 90 x 60 m mit 12 Gebäuden aus mindestens 40 Modulteilen
- Maße: Geschoss 3,2 m, Tür 2,1 x 0,95 m, Bordstein 14 cm, Fahrspur 3,25 m, Gehweg 3,0 m
- Texturdichte: 1.024 px je m bis 3 m Höhe, 512 px je m darüber
- Nanite auf 100 % der festen Teile, Bild bei 1440p max. 0,80 ms
- Wiederholung: gleiche Fassade frühestens nach 60 m
- Kollision: Figur bleibt an 0 von 200 Teststellen hängen
- Fensterglas mit simuliertem Innenraum, max. 0,1 ms für alle Fenster

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/013_Gebaeude/
- ASLBuilding (AActor): baut Fassade aus USLBuildingDef mit Instanced Static Meshes
- USLBuildingDef (USLDefinition): Geschosse, Achsen, Stil, Dachtyp
- USLFacadeBuilder: reine Logik ohne Actor, testbar
- Data Assets und Inhalte: DA_Building_PH_01 bis _12, SM_Wall_*, SM_Window_*, SM_Door_*, SM_Curb, SM_Road_Straight, SM_Road_Corner, SM_Sidewalk
- Data Assets und Inhalte: M_Facade, M_WindowInterior, je Stil 3 Materialinstanzen
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Raster festlegen: 50 cm horizontal, 3,2 m vertikal, alle Teile mit Pivot unten links
2. USLFacadeBuilder schreiben: Eingabe Definition und Zufallswert, Ausgabe Liste aus Teil und Transform
3. ASLBuilding schreiben: Liste in UInstancedStaticMeshComponent je Teil umsetzen
4. Straßenquerschnitt bauen: 2 Fahrspuren, 2 Parkstreifen je 2,2 m, 2 Gehwege
5. Fenstermaterial mit Interior-Mapping schreiben, 8 Zimmervarianten
6. Block in L_M1 platzieren und 12 Definitionen anlegen
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[013] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Static Meshes importieren: Import > FBX, „Build Nanite“ an, „Generate Missing Collision“ aus
2. Je Mesh im Static Mesh Editor > Collision > Add Box Simplified Collision, Größe anpassen
3. BP_Building aus ASLBuilding ableiten, in L_M1 ziehen, Building Def zuweisen
4. Straßenteile mit Snap 50 cm aneinandersetzen, End-Taste zum Aufsetzen nutzen
5. Ansichtsmodus > Nanite Visualization > Overview: alle festen Teile müssen erscheinen

7. ASSETS UND QUELLEN
- Fassadenteile: Fab (Standard-Lizenz) oder eigene Modelle, mindestens 40 Teile
- Straßen- und Betontexturen: Megascans über Fab, 2K
- Firmenschilder und Namen: eigene Erstellung
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,80 ms (Geometrie)
- CPU: kein eigenes Laufzeitbudget
- VRAM: max. 900 MB | RAM: max. 900 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.013.FacadeDeterministic: gleiche Definition, gleicher Zufallswert, 10 Läufe → identische Teileliste
2. SL.World.013.FacadeNoGaps: 12 Gebäude auf Lücken über 1 cm prüfen → 0 Lücken
3. SL.World.013.CurbHeight: Bordstein an 20 Stellen messen → 14 cm, Abweichung max. 0,5 cm
4. SL.World.013.CollisionWalk: Kapsel an 200 Wandstellen entlangschieben → 0 Hänger
5. SL.World.013.NaniteCoverage: alle festen Meshes prüfen → 100 % mit Nanite

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Masked-Materialien auf Nanite kosten viel. Geländer als echte Geometrie bauen.
- Z-Fighting zwischen Fahrbahn und Markierung: Markierung als Decal oder im Material.
- Negative Skalierung dreht Normalen um. Gespiegelte Teile als eigenes Mesh ablegen.

11. ABNAHME-CHECKLISTE
[ ] Rundgang um den Block zeigt keine Lücke und keine schwebenden Teile
[ ] Türen und Bordsteine passen zu Figur und Auto
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 5 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 013

##### ANFANG MODUL 021
MODUL 021: BELEUCHTUNG
Meilenstein M1 (Prototyp) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine physikalische Beleuchtung mit Sonne, Mond, Himmel und Lumen, die 24 Stunden ohne Bruch durchläuft.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 001 Projekt, 006 Datenmodell, 013 Gebäude
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- Sonne mittags 100.000 lx, 10 Grad über Horizont ca. 20.000 lx, unter -1 Grad 0 lx
- Vollmond 0,2 lx, Sternenhimmel als Grundlicht max. 0,002 lx
- Farbtemperatur: mittags 5.500 K, bei 5 Grad Sonnenhöhe ca. 2.500 K aus der Atmosphäre
- Tageslauf: Sonnenstand jede Frame weich, max. 0,05 Grad je Frame
- Lumen: Lichtwechsel im Innenhof sichtbar in max. 0,5 s
- Schatten: scharf bis 60 m, Halbschatten passend zu 0,53 Grad Sonnendurchmesser
- Wechsel Sonne zu Mond ohne Helligkeitssprung über 10 % je Sekunde

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/021_Beleuchtung/
- ASLSkyRig (AActor): DirectionalLight Sonne und Mond, SkyAtmosphere, SkyLight, ExponentialHeightFog
- USLSunMath: Sonnenstand aus Breite, Tag, Stunde (reine Funktionen)
- ASLPostProcessBase: Grundeinstellungen für Lumen und Belichtung
- Data Assets und Inhalte: DA_LightSettings: Breite 33 Grad, Lux-Kurven, Mondphase, Nebeldichte
- Empfängt SL.Event.Time.HourChanged (int32 Hour) von Modul 002

5. ABLAUF
1. USLSunMath schreiben und gegen Tabellenwerte testen
2. ASLSkyRig aufbauen: beide Richtungslichter als Atmosphere Sun Light mit Index 0 und 1
3. Lux-Kurven aus DA_LightSettings lesen, nie Lichtfarbe von Hand mischen
4. SkyLight auf Real Time Capture stellen
5. Lumen mit Hardware-Raytracing einstellen, Reflexionen über Lumen
6. Virtual Shadow Maps: Zwischenspeicher bei langsamer Sonne schonen, Sonne in Schritten von 0,05 Grad drehen
7. Kosten messen und Final Gather Quality anpassen, bis das Budget passt
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[021] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Alle vorhandenen Lichter in L_M1 löschen, BP_SkyRig in die Karte ziehen
2. Project Settings > Rendering: Extend default luminance range in Auto Exposure settings aktivieren
3. Post Process Volume einfügen > Infinite Extent (Unbound) an > Global Illumination Method Lumen
4. Post Process Volume > Exposure: Metering Mode Auto Exposure Histogram, Min EV100 -4, Max EV100 16
5. Ansichtsmodus > Lumen > Surface Cache: rosa Flächen suchen und Meshes korrigieren

7. ASSETS UND QUELLEN
- Mondtextur: NASA-Bildmaterial (gemeinfrei) oder eigene Erstellung
- Keine HDRI-Himmel, alles aus SkyAtmosphere
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 3,60 ms (Lumen) + 1,30 ms (Schatten)
- CPU: kein eigenes Laufzeitbudget
- VRAM: max. 1.200 MB | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.021.SunLux: Beleuchtungsstärke um 12 Uhr auf waagerechter Fläche messen → 100.000 lx, Abweichung max. 5 %
2. SL.Render.021.SunAngle: Sonnenhöhe für 24 Stunden mit Tabelle vergleichen → Fehler max. 0,5 Grad
3. SL.Render.021.NightLevel: Mitternacht bei Vollmond messen → 0,2 lx, Abweichung max. 0,05 lx
4. SL.Render.021.NoPop: 24 h im Zeitraffer aufnehmen → kein Helligkeitssprung über 10 % je Sekunde
5. SL.Render.021.GpuCost: Messroute mittags und nachts → Lumen max. 3,60 ms, Schatten max. 1,30 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Sonne in festen Einheiten statt Lux: alle Materialien wirken falsch. Intensity Units prüfen.
- Zu viele kleine Meshes erzeugen Lumen-Lücken. Dünne Wände mindestens 10 cm dick bauen.
- Bewegte Sonne macht Schatten-Zwischenspeicher ungültig: Kosten bei Zeitfaktor 60 sind höher und kein Fehler.

11. ABNAHME-CHECKLISTE
[ ] Zeitraffer über 24 h ohne Flackern und schwarze Bilder
[ ] Weißes Blatt und graue Karte sehen mittags und im Schatten richtig belichtet aus
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 5 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 021

##### ANFANG MODUL 025
MODUL 025: MATERIALIEN
Meilenstein M1 (Prototyp) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine kleine Familie von Substrate-Mastermaterialien, aus denen alle Oberflächen des Spiels als Instanzen entstehen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 001 Projekt, 006 Datenmodell, 013 Gebäude
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- Max. 12 Mastermaterialien für das ganze Spiel, alle Varianten als Instanzen
- Grundfarbe zwischen 0,02 und 0,90 linear, Metalle 0,50 bis 1,00, sonst Warnung
- Texturdichte 512 px je m, Nahobjekte 1.024 px je m, Abweichung max. 20 %
- Materialkosten auf der Messroute max. 1,20 ms
- Max. 1.500 Shader-Permutationen je Mastermaterial
- Texturspeicher max. 2.300 MB, 0 Frames mit sichtbar unscharfen Texturen länger als 0,5 s
- Gemeinsame Parameter Nässe, Schmutz, Alter: je 0 bis 1, global und je Objekt steuerbar

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/025_Materialien/
- SLRender/Public/SLMaterialParams.h: Namen aller Parameter als Konstanten
- USLMaterialParameterSubsystem: setzt die Material Parameter Collection
- SLEditor: USLMaterialAudit prüft Grundfarbe, Dichte, Permutationen
- Data Assets und Inhalte: M_Opaque, M_Masked, M_Glass, M_CarPaint, M_Skin, M_Cloth, M_Foliage, M_Landscape, M_Decal, M_Emissive, M_Water, M_Hair
- Data Assets und Inhalte: MPC_World (Nässe, Schmutz, Tageszeit, Wind), MF_Wetness, MF_Dirt, MF_Triplanar
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Parameterliste festlegen und als C++-Konstanten anlegen
2. MPC_World und die gemeinsamen Material Functions bauen
3. M_Opaque mit Substrate Slab BSDF aufbauen, dann die übrigen ableiten
4. Autolack als 2 Schichten bauen: Grundschicht mit Flakes, Klarlack mit Rauheit 0,03 bis 0,10
5. Audit-Werkzeug schreiben und auf alle Materialien aus Modul 013 anwenden
6. Platzhalter in Modul 009 und 013 durch Instanzen ersetzen
7. Messroute fahren, teuerste 10 Materialien melden und vereinfachen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[025] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Project Settings > Rendering > Substrate aktiv prüfen
2. Rechtsklick > Material > Name M_Opaque, im Graph „Substrate Slab BSDF“ einfügen und mit Front Material verbinden
3. Parameter anlegen: Rechtsklick auf Textur > Convert to Parameter, Gruppe und Reihenfolge setzen
4. Rechtsklick auf M_Opaque > Create Material Instance > MI_Concrete_01, Parameter-Haken setzen
5. Ansichtsmodus > Optimization Viewmodes > Shader Complexity und Substrate prüfen

7. ASSETS UND QUELLEN
- Scans: Megascans über Fab, 2K, nur benötigte Kanäle
- Autolack, Glas, Schilder: eigene Erstellung
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 1,20 ms (Materialien)
- CPU: kein eigenes Laufzeitbudget
- VRAM: max. 2.300 MB | RAM: max. 800 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.025.AlbedoRange: alle Instanzen prüfen → 0 Werte außerhalb von 0,02 bis 0,90
2. SL.Render.025.TexelDensity: 100 Meshes messen → 95 % innerhalb von 20 % Abweichung
3. SL.Render.025.PermutationLimit: Permutationen zählen → jedes Material unter 1.500
4. SL.Render.025.WetnessParam: Nässe global von 0 auf 1 setzen → alle 12 Materialien reagieren
5. SL.Render.025.TexturePool: Messroute mit stat streaming → max. 2.300 MB, kein „Over Budget“

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zu viele Static Switches vervielfachen Shader. Lieber Parameter oder eigenes Material.
- Schwarze oder zu helle Grundfarbe bricht Lumen. Audit vor jedem Merge laufen lassen.
- Normal Maps mit falscher Grünrichtung: Import-Option Flip Green Channel prüfen.

11. ABNAHME-CHECKLISTE
[ ] Keine Platzhalter-Materialien mehr in L_M1
[ ] Audit endet mit 0 Fehlern
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 5 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 025

##### ANFANG MODUL 029
MODUL 029: KAMERA
Meilenstein M1 (Prototyp) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine Kamera mit sanften Modi für Laufen, Fahren und Zielen, die nie in Wände gerät und automatisch belichtet.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 002 Architektur, 003 Eingabe, 021 Beleuchtung
- Stellt bereit: ISLCameraDirector mit PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- Modi: OnFoot 3,2 m Abstand, Vehicle 6,5 m, Aim 1,4 m, Interior 2,0 m, Cinematic frei
- Sichtfeld: zu Fuß 75 Grad, Auto 80 Grad bei 0 km/h bis 95 Grad bei 200 km/h
- Moduswechsel in 0,25 bis 0,60 s ohne Ruck, max. 720 Grad/s Drehung
- Kollision mit Kugel von 12 cm Radius, 0 Frames innerhalb von Wänden
- Belichtung: EV100 -4 bis 16, Aufhellen in 3 s, Abdunkeln in 1 s
- Nachlauf im Auto: 0,35 s, Rückstellung nach 2,0 s ohne Eingabe
- Post-Effekte zusammen max. 0,50 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/029_Kamera/
- ASLPlayerCameraManager (APlayerCameraManager), implementiert ISLCameraDirector
- USLCameraMode (UObject): Berechnung je Modus
- FSLCameraView: Ort, Drehung, Sichtfeld, Schärfeabstand
- Data Assets und Inhalte: DA_CameraMode_OnFoot, _Vehicle, _Aim, _Interior, _Cinematic
- Empfängt SL.Event.Character.Switched (FName) von Modul 040
- Empfängt SL.Event.Vehicle.Entered (Actor) von Modul 050
- Empfängt SL.Event.Vehicle.Exited (Actor) von Modul 050

5. ABLAUF
1. USLCameraMode mit Update(DeltaTime) und Blend-Gewicht schreiben
2. Modus-Stapel mit PushMode und PopMode nach Master-Schnittstelle bauen
3. Kollision schreiben: Kugel-Sweep plus 4 Vorhersage-Strahlen, sofort heran, weich zurück
4. Fahrzeugkamera an Geschwindigkeit und Querbeschleunigung koppeln, max. 3 Grad Neigung
5. Belichtung, Bewegungsunschärfe 0,4 und leichte Vignette einstellen, abschaltbar für Modul 098
6. Kameraerschütterung mit UCameraShakeBase bauen, Stärke 0 bis 1
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[029] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. ASLPlayerController > Player Camera Manager Class = SLPlayerCameraManager
2. Je Modus ein Data Asset anlegen: Rechtsklick > Miscellaneous > Data Asset > SLCameraMode
3. Werte für Abstand, Höhe, Schulterversatz und Sichtfeld eintragen
4. Im Post Process Volume aus Modul 021: Speed Up 3, Speed Down 1 setzen
5. PIE starten, sl.Camera.Debug 1 eingeben und Kollisionsstrahlen ansehen

7. ASSETS UND QUELLEN
- Keine Fremd-Assets.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,50 ms (Post und TSR)
- CPU: 0,10 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 10 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.029.NoWallClip: 500 Zufallspositionen im Block, 360 Grad drehen → 0 Frames in Geometrie
2. SL.Render.029.BlendTime: OnFoot zu Vehicle wechseln → 0,60 s, Abweichung max. 5 %
3. SL.Render.029.FovSpeed: 0, 100 und 200 km/h setzen → 80, 87,5 und 95 Grad
4. SL.Render.029.StackOrder: Aim über OnFoot legen und entfernen → Kamera kehrt zu OnFoot zurück
5. SL.Render.029.ExposureTime: von 100.000 lx in dunklen Raum wechseln → Zielbelichtung nach 3 s, Abweichung max. 10 %

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Kamera zuckt an schmalen Pfosten: Objekte unter 20 cm Breite ignorieren.
- Gier-Sprung bei 180 Grad: Winkel mit FMath::FindDeltaAngleDegrees führen.
- Kamera vor dem Charakter-Update berechnet: 1 Frame Zittern. Tick-Gruppe TG_PostUpdateWork nutzen.

11. ABNAHME-CHECKLISTE
[ ] 10 min Laufen und Fahren ohne Ruckler und Wanddurchsicht
[ ] Alle Effekte einzeln abschaltbar
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 5 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 029

##### ANFANG MODUL 031
MODUL 031: LAUFEN
Meilenstein M1 (Prototyp) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine Spielfigur, die mit Gewicht geht, rennt, springt und auf jeder Stufe sauber steht.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 002 Architektur, 003 Eingabe, 006 Datenmodell, 029 Kamera
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLInteractable (Modul 050, bis dahin Null-Implementierung): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- Tempo: Gehen 1,4 m/s, Joggen 3,5 m/s, Sprint 6,5 m/s
- Beschleunigen von 0 auf Joggen in 0,35 s, Anhalten aus Sprint in 1,8 m
- Sprung 0,55 m hoch, aus Sprint 4,3 m weit
- Treppen bis 20 cm Stufenhöhe ohne Tempoverlust, Hindernisse bis 45 cm übersteigen, Hang bis 44 Grad
- Fuß-IK: Abstand Sohle zum Boden max. 1,5 cm, Fußrutschen max. 3 cm je Schritt
- Oberfläche wirkt: Sand -20 % Tempo, Schlamm -30 %, nasser Boden +15 % Anhalteweg
- Interaktion: nächstes Ziel in 2,0 m und 60 Grad Blickwinkel, Suche max. 0,02 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/031_Laufen/
- ASLCharacter (ACharacter), USLCharacterMovement (UCharacterMovementComponent)
- USLFootIKComponent, USLInteractionComponent
- USLLocomotionAnimInstance (UAnimInstance, thread-sicher)
- Data Assets und Inhalte: DA_Movement_Default, ABP_Character, BS_Locomotion, CR_FootIK, BP_Character_Mara
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. USLCharacterMovement ableiten, eigene Bewegungsmodi als Custom Movement Mode vorbereiten
2. Tempo, Beschleunigung und Bremsweg aus DA_Movement_Default lesen
3. Oberfläche je 0,1 s abfragen und Tempo anpassen
4. Animationswerte in NativeThreadSafeUpdateAnimation berechnen
5. Fuß-IK im Control Rig bauen: 2 Strahlen, Becken absenken bis 25 cm
6. Interaktion mit ISLInteractable und Eingabe IA_Interact verbinden
7. Eingaben aus Modul 003 binden, Kameramodus OnFoot setzen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[031] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. MetaHuman Creator im Editor öffnen, eigene Figur Mara erstellen, Export Quality „High“ zusammenstellen
2. BP_Character_Mara aus ASLCharacter ableiten, Skeletal Mesh und ABP_Character zuweisen
3. Rechtsklick > Animation > Blend Space: BS_Locomotion mit Richtung -180 bis 180 und Tempo 0 bis 650
4. ABP_Character: Blend Space, danach Control-Rig-Knoten CR_FootIK einfügen
5. SLGameMode: Default Pawn Class = BP_Character_Mara, Player Start in L_M1 setzen

7. ASSETS UND QUELLEN
- Figur: MetaHuman, eigene Gestaltung ohne reales Vorbild
- Lauf-Animationen: Game Animation Sample von Epic (Fab) oder eigene Aufnahmen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,20 ms (Animation) + 0,10 ms (Physik)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.031.WalkSpeeds: je Tempo 10 m messen, 10 Läufe → 1,4, 3,5 und 6,5 m/s, Abweichung max. 5 %
2. SL.Character.031.StopDistance: aus Sprint loslassen → 1,8 m, Abweichung max. 5 %
3. SL.Character.031.JumpHeight: 10 Sprünge → 0,55 m, Abweichung max. 5 %
4. SL.Character.031.StairClimb: Treppe mit 20 Stufen à 18 cm → Tempo sinkt höchstens 5 %, kein Stopp
5. SL.Character.031.FootGap: 60 s über Bordstein und Hang laufen → Fußabstand max. 1,5 cm in 98 % der Frames
6. SL.Character.031.SandSlow: auf Sand joggen → 2,8 m/s, Abweichung max. 5 %

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Figur schwebt auf Kanten: Perch Radius Threshold auf 15 cm setzen.
- Zittern auf fahrenden Autos: Based Movement testen, bei Tempo über 10 km/h in Ragdoll-Zustand übergeben (Modul 038).
- Figur bleibt in Türrahmen hängen: Kapselradius 34 cm nicht vergrößern.

11. ABNAHME-CHECKLISTE
[ ] 5 min Laufen im Block ohne Hänger
[ ] Figur steht auf Bordstein und Treppe mit beiden Füßen auf
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 031

##### ANFANG MODUL 041
MODUL 041: FAHRPHYSIK
Meilenstein M1 (Prototyp) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine messbar realistische Fahrphysik mit Einzelradaufhängung, Reifenmodell und Gewichtsverlagerung.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 003 Eingabe, 006 Datenmodell, 009 Terrain, 029 Kamera
- Stellt bereit: ISLVehicleSim mit SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState

3. FUNKTIONEN MIT MESSWERTEN
- Limousine 1.500 kg: 0-100 km/h in 7,5 s, Spitze 210 km/h
- Bremsweg aus 100 km/h: 38 m trocken, 55 m nass
- Querbeschleunigung max. 0,90 g trocken, 0,62 g nass, Kreis mit 50 m Radius
- Federweg 18 cm je Rad, Eigenfrequenz 1,3 Hz vorn und 1,5 Hz hinten
- Nicken beim Vollbremsen 1,5 bis 2,5 Grad, Wanken bei 0,8 g 3 bis 4 Grad
- Lenkung 540 Grad je Seite am Lenkrad, 35 Grad am Rad, bei 150 km/h auf 8 Grad begrenzt
- ABS und Traktionshilfe, je abschaltbar: ohne ABS Bremsweg +15 %
- 80 fahrende Autos in max. 1,50 ms auf dem kritischen Pfad

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/041_Fahrphysik/
- ASLVehicle (APawn), USLVehicleMovement (UChaosWheeledVehicleMovementComponent), implementiert ISLVehicleSim
- USLWheelFront, USLWheelRear (UChaosVehicleWheel)
- USLTireModel: Reibwert aus Schlupf, Last und Oberfläche (reine Funktionen)
- SLTests: FSLVehicleTestRig fährt Messläufe ohne Spieler
- Data Assets und Inhalte: DA_VehiclePhys_Limousine: Masse, Schwerpunkt 0,55 m, Drehmoment 260 Nm, 6 Gänge, Achslast 55 zu 45
- Data Assets und Inhalte: DA_TireCurve_Road, L_Test_041 mit 1 km Gerade und Kreis
- Sendet SL.Event.Vehicle.Impact (FSLHitInfo) für Modul 048, 057, 060, 061, 093
- Empfängt SL.Event.Weather.Changed (FSLWeatherState) von Modul 023

5. ABLAUF
1. USLTireModel schreiben: Kraftkurve mit Spitze bei 10 % Schlupf und 8 Grad Schräglauf, danach 25 % Abfall
2. Fahrzeug mit 4 Rädern aufsetzen, Werte aus DA_VehiclePhys_Limousine übernehmen
3. Oberfläche je Rad über ISLSurfaceQuery lesen und Reibwert setzen
4. Anti-Roll-Bars, ABS und Traktionshilfe ergänzen
5. Messstand schreiben: Beschleunigung, Bremsweg, Kreisfahrt, Ergebnis als CSV
6. Werte abstimmen, bis alle Ziele in 10 Läufen passen
7. 80 Testfahrzeuge fahren lassen, Kosten messen. Bei Überschreitung ferne Autos mit weniger Substeps rechnen und Ergebnis in STATUS.md eintragen
8. Aufprall ab 5 km/h als Vehicle.Impact senden
9. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[041] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Fahrzeug-Skeletal-Mesh mit Knochen Root, Wheel_FL, Wheel_FR, Wheel_RL, Wheel_RR importieren
2. Physics Asset öffnen: Karosserie als Box, Räder als Kugel mit Physics Type Kinematic
3. BP_Vehicle_Limousine aus ASLVehicle ableiten, 4 Wheel Setups mit Knochennamen eintragen
4. Rechtsklick > Animation Blueprint auf Basis VehicleAnimationInstance, Knoten Wheel Controller einfügen
5. Project Settings > Physics: Substepping an, Max Substep Delta Time 0,008, Max Substeps 4 [PRÜFEN: Verhalten mit Async Physics]

7. ASSETS UND QUELLEN
- Testwagen: eigenes, markenfreies Modell oder Fab-Modell ohne Herstellerbezug
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 1,50 ms (Physik)
- VRAM: kein eigener Bedarf | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.041.Accel0To100: 10 Läufe → 7,5 s, Abweichung unter 5 %
2. SL.Vehicle.041.BrakeDry: 10 Vollbremsungen aus 100 km/h → 38 m, Abweichung unter 5 %
3. SL.Vehicle.041.BrakeWet: Nässe 100 % über Test-Oberfläche setzen, 10 Läufe → 55 m, Abweichung unter 5 %
4. SL.Vehicle.041.Skidpad: Kreis 50 m Radius trocken → 0,90 g, Abweichung unter 5 %
5. SL.Vehicle.041.RestStability: 60 s im Stand auf 10 % Gefälle mit Handbremse → max. 1 cm Bewegung
6. SL.Vehicle.041.EightyCars: 80 Autos auf dem Testfeld → max. 1,50 ms, sonst Ergebnis dokumentieren

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zittern im Stand: unter 0,5 km/h Haftreibung statt Schlupfmodell rechnen.
- Bildrate darf das Ergebnis nicht ändern: Messläufe bei 30, 60 und 120 FPS vergleichen, max. 2 % Unterschied.
- Schwerpunkt aus dem Mesh ist meist zu hoch. Wert aus dem Data Asset erzwingen.
- Das Plugin ist experimentell: keine Chaos-Klasse außerhalb von USLVehicleMovement verwenden.

11. ABNAHME-CHECKLISTE
[ ] Alle Messwerte als CSV abgelegt
[ ] Fahrgefühl 10 min mit Gamepad und Tastatur geprüft
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 041

##### ANFANG MODUL 050
MODUL 050: EIN- UND AUSSTEIGEN
Meilenstein M1 (Prototyp) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass die Figur sichtbar und ohne Teleport in Fahrzeuge ein- und aussteigen, auch in fremde.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 029 Kamera, 031 Laufen, 041 Fahrphysik
- Stellt bereit: ISLInteractable mit CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- Einsteigen von der Türposition in 1,8 s, Aussteigen in 1,5 s, Abweichung max. 0,2 s
- Einstieg startet aus max. 3 m Entfernung, Figur läuft selbst zur Tür
- Handabstand zum Türgriff max. 2 cm, Gesäß zum Sitz max. 2 cm
- Aussteigen bei bis zu 15 km/h möglich, darüber Sprung mit Sturz
- Freie Seite wird gewählt, wenn die Fahrertür unter 80 cm Platz hat
- Kontrolle über das Auto spätestens 0,3 s nach dem Hinsetzen
- Fremdes Auto öffnen: 2,5 s, erzeugt ein Diebstahl-Ereignis mit Schwere 2

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/050_Ein-und-Aussteigen/
- USLVehicleSeatComponent: Sitze, Türen, Einstiegspunkte
- USLVehicleEntryComponent: Ablaufsteuerung an der Figur
- ESLEntryPhase: Approach, OpenDoor, Sit, CloseDoor, Seated, Exit
- Data Assets und Inhalte: DA_SeatLayout_Sedan, AM_Enter_L, AM_Enter_R, AM_Exit_L, AM_Exit_R, AM_Drive_Idle
- Sendet SL.Event.Vehicle.Entered (Actor) für Modul 029, 093, 094, 097
- Sendet SL.Event.Vehicle.Exited (Actor) für Modul 029, 093, 094, 097
- Sendet SL.Event.Crime.Committed (FSLCrimeEvent) für Modul 061, 062

5. ABLAUF
1. Sitz-Component mit Türwinkel 0 bis 65 Grad und Einstiegspunkten schreiben
2. Phasenablauf als Zustandsmaschine mit Zeitgrenze 5 s je Phase bauen
3. Animationen mit Motion Warping auf Türgriff und Sitz ausrichten
4. Kontrolle übergeben: Pawn wechseln, Kontext Vehicle, Kameramodus Vehicle
5. Hände am Lenkrad per IK führen, Lenkwinkel übernehmen
6. Ereignisse Entered und Exited senden, bei fremdem Besitzer zusätzlich Crime.Committed
7. Abbruch einbauen: Treffer, Tod oder losfahrendes Auto beenden den Ablauf sauber
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[050] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Plugin Motion Warping aktivieren, Editor neu starten
2. Im Fahrzeug-Skelett Sockets anlegen: Seat_Driver, Handle_FL, Handle_FR, Steering_L, Steering_R
3. In AM_Enter_L > Notifies > Add Notify State > Motion Warping, Ziel „DoorHandle“ und „Seat“
4. Türen im Physics Asset als eigene Körper mit Hinge Constraint anlegen
5. PIE: Auto dicht an eine Wand stellen und Einstieg von der Beifahrerseite prüfen

7. ASSETS UND QUELLEN
- Animationen: eigene Aufnahmen oder Fab-Paket mit Spiel-Lizenz
- Türgeräusche: eigene Aufnahme, Platzhalter erlaubt
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (Animation)
- VRAM: kein eigener Bedarf | RAM: max. 30 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.050.EnterTime: 10 Einstiege von der Tür aus → 1,8 s, Abweichung max. 0,2 s
2. SL.Vehicle.050.HandContact: Abstand Hand zu Griff messen → max. 2 cm in 95 % der Fälle
3. SL.Vehicle.050.BlockedDoor: Wand 50 cm neben Fahrertür → Einstieg rechts, Figur rutscht hinüber
4. SL.Vehicle.050.AbortOnMove: Auto fährt in Phase OpenDoor los → Abbruch, Figur steht frei, Steuerung aktiv
5. SL.Vehicle.050.TheftEvent: fremdes Auto nehmen → genau 1 Crime.Committed mit Schwere 2
6. SL.Vehicle.050.ExitMoving: bei 10 und 25 km/h aussteigen → normaler Ausstieg und Sturz

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Beide Türen blockiert: Meldung „Kein Platz“ statt Teleport.
- Ausstieg über Abgrund oder im Wasser: 6 Punkte rund ums Auto prüfen, sonst aufs Dach.
- Auto liegt auf dem Dach: Ausstieg durchs Fenster, 3,0 s.

11. ABNAHME-CHECKLISTE
[ ] 50 Ein- und Ausstiege hintereinander ohne Hänger
[ ] M1 komplett spielbar: laufen, einsteigen, fahren, aussteigen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 050

##### ANFANG MODUL 004
MODUL 004: SPEICHERN
Meilenstein M2 (Lebendiges Viertel) | Bereich SLCore | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue ein Speichersystem, das den Weltzustand ohne spürbaren Stopp sichert und alte Stände weiter lesen kann.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 002 Architektur, 006 Datenmodell
- Stellt bereit: ISLSaveable mit GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- Spielstopp beim Speichern max. 5 ms, gesamter Vorgang max. 1,5 s im Hintergrund
- Laden eines Stands bis zur Spielkontrolle max. 12 s
- Größe je Stand max. 20 MB, komprimiert mit Oodle
- 10 Handplätze, 3 automatische Plätze im Wechsel, automatisch alle 5 min und nach Missionen
- 3 Sicherungen je Platz, defekte Datei wird in max. 1 s erkannt und ersetzt
- Stände der letzten 5 Formatversionen lesbar, Migration max. 2 s

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCore/Public und Private | Inhalte: Content/SL/Core/004_Speichern/
- USLSaveSubsystem (UGameInstanceSubsystem): SaveAsync, LoadAsync, RegisterSaveable
- FSLSaveHeader: Kennung, Version, Zeit, CRC32, Vorschaubild
- FSLSaveBlock: SaveId, Version, Bytes
- USLSaveMigration: Kette von Version n zu n+1
- Data Assets und Inhalte: DA_SaveSettings: Intervall, Plätze, Sperrzeiten
- Sendet SL.Event.Save.Completed (bool) für Modul 097

5. ABLAUF
1. Kopf und Blockformat nach Master 6.6 schreiben
2. Zustände auf dem Game Thread in Blöcke kopieren, max. 1 ms je Frame verteilen
3. Komprimieren, CRC32 und Schreiben mit UE::Tasks im Hintergrund ausführen
4. Datei temporär schreiben, prüfen, dann mit IFileManager::Move umbenennen
5. Laden: Kopf prüfen, Migration anwenden, Blöcke nach Abhängigkeit verteilen
6. Sperrgründe ergänzen: Zwischensequenz, Sturz, aktiver Figurenwechsel
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[004] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > Data Asset > SLSaveSettings > DA_SaveSettings anlegen, Intervall 300 s eintragen
2. Project Settings > Packaging: prüfen, dass Oodle als Kompression aktiv ist
3. PIE starten, sl.Save.Slot 1 und sl.Load.Slot 1 eingeben, Output Log prüfen
4. Ordner Saved/SaveGames öffnen und Dateigröße kontrollieren

7. ASSETS UND QUELLEN
- Keine Assets nötig. Vorschaubild 512 x 288 px entsteht aus dem laufenden Bild.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Streaming)
- VRAM: kein eigener Bedarf | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Core.004.RoundTrip: 500 Objekte speichern und laden → alle Werte identisch
2. SL.Core.004.HitchTime: speichern während der Fahrt → längster Zusatzstopp max. 5 ms
3. SL.Core.004.CorruptFile: 1 Byte ändern und laden → CRC-Fehler, Sicherung geladen
4. SL.Core.004.PowerLoss: Vorgang nach 50 % abbrechen → alter Stand unverändert lesbar
5. SL.Core.004.Migration: Stand der Version n-5 laden → Werte korrekt, max. 2 s
6. SL.Core.004.UnknownBlock: Block eines fehlenden Moduls laden → übersprungen, Warnung im Log

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zeiger speichern ist verboten. Nur IDs aus Modul 006 und FGuid schreiben.
- Datenträger voll: Meldung anzeigen, alten Stand behalten.
- Speichern im Fahrzeug: Fahrzeug, Sitz und Tempo gehören in denselben Vorgang.

11. ABNAHME-CHECKLISTE
[ ] 100 Speichervorgänge hintereinander ohne Fehler
[ ] Neustart setzt Ort, Zeit, Wetter und Geld exakt fort
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 004

##### ANFANG MODUL 005
MODUL 005: EREIGNISSE
Meilenstein M2 (Lebendiges Viertel) | Bereich SLCore | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Erweitere den einfachen Ereignisbus aus Modul 002 um Warteschlange, Prioritäten, Filter und lückenloses Protokoll.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 002 Architektur
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- 5.000 Ereignisse je Sekunde bei max. 0,15 ms je Frame
- 3 Prioritäten: Sofort im selben Frame, Normal max. 1 Frame, Niedrig max. 10 Frames später
- Zeitbudget 0,15 ms je Frame, Rest wandert in den nächsten Frame
- Protokoll der letzten 10.000 Ereignisse, max. 20 MB
- Filter nach Umkreis: Empfänger außerhalb des Radius kosten max. 0,05 µs
- Senden aus Worker-Threads über sperrfreie Warteschlange, max. 1 µs je Ereignis

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCore/Public und Private | Inhalte: Content/SL/Core/005_Ereignisse/
- USLEventBus erweitern: BroadcastQueued, SubscribeFiltered
- FSLEventEnvelope: Tag, Payload, Priorität, Zeit, Ort
- FSLEventLog: Ringpuffer mit CSV-Export
- ESLEventPriority: Immediate, Normal, Low
- Data Assets und Inhalte: DA_EventPolicy: Priorität und Zusammenfassen je Tag
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Bestehende Tests aus Modul 002 unverändert grün halten
2. Umschlag und 3 Warteschlangen mit TMpscQueue schreiben
3. Verteilung mit Zeitmessung bauen, bei 0,15 ms abbrechen und fortsetzen
4. Gleiche Ereignisse zusammenfassen: z. B. Impact je Fahrzeug höchstens 1-mal je 0,1 s
5. Umkreisfilter mit quadrierter Entfernung ergänzen
6. Ringpuffer und Konsolenbefehl sl.Events.Dump schreiben
7. Alle Tags aus Master 4.3 in DA_EventPolicy eintragen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[005] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_EventPolicy anlegen: Rechtsklick > Data Asset > SLEventPolicy
2. Je Zeile Tag wählen, Priorität setzen, Zusammenfassen in Sekunden eintragen
3. PIE starten, sl.Events.Show 1 öffnet die Live-Liste
4. sl.Events.Dump ausführen und CSV in Saved/SL/Events prüfen

7. ASSETS UND QUELLEN
- Keine Assets nötig.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,15 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Core.005.PriorityOrder: je 10 Ereignisse pro Priorität mischen → Reihenfolge Immediate, Normal, Low
2. SL.Core.005.FrameBudget: 5.000 Ereignisse in 1 Frame einreihen → kein Frame über 0,15 ms Verteilzeit
3. SL.Core.005.NoLoss: 100.000 Ereignisse aus 4 Threads senden → 100.000 zugestellt
4. SL.Core.005.Coalesce: 60 Aufprälle eines Autos in 0,1 s → 1 Zustellung mit höchstem Schaden
5. SL.Core.005.RadiusFilter: Empfänger in 10 m und 60 m, Radius 50 m → nur der nahe wird gerufen
6. SL.Core.005.LogRing: 12.000 Ereignisse senden → genau die letzten 10.000 im Protokoll

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Ereignis löst sich selbst aus: Tiefe auf 8 begrenzen, dann melden.
- Actor im Payload kann beim späten Zustellen zerstört sein: schwache Referenz prüfen.
- Zusammenfassen darf Verbrechen nie verschlucken. Crime-Tags immer einzeln zustellen.

11. ABNAHME-CHECKLISTE
[ ] Alle Tags aus Master 4.3 sind registriert
[ ] Empfänger aus Modul 002 laufen ohne Änderung weiter
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 005

##### ANFANG MODUL 007
MODUL 007: DEBUG-WERKZEUGE
Meilenstein M2 (Lebendiges Viertel) | Bereich SLCore | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Werkzeuge, mit denen jeder Zustand des Spiels in Sekunden sichtbar, änderbar und wiederholbar wird.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 002 Architektur, 005 Ereignisse
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- Debug-Menü öffnet in max. 100 ms mit F1, bedienbar mit Tastatur und Gamepad
- Mindestens 40 Befehle mit Präfix sl., jeder mit Hilfetext
- Zeit, Wetter, Ort, Fahndung und Geld in max. 3 Eingaben setzbar
- Aufnahme der letzten 60 s Eingaben, Wiedergabe weicht nach 60 s max. 50 cm ab
- Leistungsanzeige je Budgetkategorie, Aktualisierung 4-mal je Sekunde, Kosten max. 0,1 ms
- Fehlerbericht mit Bild, Log, Ort und Speicherstand in max. 3 s
- Shipping-Build enthält 0 Debug-Befehle

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCore/Public und Private | Inhalte: Content/SL/Core/007_Debug-Werkzeuge/
- USLDebugSubsystem, USLCheatExtension (UCheatManagerExtension)
- FSLGameplayDebuggerCategory_SL (FGameplayDebuggerCategory)
- SSLDebugMenu (Slate), FSLBudgetOverlay
- USLInputRecorder: Aufnahme und Wiedergabe
- Data Assets und Inhalte: DA_DebugTeleports: 20 Orte mit Name und Blickrichtung
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Befehlsregister mit Kategorie, Parameter und Hilfetext schreiben
2. Slate-Menü mit Suchfeld und letzten 10 Befehlen bauen
3. Budgetanzeige an die CSV-Kategorien aus Master 5 anbinden, Überschreitung rot
4. Kategorie für den Gameplay Debugger ergänzen: Figur, Fahrzeug, NPC
5. Eingaben mit Zeitstempel und Zufallswert aufzeichnen, Wiedergabe mit festem Zeitschritt
6. Fehlerbericht als ZIP in Saved/SL/Reports ablegen
7. Alles mit WITH_SL_DEBUG umschließen und im Shipping-Target auf 0 setzen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[007] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Project Settings > Gameplay Debugger: Kategorie SL auf Slot 5 aktivieren
2. DA_DebugTeleports anlegen, Kamera an Ziele stellen, Koordinaten über Rechtsklick auf Location > Copy übernehmen
3. PIE starten, F1 drücken, „Weather Rain“ suchen und ausführen
4. Apostroph-Taste öffnet den Gameplay Debugger, NPC ansehen

7. ASSETS UND QUELLEN
- Keine Fremd-Assets. Schrift der Engine nutzen.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: kein eigenes Laufzeitbudget
- VRAM: kein eigener Bedarf | RAM: kein eigener Bedarf

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Core.007.AllCommandsHelp: Register durchlaufen → jeder Befehl hat Hilfetext und Kategorie
2. SL.Core.007.TeleportAll: alle 20 Orte anspringen → Figur steht jeweils auf Boden
3. SL.Core.007.ReplayDrift: 60 s Aufnahme abspielen → Endort max. 50 cm entfernt
4. SL.Core.007.OverlayCost: Anzeige ein und aus messen → Unterschied max. 0,1 ms
5. SL.Core.007.ShippingStrip: Shipping-Build nach Zeichenkette sl. durchsuchen → 0 Debug-Befehle
6. SL.Core.007.ReportContent: Bericht erzeugen → Bild, Log, Ort und Speicherstand vorhanden

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Teleport in nicht geladene Zellen: erst laden, dann Figur setzen, max. 8 s warten.
- Wiedergabe mit variabler Bildrate driftet. Fester Schritt 1/60 s ist Pflicht.
- Debug-Text im Bild verfälscht GPU-Messungen. Messläufe schalten alles ab.

11. ABNAHME-CHECKLISTE
[ ] Ein Tester erzeugt ohne Anleitung einen Fehlerbericht
[ ] Jedes spätere Modul meldet hier seine Befehle an
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 007

##### ANFANG MODUL 008
MODUL 008: AUTOMATISCHE TESTS
Meilenstein M2 (Lebendiges Viertel) | Bereich SLCore | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine automatische Prüfkette, die jeden Commit baut, testet und auf Leistung misst.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 001 Projekt, 002 Architektur, 006 Datenmodell
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- Schneller Lauf (Build und Logiktests) max. 15 min, nächtlicher Volltest max. 4 h
- Wackelnde Tests: unter 1 % bei 50 Wiederholungen
- Messlauf 60 s auf fester Route, 3 Wiederholungen, Streuung max. 3 %
- Leistungsgrenze: Merge wird blockiert, wenn eine Kategorie mehr als 10 % über Budget liegt
- Bericht als HTML und JUnit-XML in max. 1 min nach Laufende
- Testkarten L_Test_<Nr> laden in max. 10 s

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCore/Public und Private | Inhalte: Content/SL/Core/008_Automatische-Tests/
- SLTests: ASLFunctionalTest (AFunctionalTest) mit Zeitgrenze und Messwerten
- FSLTestWorld: leere Welt mit Null-Diensten für Logiktests
- FSLMeasure: 10 Läufe, Mittel, Abweichung, Grenze
- USLPerfRoute: feste Kamerafahrt mit CSV-Profil
- Tools/CI/quick.yml, nightly.yml, Tools/PerfGate.py
- Data Assets und Inhalte: DA_PerfRoute_M1, DA_PerfBudgets (Werte aus Master 5)
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Zufallswerte, Uhrzeit und Bildrate in jedem Test fest setzen, damit Ergebnisse vergleichbar sind
2. Testwelt und Messhilfe schreiben, Tests aus M1 darauf umstellen
3. Funktionstest-Klasse mit Bericht über Messwerte schreiben
4. Messroute bauen: Kamera folgt einem Spline, Wetter, Uhrzeit und Zufallswert fest
5. CSV-Profil auswerten, je Kategorie mit DA_PerfBudgets vergleichen
6. CI-Dateien für einen eigenen Windows-Runner mit RTX 4070 schreiben
7. Quarantäneliste für wackelnde Tests anlegen, max. 5 Einträge
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[008] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Plugins „Functional Testing Editor“ und „CQTest“ aktivieren
2. Tools > Session Frontend > Automation: Filter „SL“ eingeben, alle Tests starten
3. Neues Level L_Test_Template: Boden 100 x 100 m, BP_SkyRig, Functional Test Actor
4. L_M1 öffnen, BP_PerfRoute einfügen, Spline mit 20 Punkten um den Block legen

7. ASSETS UND QUELLEN
- Keine Fremd-Assets.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: kein eigenes Laufzeitbudget
- VRAM: kein eigener Bedarf | RAM: kein eigener Bedarf

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Core.008.MeasureStats: bekannte Zahlenreihe prüfen → Mittel und Abweichung stimmen auf 0,1 %
2. SL.Core.008.PerfGateFail: künstlich 3 ms Last in KI einfügen → Lauf schlägt fehl und nennt KI
3. SL.Core.008.PerfRepeat: Route 3-mal messen → Streuung max. 3 %
4. SL.Core.008.FlakyDetector: Test mit 20 % Zufallsfehler 50-mal starten → als wackelnd erkannt
5. SL.Core.008.ReportFile: Lauf mit 1 Fehler → JUnit-XML nennt Name, Karte und Meldung

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Shader-Kompilierung verfälscht den ersten Lauf. Vorher Shader aufwärmen und nicht werten.
- Laptop oder Energiesparmodus verändert Werte. Runner auf festen Energieplan setzen.
- Tests mit -nullrhi prüfen keine Grafik. Grafiktests getrennt starten.
- Ein roter Test darf nie gelöscht werden, um den Merge freizugeben. Ursache in STATUS.md eintragen.

11. ABNAHME-CHECKLISTE
[ ] Absichtlicher Fehler blockiert den Merge
[ ] Alle 12 Module aus M1 laufen in der Prüfkette
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 5 Tests grün, Messwerte in STATUS.md
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 008

##### ANFANG MODUL 010
MODUL 010: WORLD PARTITION
Meilenstein M2 (Lebendiges Viertel) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lade und entlade den ganzen Staat mit World Partition so, dass Reisen mit 250 km/h ohne Ladepause gelingt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 002 Architektur, 009 Terrain
- Stellt bereit: ISLStreaming mit RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool

3. FUNKTIONEN MIT MESSWERTEN
- Welt 15 x 10 km, 150 km², in einer Karte
- 4 Raster: Groß 256 m, Mittel 128 m, Klein 64 m, Innenräume 32 m
- Bei 250 km/h am Boden: 0 fehlende Zellen in 400 m Umkreis, 0 Stopps über 5 ms
- Flugzeug mit 500 km/h: HLOD sichtbar bis 12 km, volle Zellen ab 1 km
- Vorladen eines Ziels mit 300 m Radius in max. 6 s
- Streaming auf dem Game Thread max. 0,90 ms
- Speicher für Zellen: max. 1.800 MB RAM und 800 MB VRAM

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/010_World-Partition/
- USLStreamingSubsystem (UWorldSubsystem), implementiert ISLStreaming
- USLStreamingPredictor: Zelle in Fahrtrichtung, 4 s Vorausblick
- SLEditor: USLPartitionAudit
- Data Assets und Inhalte: DA_StreamingSettings, HLOD-Layer HL_Instanced, HL_Merged, HL_Approx
- Data Assets und Inhalte: DL_Night, DL_Mission_*, DL_Region_* (Data Layer)
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Welt L_Veyara als World-Partition-Karte mit One File Per Actor anlegen
2. Raster und Ladeentfernungen setzen: 256 m Zellen 1.500 m, 128 m Zellen 600 m, 64 m Zellen 250 m, 32 m Zellen 60 m
3. Vorhersage schreiben: Streaming Source folgt Geschwindigkeit und Straße
4. RequestPreload und IsReady mit eigener Streaming Source umsetzen
5. HLOD in 3 Stufen bauen und auf Nachtbeleuchtung vorbereiten
6. Audit schreiben: Zellen über 60 MB, falsches Raster, Actor ohne Raster
7. Testfahrt über 10 km automatisieren
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[010] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. File > New Level > Open World > L_Veyara speichern
2. Window > World Partition > World Partition Editor öffnen, Zellen prüfen
3. World Settings > World Partition > Runtime Settings: 4 Partitionen mit obigen Zellgrößen eintragen
4. Build > Build World Partition Editor > Build HLODs starten
5. Actor wählen > Details > World Partition > Runtime Grid und Is Spatially Loaded setzen

7. ASSETS UND QUELLEN
- Keine Fremd-Assets.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,15 ms (Geometrie)
- CPU: 0,90 ms (Streaming)
- VRAM: max. 800 MB | RAM: max. 1.800 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.010.Drive250: 10 km mit 250 km/h → 0 fehlende Zellen, 0 Stopps über 5 ms
2. SL.World.010.Preload: entfernten Ort anfordern → IsReady nach max. 6 s wahr
3. SL.World.010.MemoryCap: 30 min Zufallsfahrt → RAM der Zellen bleibt unter 1.800 MB
4. SL.World.010.UnloadAll: Kreis fahren und zurückkehren → Speicher wieder auf Startwert, Abweichung max. 3 %
5. SL.World.010.CellSize: Audit starten → 0 Zellen über 60 MB
6. SL.World.010.HlodSwap: Wechsel HLOD zu Zelle filmen → keine Lücke länger als 1 Frame

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Actor mit harter Referenz über Zellgrenzen lädt beide Zellen. Referenzen weich machen.
- Große Meshes im 32-m-Raster werden zu spät geladen. Audit prüft Bounds.
- Laufzeit-Actors ohne Persistenz verschwinden beim Entladen. Zustand in Modul 004 sichern.

11. ABNAHME-CHECKLISTE
[ ] L_M1-Inhalte sind nach L_Veyara übernommen
[ ] 30 min Fahrt ohne Absturz und Ladebild
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 010

##### ANFANG MODUL 011
MODUL 011: STRASSENNETZ
Meilenstein M2 (Lebendiges Viertel) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue ein Straßennetz aus Splines, das Fahrbahn, Markierung, Spuren und Wegsuche aus einer Quelle erzeugt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 006 Datenmodell, 009 Terrain, 010 World Partition
- Stellt bereit: ISLRoadGraph mit GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool

3. FUNKTIONEN MIT MESSWERTEN
- 5 Straßentypen: Autobahn 2x3 Spuren, Hauptstraße 2x2, Nebenstraße 2x1, Gasse, Feldweg
- Für M2: 6 km Straße, 30 Kreuzungen, 60 Ampeln. Endausbau 900 km.
- Nächste Spur finden: max. 5 µs, Wegsuche über 15 km: max. 2 ms im Hintergrund
- Spurmitte weicht vom Fahrbahnbild max. 5 cm ab
- Kurvenradius: Autobahn mind. 400 m, Hauptstraße 60 m, Kreuzung 8 m
- Längsneigung max. 8 % in der Stadt, 12 % im Gebirge
- Änderung an einem Spline aktualisiert Mesh und Spuren in max. 1 s

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/011_Strassennetz/
- ASLRoadSpline, ASLJunction, ASLTrafficLight
- USLRoadGraphSubsystem, implementiert ISLRoadGraph
- USLRoadMeshBuilder, USLLaneBuilder (erzeugt ZoneGraph-Formen)
- FSLRoadGraphData: Knoten, Kanten, Spuren, Vorfahrt
- Data Assets und Inhalte: DA_RoadType_Highway bis _Dirt: Breite, Tempo, Belag, Leitplanke
- Data Assets und Inhalte: Tempolimits 130, 50, 30, 20 und 60 km/h
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Spline-Actor mit Querprofil aus DA_RoadType schreiben
2. Fahrbahn als Nanite-Mesh erzeugen, Gelände in 2 m Randstreifen anpassen
3. Kreuzungen mit Vorfahrt, Abbiegespuren und Ampelphasen bauen: Grün 25 s, Gelb 3 s, Alles-Rot 1 s
4. Spuren als ZoneGraph-Formen mit Tags Car, Truck, Bus, Bike ausgeben
5. Graph speichern, Wegsuche mit A* und Zeitkosten schreiben
6. Platzhalterstraße aus Modul 013 ersetzen
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[011] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Plugin ZoneGraph aktivieren, Project Settings > ZoneGraph: Lane Profiles anlegen
2. BP_RoadSpline in die Karte ziehen, mit Alt+Ziehen Punkte ergänzen
3. Straßenenden aneinander schieben, bis der Snap-Punkt grün wird, Kreuzung wählen
4. Build > ZoneGraph ausführen, mit Show > ZoneGraph Spuren anzeigen
5. Ampelphasen im Details-Panel der Kreuzung prüfen

7. ASSETS UND QUELLEN
- Asphalt, Markierung, Leitplanken: Megascans über Fab oder eigene Modelle
- Verkehrsschilder: eigene Gestaltung
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Streaming)
- VRAM: kein eigener Bedarf | RAM: max. 150 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.011.LaneAccuracy: 500 Punkte Spur gegen Bild messen → Abweichung max. 5 cm
2. SL.World.011.RouteFound: 200 Zufallsziele → 200 Wege, je max. 2 ms
3. SL.World.011.RouteLegal: Wege prüfen → 0 Fahrten gegen Einbahnstraßen
4. SL.World.011.JunctionPhases: 10 min Ampel simulieren → nie Grün für kreuzende Richtungen
5. SL.World.011.GradeLimit: alle Straßen prüfen → Neigung innerhalb der Grenzen
6. SL.World.011.Rebuild: Splinepunkt um 5 m verschieben → Mesh und Spuren in max. 1 s neu

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Graph muss auch für nicht geladene Zellen vorliegen. Daten getrennt vom Actor speichern.
- Brücken über Straßen: nächste Spur mit Höhe suchen, sonst springt die Route.
- Lücken an Zellgrenzen: Mesh 10 cm überlappen lassen.

11. ABNAHME-CHECKLISTE
[ ] Auto aus Modul 041 fährt alle 6 km ohne Schlag über 2 cm
[ ] Wegsuche funktioniert ohne geladene Zellen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 011

##### ANFANG MODUL 015
MODUL 015: VEGETATION
Meilenstein M2 (Lebendiges Viertel) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Pflanze Stadtgrün, Wiesen und Wälder mit PCG, die im Wind leben und zum Standort passen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 009 Terrain, 010 World Partition, 025 Materialien
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- 24 Arten in 4 Gruppen: Bäume 8, Büsche 6, Gräser 6, Bodendecker 4
- Dichte: Wald 600 Bäume je Hektar, Stadtstraße 1 Baum je 12 m
- Sichtweite: Bäume 3 km, Büsche 400 m, Gras 80 m
- Wind: 3 Bewegungsebenen (Stamm, Ast, Blatt), Stärke 0 bis 25 m/s aus dem Wetter
- Figur und Autos drücken Gras nieder: Radius 0,6 m, Aufrichten in 4 s
- Bäume ab 30 cm Stamm stoppen Autos, Büsche bremsen um 15 %
- Bild max. 0,70 ms, Erzeugung im Hintergrund max. 0,10 ms auf dem Game Thread

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/015_Vegetation/
- USLVegetationDef (USLDefinition): Art, Dichte, Hang, Höhe, Feuchte
- USLFoliageInteractionSubsystem: schreibt Druckspuren in eine Render Target
- ASLTree: Kollision, optional umstürzend ab Modul 020
- Data Assets und Inhalte: PCG_Forest, PCG_Meadow, PCG_StreetTrees, DA_Veg_* (24), M_Foliage-Instanzen
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. 24 Arten als Data Assets mit Standortregeln anlegen
2. PCG-Graphen bauen: Punkte streuen, nach Hang, Höhe, Layer und Abstand filtern
3. Straßen, Gebäude und Wege als Ausschlusszonen lesen
4. Wind über MPC_World und Pivot-Daten im Material rechnen
5. Interaktion mit Render Target 1.024 x 1.024 px für 40 x 40 m bauen
6. Nanite Foliage testen und gegen normales Nanite messen [PRÜFEN: Status in 5.9], bessere Variante in STATUS.md festhalten
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[015] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > PCG > PCG Graph: PCG_Forest anlegen
2. PCG Volume in die Karte ziehen, Graph zuweisen, Generation Trigger „Generate At Runtime“ nur für Gras
3. Im Graph: Surface Sampler > Density Filter > Self Pruning > Static Mesh Spawner verbinden
4. Taste D auf einem Knoten zeigt die Punkte, Generate anklicken
5. Für Bäume „Is Partitioned“ aktivieren, damit World Partition sie lädt

7. ASSETS UND QUELLEN
- Pflanzen: Megaplants und Megascans über Fab, 24 Arten, heimisch für trockenes Küstenklima
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,70 ms (Geometrie)
- CPU: 0,10 ms (Streaming)
- VRAM: max. 500 MB | RAM: max. 500 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.015.Density: 1 Hektar Wald zählen → 600 Bäume, Abweichung max. 5 %
2. SL.World.015.NoTreeOnRoad: alle Punkte gegen Straßen prüfen → 0 Bäume auf Fahrbahn oder Gehweg
3. SL.World.015.WindRange: Wind 0, 10 und 25 m/s → Ausschlag Baumspitze 0, 15 und 60 cm, Abweichung max. 10 %
4. SL.World.015.GrassRecover: durch Gras laufen → aufgerichtet nach 4 s, Abweichung max. 0,5 s
5. SL.World.015.TreeCrash: Auto mit 50 km/h gegen 40-cm-Stamm → Stopp und Impact-Ereignis
6. SL.World.015.GpuCost: Messroute im Wald → max. 0,70 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Durchsichtige Blattkarten sind teuer. Blätter als Geometrie bauen.
- Schattenflimmern durch Wind: ferne Bäume ab 150 m ohne Wind in Schatten rechnen.
- PCG im Editor neu erzeugt zerstört Handarbeit. Handgesetzte Bäume in eigenem Layer halten.

11. ABNAHME-CHECKLISTE
[ ] Wald, Wiese und Straße sehen aus 1 m und 500 m glaubwürdig aus
[ ] Keine schwebenden Pflanzen am Hang
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 015

##### ANFANG MODUL 022
MODUL 022: HIMMEL UND WOLKEN
Meilenstein M2 (Lebendiges Viertel) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue einen Himmel mit volumetrischen Wolken, Mond und Sternen, der jedes der 8 Wetterbilder tragen kann.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 021 Beleuchtung
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- Wolken in 3 Schichten: 1,5 km, 4 km und 8 km Höhe
- Bedeckung stufenlos 0 bis 100 %, Übergang ohne Sprung
- Wolkenschatten am Boden, Weichheit ca. 100 m, Lichtabnahme bei Bedeckung bis 85 %
- Sterne: 4.500 sichtbare Punkte, Drehung 360 Grad je Spieltag, Mondphase in 28 Spieltagen
- Wolkenzug 5 bis 60 km/h, Richtung aus dem Wind
- Kosten: Wolken max. 0,80 ms, Himmelslicht max. 0,20 ms
- Flug durch Wolken möglich: Sicht sinkt in 0,5 s auf 50 m

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/022_Himmel-und-Wolken/
- USLCloudController (UActorComponent an ASLSkyRig)
- FSLSkyState: Bedeckung, Dichte, Höhe, Farbe, Regenanteil
- ASLStarDome oder Himmelsmaterial mit Sternkatalog
- Data Assets und Inhalte: DA_Sky_Clear bis DA_Sky_Sandstorm (8), M_VolumetricCloud, T_WeatherMap
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. VolumetricCloud-Komponente an BP_SkyRig anhängen
2. Wolkenmaterial mit Wetterkarte und 2 Rauschtexturen bauen
3. 8 FSLSkyState-Vorgaben anlegen und Überblendung schreiben
4. Wolkenschatten über das Richtungslicht aktivieren und Weichheit einstellen
5. Sterne und Mond ergänzen, Helligkeit nach Lux aus Modul 021
6. Abtastung senken, bis 0,80 ms erreicht sind, Rauschen mit TSR prüfen
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[022] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_SkyRig öffnen > Add Component > Volumetric Cloud
2. Material M_VolumetricCloud mit Material Domain „Volume“ anlegen und zuweisen
3. Directional Light > Atmosphere and Cloud: Cast Cloud Shadows an, Cloud Shadow Strength 0,85
4. Volumetric Cloud > Cloud Tracing: View Sample Count Scale schrittweise von 1,0 senken
5. Show > Visualize > Sky Atmosphere zur Kontrolle öffnen

7. ASSETS UND QUELLEN
- Rauschtexturen: Engine-Inhalte oder eigene Erstellung
- Sterne: gemeinfreier Katalog der NASA, eigene Milchstraße
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,80 ms (Volumetrik) + 0,20 ms (Lumen)
- CPU: kein eigenes Laufzeitbudget
- VRAM: max. 150 MB | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.022.Coverage: Bedeckung 0, 50 und 100 % setzen → Lichtmesser zeigt 100, ca. 60 und 15 % der Sonne, Abweichung max. 10 %
2. SL.Render.022.BlendSmooth: Clear zu Overcast in 120 s → kein Helligkeitssprung über 2 % je Frame
3. SL.Render.022.StarRotation: 1 Spieltag laufen lassen → 360 Grad, Fehler max. 1 Grad
4. SL.Render.022.MoonPhase: 28 Spieltage prüfen → Voll- und Neumond je 1-mal
5. SL.Render.022.GpuCost: Messroute bei 100 % Bedeckung → max. 0,80 ms
6. SL.Render.022.FlyThrough: Kamera durch Wolke bewegen → keine harte Kante, kein Loch

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Wolken hinter Gebäuden flimmern: Tiefenauflösung und TSR-Verlauf prüfen.
- Wolkenschatten springen bei Kamerabewegung: Schattenkarte am Weltraster ausrichten.
- Regenwolken zu dunkel: Mehrfachstreuung erhöhen, nicht die Belichtung.

11. ABNAHME-CHECKLISTE
[ ] Alle 8 Himmelsbilder morgens, mittags und nachts geprüft
[ ] Kein sichtbares Muster im Himmel aus 10 km Höhe
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 022

##### ANFANG MODUL 023
MODUL 023: WETTER
Meilenstein M2 (Lebendiges Viertel) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Steuere 8 Wetterzustände, die weich wechseln und alle anderen Systeme mit messbaren Werten versorgen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 006 Datenmodell, 022 Himmel und Wolken
- Stellt bereit: ISLWeather mit GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- 8 Zustände nach Master 1.4, Übergang 120 bis 300 s
- Regen: Rain 6 mm/h, Thunderstorm 25 mm/h, Tropfen fallen mit 6 bis 9 m/s
- Wind: Clear 2 m/s, Rain 7 m/s, Thunderstorm 18 m/s, Sandstorm 22 m/s, Böen +40 %
- Sichtweite: Clear 20 km, Rain 3 km, Fog 80 m, Sandstorm 40 m
- Blitz alle 8 bis 40 s, Donner verzögert um 2,9 s je km
- Regionale Klimatabellen: Wüste max. 3 % Regenzeit, Küste 18 %, Sümpfe 30 %
- Nebel und Regenvolumen max. 0,30 ms GPU, Steuerung max. 0,05 ms CPU

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/023_Wetter/
- USLWeatherSubsystem (UTickableWorldSubsystem), implementiert ISLWeather
- USLClimateDef (USLDefinition): Übergangsmatrix je Region und Monat
- ASLLightning: Lichtblitz, Einschlagort, Donner-Ereignis
- Data Assets und Inhalte: DA_Weather_Clear bis DA_Weather_Sandstorm (8), DA_Climate_Coast, _Desert, _Swamp, _Mountain
- Sendet SL.Event.Weather.Changed (FSLWeatherState) für Modul 026, 028, 036, 037, 041, 057, 092

5. ABLAUF
1. 8 Zustände als Data Assets mit Himmel, Nebel, Wind, Regen und Temperatur anlegen
2. Übergang als gewichtete Mischung aller Werte schreiben, Alpha von 0 bis 1
3. Zufallsfolge aus Klimatabelle ziehen, Mindestdauer 6 min je Zustand
4. RequestWeather für Missionen umsetzen, danach weiche Rückkehr
5. MPC_World und Höhennebel je Frame versorgen, Weather.Changed bei Start, 50 % und Ende senden
6. Blitz mit 3 bis 5 Lichtimpulsen in 0,4 s bauen, über einen Fotosensitiv-Schalter abschaltbar
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[023] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_Weather_Rain öffnen, Regenrate 6, Wind 7, Himmel DA_Sky_Overcast eintragen
2. BP_SkyRig: Exponential Height Fog > Volumetric Fog aktivieren
3. PIE: sl.Weather.Set Rain 10 startet einen schnellen Übergang in 10 s
4. sl.Weather.Forecast zeigt die nächsten 5 Zustände

7. ASSETS UND QUELLEN
- Regen- und Sandtexturen: eigene Erstellung oder Fab
- Donner: eigene Aufnahme oder Fab-Paket mit Spiel-Lizenz
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,30 ms (Volumetrik)
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.023.TransitionTime: jeden Wechsel starten → Dauer 120 bis 300 s
2. SL.Render.023.ClimateShare: 1.000 Spieltage Küste simulieren → 18 % Regen, Abweichung max. 1,5 Punkte
3. SL.Render.023.ThunderDelay: Blitz in 2 km → Donner nach 5,8 s, Abweichung max. 0,1 s
4. SL.Render.023.MissionOverride: Rain anfordern, Mission beenden → Rückkehr zur Klimafolge ohne Sprung
5. SL.Render.023.Visibility: Fog messen → Kontrast bei 80 m unter 2 %
6. SL.Render.023.SaveState: mitten im Übergang speichern und laden → gleicher Zustand, gleiches Alpha

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zeitfaktor 60 lässt Übergänge springen. Dauer an Echtzeit koppeln, nicht an die Uhr.
- Regen unter Dächern: Modul 028 prüft Überdachung, Wetter liefert nur Werte.
- Sandsturm am Meer: Klimatabelle verbietet unpassende Zustände.

11. ABNAHME-CHECKLISTE
[ ] Alle 56 Übergänge zwischen 8 Zuständen einmal angesehen
[ ] Wetter bleibt nach dem Laden gleich
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 023

##### ANFANG MODUL 026
MODUL 026: NASSE OBERFLÄCHEN
Meilenstein M2 (Lebendiges Viertel) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Straßen, Wände und Autos sichtbar nass werden, Pfützen bilden und wieder trocknen, mit Wirkung auf die Haftung.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 023 Wetter, 025 Materialien
- Stellt bereit: ISLSurfaceQuery mit QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- Nässe steigt bei 6 mm/h in 90 s von 0 auf 100 %, bei 25 mm/h in 30 s
- Pfützen wachsen in 4 min auf max. 3 cm Tiefe, nur in Senken und Spurrillen
- Trocknen: Sonne bei 30 Grad 6 min, bedeckt 15 min, nachts 25 min
- Reibfaktor: nass 0,69 auf Asphalt, Pfütze ab 1 cm und 80 km/h Aquaplaning mit 0,25
- Rauheit sinkt von 0,8 auf 0,1, Grundfarbe poröser Stoffe wird 30 % dunkler
- Überdachte Flächen bleiben trocken, Übergang 50 cm weich
- Kosten max. 0,30 ms GPU

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/026_Nasse-Oberflaechen/
- USLWetnessSubsystem (UTickableWorldSubsystem): Bilanz aus Regen und Verdunstung
- USLWetSurfaceQuery: umhüllt den Dienst aus Modul 009 und ergänzt WetnessPct und WaterDepthCm
- USLPuddleMask: Senkenkarte je Zelle, 25 cm Auflösung
- Data Assets und Inhalte: DA_WetnessSettings, MF_Wetness, MF_Puddle, T_RainRipple
- Empfängt SL.Event.Weather.Changed (FSLWeatherState) von Modul 023

5. ABLAUF
1. Wasserbilanz mit Regenrate, Temperatur, Sonne und Wind schreiben
2. Senkenkarte im Editor aus Höhe und Straßenprofil berechnen
3. MF_Wetness an alle Materialien aus Modul 025 anbinden, Wirkung nach Porosität
4. Pfützen mit Tropfenringen und Spiegelung bauen
5. Überdachung per Tiefenkarte von oben bestimmen, 60 x 60 m um den Spieler
6. Abfrage erweitern und Reibfaktor als Kurve aus DA_WetnessSettings lesen
7. Reifenspuren: Autos verdrängen Wasser für 5 s
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[026] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. M_Opaque öffnen, MF_Wetness vor dem Substrate-Knoten einfügen, speichern
2. SLEditor-Menü > Build Puddle Masks für geladene Zellen starten
3. PIE: sl.Weather.Set Rain 5, danach sl.Wetness.Debug 1 zeigt Nässe als Farbe
4. DA_WetnessSettings: Trocknungszeiten anpassen und live beobachten

7. ASSETS UND QUELLEN
- Tropfenringe: eigene Flipbook-Textur, 512 px
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,30 ms (Materialien)
- CPU: kein eigenes Laufzeitbudget
- VRAM: in Modul 025 enthalten | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.026.WetTime: 6 mm/h starten → 100 % nach 90 s, Abweichung max. 5 %
2. SL.Render.026.DryTime: 30 Grad und Sonne → trocken nach 6 min, Abweichung max. 5 %
3. SL.Render.026.BrakeWetReal: Modul 041 bremst auf nassem Asphalt → 55 m, Abweichung unter 5 %
4. SL.Render.026.RoofDry: Punkt unter Vordach nach 10 min Regen → 0 % Nässe
5. SL.Render.026.PuddleDepth: 100 Senken messen → 0 bis 3 cm, nie auf Kuppen
6. SL.Render.026.Aquaplaning: 90 km/h durch 2 cm Wasser → Reibfaktor 0,25

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Reibfaktor springt an Pfützenrand: über 30 cm weich mischen.
- Entladene Zellen: Nässe nach Zeit nachrechnen, nicht speichern.
- Nasse Flächen bei Nacht zu hell: Rauheit nicht unter 0,08 senken.

11. ABNAHME-CHECKLISTE
[ ] Bild und Haftung stimmen an 20 Stellen überein
[ ] Bremsweg trocken bleibt bei 38 m
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 026

##### ANFANG MODUL 027
MODUL 027: NACHTLICHT
Meilenstein M2 (Lebendiges Viertel) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Beleuchte die Nacht mit Hunderten echter Lichtquellen, deren Helligkeit und Farbe messbar stimmen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 021 Beleuchtung, 025 Materialien
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- Bis 1.000 aktive Lichter im Bild mit Schatten über MegaLights, max. 0,70 ms
- Straßenlaterne 8.000 lm, 3.000 K, 10 bis 30 lx auf der Fahrbahn, Abstand 28 m
- Fenster: 35 % hell um 21 Uhr, 8 % um 3 Uhr, wechselnd nach Tagesablauf
- Scheinwerfer: Abblendlicht 1.000 lm je Seite, Reichweite 65 m, Fernlicht 200 m
- Laternen schalten bei unter 20 lx Tageslicht, zufällig verteilt über 90 s
- Leuchtreklame 200 bis 800 cd/m², 5 % flackern
- Stromausfall je Viertel in 0,5 s schaltbar

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/027_Nachtlicht/
- USLNightLightSubsystem (UWorldSubsystem): Gruppen, Schaltzeiten, Stromnetz
- USLLightDef (USLDefinition): Lumen, Kelvin, Reichweite, IES-Profil
- ASLStreetLamp, USLWindowLightComponent
- Data Assets und Inhalte: DA_Light_StreetLED, _Sodium, _Shop, _Headlight, _Neon, IES-Profile
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Lichtdefinitionen mit Lumen und Kelvin anlegen
2. Laternen, Fenster und Schilder in Stromgruppen von 100 bis 300 Lichtern ordnen
3. Schaltlogik an gemessene Beleuchtung und Uhrzeit binden
4. MegaLights im Projekt aktiv prüfen und je Lichttyp zulassen
5. Fensterhelligkeit in das Interior-Material aus Modul 013 geben
6. HLOD mit Leuchttexturen versorgen, damit die Stadt aus 10 km sichtbar ist
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[027] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Project Settings > Rendering > Direct Lighting: MegaLights aktivieren
2. BP_StreetLamp: Spot Light, Intensity Units Lumens, 8000, Temperature 3000, IES-Textur zuweisen
3. Attenuation Radius auf 25 m begrenzen
4. Ansichtsmodus für MegaLights öffnen und Rauschen prüfen [PRÜFEN: Menüpfad]
5. PIE: sl.Time.Set 21 und sl.Power.Off PortHalden_03 ausführen

7. ASSETS UND QUELLEN
- Laternen- und Schildermodelle: Fab oder eigene, nur erfundene Marken
- IES-Profile: frei nutzbare Herstellerdaten mit Lizenznachweis oder eigene
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,70 ms (Schatten)
- CPU: kein eigenes Laufzeitbudget
- VRAM: in Modul 021 enthalten | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.027.LampLux: Fahrbahn unter 20 Laternen messen → 10 bis 30 lx
2. SL.Render.027.SwitchTime: Dämmerung simulieren → alle Laternen in 90 s an
3. SL.Render.027.WindowShare: um 21 und 3 Uhr zählen → 35 und 8 %, Abweichung max. 3 Punkte
4. SL.Render.027.PowerCut: Viertel abschalten → 100 % der Gruppe dunkel in 0,5 s, Nachbarviertel hell
5. SL.Render.027.GpuCost: Kreuzung mit 1.000 Lichtern → max. 0,70 ms
6. SL.Render.027.HeadlightRange: Wand in 65 m → mindestens 3 lx

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zu großer Radius überlappt hunderte Lichter und erzeugt Rauschen. Radius knapp halten.
- Lichter in entladenen Zellen: Zustand der Gruppe zentral halten.
- Belichtung hebt die Nacht zu stark an. Min EV100 -4 nicht senken.

11. ABNAHME-CHECKLISTE
[ ] Nachtfahrt 10 min ohne Lichtsprünge
[ ] Gesichter unter Laternen sind erkennbar
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 027

##### ANFANG MODUL 028
MODUL 028: PARTIKEL
Meilenstein M2 (Lebendiges Viertel) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue ein Partikelsystem mit Niagara für Regen, Staub, Rauch und Funken, das sein Budget immer einhält.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 023 Wetter, 025 Materialien
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState

3. FUNKTIONEN MIT MESSWERTEN
- 60 Effekte im Katalog, Zusammensetzung aus max. 15 Niagara-Bausteinen
- Max. 40.000 GPU-Partikel im Bild, zusammen max. 0,40 ms
- Regen: 12.000 Tropfen in 20 m Umkreis, Spritzer auf 100 % der nassen Flächen
- Reifenrauch ab 25 % Schlupf, Staub auf Sand ab 20 km/h
- Start eines Effekts max. 1 Frame nach dem Ereignis
- Priorität: bei Überlast fallen zuerst Effekte über 40 m weg
- Kein Regen unter Dächern, Fehlerquote max. 1 %

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/028_Partikel/
- USLFxSubsystem (UWorldSubsystem): Play(Tag, Ort, Normale, Stärke)
- USLFxDef (USLDefinition): System, Priorität, Reichweite, max. Anzahl
- USLFxBudget: Messung und Drosselung
- Data Assets und Inhalte: NS_Rain, NS_Splash, NS_TireSmoke, NS_Dust, NS_Sparks, NS_Fire, NS_Steam, NS_Leaves, DA_FX_* (60)
- Empfängt SL.Event.Weather.Changed (FSLWeatherState) von Modul 023

5. ABLAUF
1. Subsystem mit Vorratshaltung (Pooling) über UNiagaraFunctionLibrary schreiben
2. Katalog mit Tag, Reichweite und Priorität anlegen
3. Regen als kamerafestes GPU-System bauen, Überdachung aus Modul 026 lesen, falls vorhanden
4. Aufprall-Effekte bündeln: Niagara Data Channel statt 100 einzelner Systeme [PRÜFEN]
5. Oberfläche je Einschlag abfragen und passenden Effekt wählen
6. Drosselung schreiben: ab 90 % Budget Rate um 25 % senken
7. Rauch und Staub mit Lumen-Licht und weichen Kanten versehen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[028] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > FX > Niagara System > New system from selected emitters: Fountain als Start
2. Emitter Properties > Sim Target auf GPUCompute Sim, Fixed Bounds setzen
3. Effect Type NET_World anlegen: Max Distance 60 m, Max Instances 40
4. Niagara Debugger (Tools > Debug) öffnen und Partikelzahl prüfen
5. PIE: sl.Fx.Play Dust 1.0 testet einen Effekt vor der Figur

7. ASSETS UND QUELLEN
- Rauch- und Funkentexturen: eigene Flipbooks oder Fab, 2K
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,40 ms (Volumetrik)
- CPU: kein eigenes Laufzeitbudget
- VRAM: max. 100 MB | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.028.PoolReuse: 500 Funken-Effekte in 10 s → max. 40 Instanzen angelegt
2. SL.Render.028.BudgetCap: 200 Effekte zugleich → max. 0,40 ms nach 0,5 s
3. SL.Render.028.RoofNoRain: 100 überdachte Punkte prüfen → max. 1 mit Tropfen
4. SL.Render.028.SurfaceMatch: 8 Oberflächen treffen → 8 passende Effekte
5. SL.Render.028.StartDelay: Ereignis senden → Effekt im nächsten Frame sichtbar
6. SL.Render.028.DistanceCull: Effekt in 80 m starten → wird nicht erzeugt

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Fehlende Fixed Bounds lässt GPU-Partikel verschwinden, wenn der Ursprung außer Sicht ist.
- Zu viele große durchsichtige Flächen: Überdeckung max. 4 Schichten.
- Pausieren: Partikel mit Weltzeit laufen lassen, nicht mit Echtzeit.

11. ABNAHME-CHECKLISTE
[ ] Gewitter mit 80 Autos bleibt im Budget
[ ] Alle 60 Effekte auf der Testkarte angesehen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 028

##### ANFANG MODUL 030
MODUL 030: GRAFIKEINSTELLUNGEN
Meilenstein M2 (Lebendiges Viertel) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Grafikeinstellungen, die sich selbst einmessen, verständlich erklären und 60 FPS auf dem Zielsystem sichern.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 021 Beleuchtung, 029 Kamera
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- 5 Stufen: Niedrig, Mittel, Hoch, Ultra, Eigene. Ziel-PC startet auf Hoch.
- Einmessung beim ersten Start in max. 45 s, Treffer der passenden Stufe in 95 % der Fälle
- TSR, Post und Hochskalierung max. 1,70 ms bei 1440p Quality (Eingang 1707 x 960)
- Dynamische Auflösung 60 bis 100 %, Reaktion in 0,25 s
- 22 Einzeloptionen, jede mit Vorschaubild und Angabe zu GPU- und Speicherkosten
- Änderung wirkt in max. 2 s, nur 3 Optionen brauchen einen Neustart
- Rückfrage nach Auflösungswechsel: Rückkehr nach 15 s ohne Bestätigung

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/030_Grafikeinstellungen/
- SLCore: USLGraphicsSettings (UGameUserSettings), damit SLUI ohne SLRender auskommt
- USLBenchmark: 3 Szenen à 10 s, Mittel und 99. Perzentil
- USLDynamicResPolicy
- SLUI-Anbindung nur über USLGraphicsSettings, eigene Oberfläche folgt in Modul 098
- Data Assets und Inhalte: DA_QualityPresets, Config/DefaultScalability.ini, Config/DefaultDeviceProfiles.ini
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Skalierungsgruppen für Schatten, Lumen, Nebel, Vegetation, Haare und Texturen definieren
2. Einstellungen mit Laden, Speichern und Prüfen schreiben
3. Einmessung bauen: Stufe mit 99. Perzentil unter 18 ms wählen
4. Dynamische Auflösung mit Ziel 15,5 ms GPU einrichten
5. TSR-Qualität und Schärfe einstellen, Schlierenbildung bei Regen prüfen
6. Speicheranzeige: geplanter gegen vorhandenen VRAM, Warnung ab 90 %
7. Schnittstelle für Hochskalierer anderer Hersteller vorsehen, ohne feste Abhängigkeit
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[030] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Project Settings > General Settings > Game User Settings Class = SLGraphicsSettings
2. Settings > Engine Scalability Settings: Stufen im Editor umschalten und vergleichen
3. DefaultScalability.ini öffnen und Gruppen [ShadowQuality@2] usw. anpassen
4. Konsole: stat unit, stat gpu und r.ScreenPercentage 66.7 prüfen

7. ASSETS UND QUELLEN
- 22 Vorschaubilder: eigene Bildschirmfotos aus dem Spiel, 960 x 540 px
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 1,70 ms (Post und TSR)
- CPU: kein eigenes Laufzeitbudget
- VRAM: max. 2.000 MB | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.030.PresetApply: alle Stufen setzen → CVars entsprechen DA_QualityPresets
2. SL.Render.030.TargetFps: Stufe Hoch auf RTX 4070 → Mittel max. 16,6 ms, 99. Perzentil max. 20 ms
3. SL.Render.030.ResolutionRevert: Auflösung ändern, 15 s warten → alte Auflösung aktiv
4. SL.Render.030.DynResReact: GPU-Last +5 ms → Auflösung sinkt in 0,25 s
5. SL.Render.030.PersistSettings: ändern und neu starten → 22 von 22 Werten erhalten
6. SL.Render.030.BadConfig: defekte Ini laden → Standardwerte, kein Absturz

10. SONDERFÄLLE UND TYPISCHE FEHLER
- TSR-Schlieren hinter Regen: Partikel in Responsive-AA-Behandlung geben [PRÜFEN].
- Vollbild auf zweitem Monitor: Auflösung des aktiven Monitors lesen.
- Laptop mit 2 GPUs: stärkere Karte wählen und Namen anzeigen.

11. ABNAHME-CHECKLISTE
[ ] Jede Option hat eine sichtbare oder messbare Wirkung
[ ] Einmessung auf 3 verschiedenen PCs geprüft
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 030

##### ANFANG MODUL 034
MODUL 034: MOTION MATCHING
Meilenstein M2 (Lebendiges Viertel) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Ersetze die Blendspaces durch Motion Matching, damit Starts, Stopps und Drehungen wie bei echten Menschen aussehen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 031 Laufen
- Schnittstellen: keine aus Master 4.1 nötig

3. FUNKTIONEN MIT MESSWERTEN
- Datenbank mit 45 min Bewegung, 30 Bilder je Sekunde, max. 400 MB RAM
- Suche 1-mal je 0,1 s und Figur, max. 0,05 ms
- 1 Spielerfigur und 25 nahe NPCs zusammen max. 1,20 ms auf dem kritischen Pfad
- Fußrutschen max. 2 cm je Schritt, vorher 3 cm
- Reaktion auf Richtungswechsel max. 0,15 s
- 6 Stile: Neutral, Eilig, Müde, Verletzt, Betrunken, Bewaffnet
- Ferne NPCs: 40 bis 80 m mit 15 Hz, darüber mit 5 Hz

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/034_Motion-Matching/
- USLMotionMatchingAnimInstance (UAnimInstance)
- USLTrajectoryComponent: 1 s Verlauf, 1 s Vorhersage
- USLLocomotionStyleDef (USLDefinition)
- Data Assets und Inhalte: PSS_Locomotion (Schema), PSD_Walk, PSD_Jog, PSD_Sprint, PSD_Stop, PSD_Turn, CHT_Locomotion (Chooser)
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Schema mit Fußposition, Fußtempo und Trajektorie anlegen
2. Animationen nach Tempo und Stil in Datenbanken sortieren
3. Trajektorie aus Eingabe und Bewegung vorhersagen [PRÜFEN: eingebaute Trajectory-Komponente in 5.9]
4. Chooser wählt Datenbank nach Zustand, Stil und Oberfläche
5. Ergebnis mit Fuß-IK aus Modul 031 verbinden
6. Aktualisierungsrate nach Entfernung über Animation Budget Allocator steuern
7. Kosten messen, Zahl der Merkmale senken, bis das Budget passt
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[034] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Plugins Pose Search und Chooser aktivieren, Editor neu starten
2. Rechtsklick > Animation > Motion Matching > Pose Search Schema anlegen, Skelett wählen
3. Pose Search Database anlegen, Animationen hineinziehen, Mirror aktivieren
4. ABP_Character: Knoten Motion Matching einfügen, Database über Chooser setzen
5. Rewind Debugger öffnen (Tools > Debug), gewählte Posen prüfen

7. ASSETS UND QUELLEN
- Bewegungsdaten: Game Animation Sample von Epic über Fab, dazu eigene Aufnahmen je Stil
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 1,20 ms (Animation)
- VRAM: kein eigener Bedarf | RAM: max. 400 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.034.FootSlide: 60 s Zufallslauf → Rutschen max. 2 cm je Schritt in 95 %
2. SL.Character.034.TurnResponse: 180-Grad-Wechsel im Joggen → Fuß setzt nach max. 0,15 s um
3. SL.Character.034.SearchCost: 26 Figuren → max. 1,20 ms
4. SL.Character.034.StyleSwitch: Neutral zu Verletzt → Übergang in 0,4 s ohne Sprung
5. SL.Character.034.SpeedKept: Tempotest aus Modul 031 wiederholen → 1,4, 3,5 und 6,5 m/s
6. SL.Character.034.MemorySize: Datenbank laden → max. 400 MB

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zu wenige Stopp-Clips: Figur tänzelt vor dem Stand. Je Tempo mindestens 8 Stopps.
- Trajektorie zu lang: Figur reagiert träge. Vorhersage auf 1 s begrenzen.
- Spiegeln vertauscht Waffen- und Handyhand. Gespiegelte Clips für diese Stile sperren.

11. ABNAHME-CHECKLISTE
[ ] Blindvergleich: 8 von 10 Testern bevorzugen die neue Bewegung
[ ] Treppen- und Stopptests aus Modul 031 bleiben grün
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 034

##### ANFANG MODUL 042
MODUL 042: AUTOS
Meilenstein M2 (Lebendiges Viertel) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue 10 eigene Serienautos mit Innenraum, Licht und Funktionen, die sich messbar unterschiedlich fahren.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 025 Materialien, 041 Fahrphysik
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState

3. FUNKTIONEN MIT MESSWERTEN
- 10 Modelle in 5 Klassen: Kleinwagen, Limousine, Geländewagen, Transporter, Sportwagen
- 0-100 km/h: 13,0 s, 7,5 s, 9,5 s, 14,0 s und 3,9 s
- Je Auto max. 350.000 Dreiecke mit Nanite, Innenraum in eigener Stufe unter 8 m
- Alle Türen, Haube und Kofferraum beweglich, Fenster mit 4 Zuständen
- Anzeigen echt: Tacho, Drehzahl, Tank, Abweichung max. 1 km/h
- 24 Lacke je Modell aus Parametern, 0 zusätzliche Texturen
- Tank 50 l, Verbrauch 7 l je 100 km, Spielfaktor 4

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/042_Autos/
- ASLCar (ASLVehicle), USLCarPartsComponent, USLCarLightsComponent, USLFuelComponent
- USLCarDashboard: Material-Anzeigen aus FSLVehicleState
- Data Assets und Inhalte: DA_Vehicle_Halden_Kiesel, _Brasa_Corrente, _Nordkai_Lotse, _Salto_GT und 6 weitere
- Data Assets und Inhalte: SK_Car_*, MI_CarPaint_*, DA_VehiclePhys_* (10)
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Teileliste festlegen: Karosserie, 4 Türen, Haube, Heck, Scheiben, Räder, Sitze, Lenkrad
2. ASLCar mit Teilen und Lichtern schreiben, Werte aus USLVehicleDef
3. 10 Physik-Data-Assets aus dem Messstand von Modul 041 abstimmen
4. Lichtlogik: Abblendlicht automatisch unter 200 lx, Bremslicht ab 5 % Pedal, Blinker 1,5 Hz
5. Anzeigen mit Material-Parametern treiben
6. Tank und Verbrauch nach Last rechnen, leerer Tank stoppt den Motor nach 5 s
7. Entfernungsstufen: Innenraum aus ab 25 m, Anzeigen aus ab 10 m
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[042] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. SK_Car importieren, Knochen für Räder, Türen und Lenkrad prüfen
2. BP_Car_Corrente aus ASLCar ableiten, Vehicle Def zuweisen
3. Sockets für Lichter setzen: Head_L, Head_R, Tail_L, Tail_R, Blink_*
4. Material M_CarPaint Instanz anlegen, Flake-Dichte und Klarlack einstellen
5. Auf L_Test_042 alle 10 Autos nebeneinander stellen und Lichtprobe machen

7. ASSETS UND QUELLEN
- Fahrzeugmodelle: eigene Entwürfe oder Fab-Modelle ohne reales Vorbild
- Markennamen und Logos: eigene Erstellung, vor Release markenrechtlich prüfen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,30 ms (Geometrie)
- CPU: im Budget von Modul 041 enthalten
- VRAM: max. 400 MB | RAM: max. 400 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.042.AllAccel: Messstand für 10 Autos → Zielwerte je Klasse, Abweichung unter 5 %
2. SL.Vehicle.042.DashboardSpeed: 0 bis 200 km/h → Anzeige max. 1 km/h daneben
3. SL.Vehicle.042.LightsAuto: Beleuchtung unter 200 lx senken → Abblendlicht in max. 1 s an
4. SL.Vehicle.042.FuelRange: 100 km Normfahrt → 7 l mal Faktor 4, Abweichung max. 5 %
5. SL.Vehicle.042.DoorClearance: alle Türen öffnen → 0 Durchdringungen
6. SL.Vehicle.042.LodCost: 80 Autos auf der Kreuzung → Geometrie max. 0,30 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Scheiben von innen und außen: doppelseitiges Glas nur im Innenraum.
- Räder wachsen bei Nanite-Skelettmeshes nicht mit. Raddurchmesser im Setup prüfen.
- Ähnlichkeit zu echten Autos vermeiden: Front, Heck und Silhouette eigenständig entwerfen.

11. ABNAHME-CHECKLISTE
[ ] Alle 10 Autos lassen sich mit Modul 050 betreten
[ ] Blindtest: Tester ordnen 5 Klassen nur am Fahrgefühl richtig zu
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 042

##### ANFANG MODUL 051
MODUL 051: MASSENSIMULATION
Meilenstein M2 (Lebendiges Viertel) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Simuliere Tausende Bewohner mit Mass Entity und mache nahe Bewohner nahtlos zu vollwertigen Figuren.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 006 Datenmodell, 010 World Partition
- Stellt bereit: ISLCrowdQuery mit GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- 200 Figuren in voller Simulation, 3.000 vereinfachte in Sicht, 20.000 als reine Daten
- 4 Stufen: Actor bis 30 m, Skelett-Instanz bis 80 m, Standbild-Mesh bis 400 m, Daten darüber
- Wechsel der Stufe ohne sichtbaren Sprung, Ortsfehler max. 5 cm
- Wechsel zum Actor max. 0,3 ms, max. 4 je Frame
- Umkreissuche 50 m über 20.000 Bewohner max. 0,05 ms
- Gleiche Person behält Gesicht, Kleidung und Namen über FGuid, 100 % Wiederkehr
- KI-Anteil max. 0,90 ms, Geometrie max. 0,35 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/051_Massensimulation/
- USLCrowdSubsystem (UWorldSubsystem), implementiert ISLCrowdQuery
- FSLIdentityFragment, FSLMovementFragment, FSLActivityFragment (FMassFragment)
- USLCrowdLodProcessor, USLCrowdMoveProcessor, USLCrowdPromoteProcessor (UMassProcessor)
- ASLCitizen: Actor-Stufe
- Data Assets und Inhalte: DA_MassConfig_Citizen (UMassEntityConfigAsset), DA_CrowdVariation, SK_Crowd_* (30 Körper)
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Fragmente klein halten: max. 128 Byte je Bewohner
2. Räumliches Raster mit 25-m-Zellen für Suche und Ausweichen schreiben
3. Bewegungsprozess mit einfachem Zielpunkt schreiben, Wege folgen in Modul 056
4. Stufenwahl mit 10 % Hysterese gegen Flackern bauen
5. PromoteToActor mit Vorrat von 40 vorbereiteten Actors umsetzen
6. Aussehen aus FGuid ableiten: Körper, Gesicht, Kleidung, Farben
7. 20.000 Bewohner auf Port Halden verteilen und messen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[051] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Plugins MassGameplay, MassAI und MassCrowd aktivieren [PRÜFEN: Namen und Status in 5.9]
2. Rechtsklick > Miscellaneous > Data Asset > MassEntityConfigAsset: DA_MassConfig_Citizen
3. Traits hinzufügen: Movement, Avoidance, Visualization, SLIdentity
4. Mass Spawner in die Karte ziehen, Config zuweisen, Anzahl 2000 zum Testen
5. PIE: Mass Debugger über Tools > Debug öffnen, Fragmente ansehen

7. ASSETS UND QUELLEN
- 30 Grundkörper: MetaHuman, reduziert für Menge, eigene Gestaltung
- Kleidung vorläufig einfach, Modul 037 ersetzt sie
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,35 ms (Geometrie)
- CPU: 0,90 ms (KI)
- VRAM: max. 500 MB | RAM: max. 700 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.051.Count20k: 20.000 Bewohner starten → KI max. 0,90 ms, RAM max. 700 MB
2. SL.AI.051.PromoteStable: gleiche Person 20-mal heran- und wegzoomen → Aussehen und FGuid gleich
3. SL.AI.051.LodPop: Stufenwechsel filmen → Ortsfehler max. 5 cm, kein leerer Frame
4. SL.AI.051.RadiusQuery: 1.000 Suchen mit 50 m → je max. 0,05 ms, Ergebnis wie Vergleichsrechnung
5. SL.AI.051.PromoteLimit: 100 Personen zugleich anfordern → max. 4 je Frame, alle nach 0,5 s
6. SL.AI.051.StreamOut: Viertel verlassen und zurückkehren → gleiche Personenzahl, Abweichung 0

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Actor-Zustand geht beim Zurückstufen verloren: Verletzung und Ziel ins Fragment schreiben.
- Mass-API ändert sich zwischen Versionen. Nur in SLAI verwenden, nie in SLCore.
- Zwillinge im Bild: gleiches Gesicht frühestens in 40 m Abstand zulassen.

11. ABNAHME-CHECKLISTE
[ ] Platz mit 200 Personen wirkt 5 min ohne sichtbare Fehler
[ ] Kosten bei 20.000 Bewohnern protokolliert
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 051

##### ANFANG MODUL 055
MODUL 055: VERKEHR
Meilenstein M2 (Lebendiges Viertel) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue einen Verkehr, der Regeln kennt, Abstand hält, Fehler macht und auf den Spieler reagiert.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 011 Straßennetz, 042 Autos, 051 Massensimulation
- Nutzt: ISLRoadGraph (Modul 011): GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- 80 Autos in voller Simulation, bis 600 vereinfacht in der Ferne
- Abstand 1,8 s, bei Regen 2,5 s, Bremsreaktion 0,6 bis 1,2 s
- Unfälle ohne Spieler: max. 1 je 30 min in 1 km²
- Dichte: 7 bis 9 Uhr 100 %, mittags 60 %, 3 Uhr nachts 8 %
- 12 % der Fahrer fahren 10 bis 20 % zu schnell, 3 % nutzen das Handy
- Stau löst sich nach Ende der Störung in max. 90 s auf
- Kosten max. 0,50 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/055_Verkehr/
- USLTrafficSubsystem (UWorldSubsystem): Dichte, Erzeugen, Entfernen
- USLDriverBrain: Folgemodell, Spurwechsel, Kreuzung
- FSLTrafficFragment, USLTrafficFarProcessor (UMassProcessor)
- USLDriverPersona (USLDefinition): Tempo, Geduld, Aufmerksamkeit
- Data Assets und Inhalte: DA_TrafficDensity_City, _Highway, _Rural, DA_Driver_* (8)
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Ferne Autos als Mass-Einheiten auf Spuren bewegen
2. Nahe Autos auf ISLVehicleSim umstellen, ab 120 m Entfernung
3. Folgemodell (Intelligent Driver Model) mit Zeitabstand und Wunschtempo schreiben
4. Kreuzungen: Ampel, Vorfahrt, Reservierung der Kreuzungsfläche
5. Spurwechsel mit Lückenprüfung 20 m hinten und 10 m vorn
6. Verhalten bei Hindernis: hupen nach 4 s, umfahren nach 10 s, wenden nach 40 s
7. Erzeugen nur außer Sicht oder ab 250 m, Entfernen ab 350 m
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[055] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_TrafficManager in L_Veyara platzieren, Dichteprofil wählen
2. DA_Driver_Impatient anlegen: Zeitabstand 1,2 s, Geduld 3 s
3. Show > ZoneGraph einschalten und Spurrichtung an 5 Kreuzungen prüfen
4. PIE: sl.Traffic.Debug 1 zeigt Ziel, Abstand und Zustand je Auto

7. ASSETS UND QUELLEN
- Autos aus Modul 042, keine weiteren Assets
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: 0,50 ms (KI)
- VRAM: in Modul 042 enthalten | RAM: max. 150 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.055.HeadwayDry: 10 min messen → Zeitabstand 1,8 s, Abweichung max. 10 %
2. SL.AI.055.AccidentRate: 5 h Simulation ohne Spieler → max. 10 Unfälle auf 1 km²
3. SL.AI.055.RedLight: 1.000 Autos an Ampeln → max. 0,5 % fahren bei Rot
4. SL.AI.055.JamRecovery: Spur 60 s blockieren, freigeben → Tempo normal nach max. 90 s
5. SL.AI.055.DensityCurve: 24 h zählen → Kurve wie DA_TrafficDensity_City, Abweichung max. 8 %
6. SL.AI.055.Cost: 80 volle und 600 ferne Autos → max. 0,50 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Verklemmung an Kreuzungen: Reservierung nach 8 s freigeben.
- Autos entstehen im Blickfeld: Sichtprüfung auch über Spiegel und Zielfernrohr rechnen.
- Wechsel von fern zu nah auf Brücken: Spur-ID übernehmen, nicht neu suchen.

11. ABNAHME-CHECKLISTE
[ ] 20 min Mitfahren als Beifahrer ohne unsinniges Verhalten
[ ] Verkehr reagiert auf stehendes Spielerauto
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 055

##### ANFANG MODUL 056
MODUL 056: FUSSGÄNGERWEGE
Meilenstein M2 (Lebendiges Viertel) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Führe Fußgänger auf Gehwegen, über Zebrastreifen und durch Menschenmengen, ohne dass sie zusammenstoßen oder stehen bleiben.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 011 Straßennetz, 051 Massensimulation
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLRoadGraph (Modul 011): GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>

3. FUNKTIONEN MIT MESSWERTEN
- Gehtempo normalverteilt 1,35 m/s, Streuung 0,20 m/s, bei Regen +15 %
- Ausweichen ab 2,5 m, Überschneidung von Körpern unter 1 % der Zeit
- Dichte bis 1,5 Personen je m², darüber Umweg
- Ampeln: 92 % warten auf Grün, 8 % gehen bei freier Straße
- Wegsuche über 2 km max. 1 ms im Hintergrund, 50 Anfragen je Sekunde
- Festhänger: max. 1 von 1.000 Personen länger als 10 s
- Kosten max. 0,25 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/056_Fussgaengerwege/
- USLPedestrianPathSubsystem: Wegnetz, Anfragen, Zwischenspeicher
- USLPedestrianMoveProcessor, USLPedestrianAvoidProcessor (UMassProcessor)
- ASLCrosswalk: Zustand der Fußgängerampel
- USLStuckResolver
- Data Assets und Inhalte: DA_PedestrianSettings, ZoneGraph-Profil Sidewalk 3,0 m mit 4 Spuren
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Gehwege aus Modul 011 als ZoneGraph-Spuren ausgeben
2. Zebrastreifen und Ampeln als Verbindungen mit Zustand anlegen
3. Wegsuche auf dem Gehwegnetz mit Zwischenspeicher für 500 Ziele schreiben
4. Ausweichen mit Kraftmodell, Rechtsverkehr als leichte Vorliebe
5. Plätze und Parks über NavMesh lösen, Übergang am Spurende
6. Festhänger nach 5 s neu planen, nach 10 s außer Sicht versetzen
7. Paare und Gruppen bis 4 Personen nebeneinander gehen lassen, Abstand 0,8 m
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[056] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. ZoneGraph > Lane Profile „Sidewalk“ mit 4 Spuren à 75 cm anlegen
2. Nav Mesh Bounds Volume über den Block ziehen, Taste P zeigt das Netz
3. BP_Crosswalk auf die Kreuzung setzen, Ampel im Details-Panel verknüpfen
4. PIE: sl.Ped.Debug 1 zeigt Wege und Ausweichkräfte

7. ASSETS UND QUELLEN
- Keine neuen Assets
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,25 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.056.SpeedDistribution: 1.000 Personen messen → Mittel 1,35 m/s, Streuung 0,20, Abweichung max. 5 %
2. SL.AI.056.Overlap: 200 Personen auf dem Platz, 10 min → Überschneidung unter 1 % der Zeit
3. SL.AI.056.CrossingRule: 2.000 Querungen → 92 % bei Grün, Abweichung max. 2 Punkte
4. SL.AI.056.StuckRate: 1.000 Personen, 1 h → max. 1 länger als 10 s fest
5. SL.AI.056.PathCost: 50 Anfragen je Sekunde → max. 0,25 ms auf dem kritischen Pfad
6. SL.AI.056.GroupSpacing: 50 Paare → Abstand 0,8 m, Abweichung max. 0,2 m

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Geparkte Autos auf dem Gehweg: als Hindernis melden, Umweg über Parkstreifen erlauben.
- Zwei Personen weichen in dieselbe Richtung aus: feste Seite nach FGuid wählen.
- NavMesh über Zellgrenzen: World-Partition-NavMesh aktivieren [PRÜFEN].

11. ABNAHME-CHECKLISTE
[ ] Zeitraffer über 1 Spieltag zeigt keinen Menschenstau
[ ] Spieler kann durch die Menge gehen, ohne zu kleben
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 056

##### ANFANG MODUL 057
MODUL 057: REAKTIONEN
Meilenstein M2 (Lebendiges Viertel) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Bewohner auf Lärm, Gefahr, Hupen, Wetter und den Spieler sichtbar verschieden reagieren.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 034 Motion Matching, 051 Massensimulation, 056 Fußgängerwege
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- 18 Reizarten mit Reichweite, z. B. Hupe 30 m, Unfall 60 m, Schuss 150 m
- Reaktionszeit 0,2 bis 0,6 s, weiter Entfernte später
- 12 Reaktionen: schauen, filmen, helfen, fliehen, ducken, schimpfen, Notruf und weitere
- 6 Charaktertypen mit eigener Verteilung, z. B. Mutige helfen zu 40 %, Ängstliche fliehen zu 85 %
- Regen: 60 % öffnen Schirm oder suchen Schutz in max. 20 s
- Rückkehr zum Alltag nach 30 bis 120 s
- Max. 40 gleichzeitige Reaktionen, max. 0,20 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/057_Reaktionen/
- USLStimulusSubsystem: Reize sammeln, Umkreis abfragen
- USLReactionComponent an ASLCitizen, FSLReactionFragment für ferne Personen
- USLPersonalityDef (USLDefinition)
- StateTree-Aufgaben: FSLTask_LookAt, FSLTask_Flee, FSLTask_Film, FSLTask_CallEmergency
- Data Assets und Inhalte: ST_Reaction, DA_Stimulus_* (18), DA_Personality_* (6), AM_React_* (24)
- Empfängt SL.Event.Weather.Changed (FSLWeatherState) von Modul 023
- Empfängt SL.Event.Vehicle.Impact (FSLHitInfo) von Modul 041
- Empfängt SL.Event.Damage.Applied (FSLHitInfo) von Modul 075

5. ABLAUF
1. Reize als Datensatz mit Stärke, Reichweite und Dauer schreiben
2. Ereignisse Impact, Damage und Weather in Reize übersetzen
3. StateTree mit Auswahl nach Charakter, Nähe und Stärke bauen
4. Flucht: Ziel 60 m entfernt, weg von der Gefahr, über Wege aus Modul 056
5. Kettenreaktion: Fliehende warnen andere in 10 m, max. 3 Stufen
6. Blickkontakt: Figuren in 4 m sehen den Spieler zu 30 % für 0,5 bis 2 s an
7. Zufall mit festem Startwert je Person, damit Tests wiederholbar sind
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[057] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > Artificial Intelligence > StateTree > ST_Reaction, Schema „StateTree Component“
2. Zustände Idle, Notice, React, Recover anlegen und Übergänge setzen
3. BP_Citizen: State Tree Component hinzufügen, ST_Reaction zuweisen
4. PIE: sl.Stimulus.Send Horn 1.0 löst einen Reiz am Fadenkreuz aus
5. StateTree Debugger öffnen und aktiven Zustand prüfen

7. ASSETS UND QUELLEN
- Reaktions-Animationen: eigene Aufnahmen oder Fab, mindestens 24 Clips
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,20 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.057.ReactionTime: 200 Reize messen → 0,2 bis 0,6 s in 95 % der Fälle
2. SL.AI.057.PersonalitySplit: 1.000 Ängstliche mit Schuss → 85 % fliehen, Abweichung max. 3 Punkte
3. SL.AI.057.RangeLimit: Hupe, Person in 35 m → keine Reaktion
4. SL.AI.057.RainShelter: Regen starten → 60 % reagieren in 20 s, Abweichung max. 5 Punkte
5. SL.AI.057.BackToNormal: Reiz beenden → 100 % nach 120 s im Alltag
6. SL.AI.057.MassPanic: 200 Personen, 1 Knall → max. 40 volle Reaktionen, max. 0,20 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Alle reagieren gleichzeitig: Verzögerung nach Entfernung mit 340 m/s plus Zufall.
- Flucht in den Verkehr: Fahrbahn 5-mal teurer rechnen.
- Dauerreiz (Alarmanlage): nach 20 s Gewöhnung einbauen.

11. ABNAHME-CHECKLISTE
[ ] 10 Reize vor Publikum getestet, Reaktionen wirken verschieden
[ ] Kein Bewohner bleibt länger als 120 s in einer Reaktion
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 057

##### ANFANG MODUL 092
MODUL 092: UMGEBUNG UND RAUMKLANG
Meilenstein M2 (Lebendiges Viertel) | Bereich SLAudio | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine Klangwelt, in der Ort, Wetter, Tageszeit und Raum mit geschlossenen Augen erkennbar sind.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 010 World Partition, 023 Wetter
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool

3. FUNKTIONEN MIT MESSWERTEN
- Max. 96 hörbare Stimmen, max. 0,25 ms auf dem kritischen Pfad
- 14 Klangzonen für M2 (Kreuzung, Gasse, Park, Hof, Hafen usw.), Überblendung 2 s
- Raumhall: 6 Raumtypen, Nachhall 0,3 bis 4,5 s, Wechsel in 0,5 s
- Verdeckung: Wand senkt um 12 bis 18 dB und filtert über 1,2 kHz
- Lautheit gesamt -23 LUFS, Spitzen max. -1 dBTP
- Regen klingt auf 5 Materialien verschieden: Blech, Glas, Asphalt, Laub, Wasser
- Latenz Bild zu Ton max. 40 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAudio/Public und Private | Inhalte: Content/SL/Audio/092_Umgebung-und-Raumklang/
- USLAmbienceSubsystem (UWorldSubsystem): Zonen, Mischung, Tageszeit
- USLAcousticProbe: Raumgröße und Verdeckung mit 16 Strahlen je 0,2 s
- USLSoundDef (USLDefinition): MetaSound, Priorität, Reichweite
- Data Assets und Inhalte: MS_Ambience_*, MS_Rain, MS_Wind, SMX_Master, SC_World, ATT_Small, ATT_Large, DA_AmbienceZone_* (14)
- Empfängt SL.Event.Time.HourChanged (int32 Hour) von Modul 002
- Empfängt SL.Event.Weather.Changed (FSLWeatherState) von Modul 023

5. ABLAUF
1. Lautstärkeplan mit Bussen anlegen: Welt, Fahrzeug, Sprache, Musik, UI
2. Klangzonen als Volumen mit Priorität und Tageskurve schreiben
3. MetaSounds für Wind und Regen mit Parametern Stärke und Material bauen
4. Raummessung: Strahlen, mittlere Länge und offener Anteil ergeben Raumtyp
5. Verdeckung je Quelle mit 1 Strahl, max. 20 je Frame verteilt
6. Stimmenlimit mit Sound Concurrency und Priorität umsetzen
7. Mischung auf 3 Geräten prüfen: Kopfhörer, Stereo, 5.1
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[092] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > Audio > MetaSound Source > MS_Rain, Eingänge Intensity und Material anlegen
2. Rechtsklick > Audio > Mix > Sound Submix: SMX_Master mit Unterbussen anlegen
3. BP_AmbienceZone in den Hafen ziehen, Definition zuweisen, Priorität 10
4. Project Settings > Audio: Max Channels 96, Sample Rate 48000
5. PIE: stat Audio und sl.Audio.Debug 1 anzeigen

7. ASSETS UND QUELLEN
- Aufnahmen: eigene Feldaufnahmen, ergänzt durch Fab-Pakete mit Spiel-Lizenz, 48 kHz, 24 Bit
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,25 ms (UI und Audio)
- VRAM: kein eigener Bedarf | RAM: max. 300 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Audio.092.VoiceLimit: 300 Quellen starten → max. 96 hörbar, wichtigste zuerst
2. SL.Audio.092.ZoneBlend: Gasse zu Kreuzung gehen → Überblendung 2 s, kein Pegelsprung über 3 dB
3. SL.Audio.092.Occlusion: Quelle hinter Wand → 12 bis 18 dB leiser
4. SL.Audio.092.ReverbSwitch: Straße zu Tiefgarage → Nachhall von 0,5 auf 3,0 s in 0,5 s
5. SL.Audio.092.Loudness: 10 min Messlauf → -23 LUFS, Abweichung max. 1 LU
6. SL.Audio.092.CpuCost: Gewitter an der Kreuzung → max. 0,25 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Hörer sitzt an der Kamera, Schritte klingen zu leise: Hörer 30 % zur Figur schieben.
- Regen im Haus zu laut: Überdachung aus Raummessung nutzen.
- Schleifen mit hörbarem Anfang: Startpunkt zufällig wählen, mindestens 60 s Länge.

11. ABNAHME-CHECKLISTE
[ ] Hörtest: 8 von 10 Personen erkennen 5 Orte ohne Bild
[ ] Keine Übersteuerung im Gewitter
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 092

##### ANFANG MODUL 093
MODUL 093: FAHRZEUGKLANG
Meilenstein M2 (Lebendiges Viertel) | Bereich SLAudio | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Gib jedem Fahrzeug einen eigenen Klang aus Motor, Reifen, Wind und Karosserie, der dem Fahrzustand folgt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 041 Fahrphysik, 042 Autos, 092 Umgebung und Raumklang
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState

3. FUNKTIONEN MIT MESSWERTEN
- Motorklang aus 4 Lastschichten und 8 Drehzahlbereichen, Verzögerung max. 30 ms
- 10 Fahrzeugstimmen, Drehzahlbereich 700 bis 7.500 U/min ohne hörbare Stufen
- Reifen: Rollgeräusch auf 8 Oberflächen, Quietschen ab 12 % Schlupf
- Wind ab 60 km/h, +6 dB je Verdopplung des Tempos
- Doppler-Effekt für vorbeifahrende Autos, Tonhöhe bei 100 km/h +8 und -7 %
- Volle Klangstufe für 6 Autos, einfache für 20, ab 120 m nur Verkehrsrauschen
- Kosten max. 0,15 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAudio/Public und Private | Inhalte: Content/SL/Audio/093_Fahrzeugklang/
- USLVehicleAudioComponent, USLVehicleAudioDef (USLDefinition)
- USLTrafficAudioSubsystem: Auswahl der 6 wichtigsten Autos
- ESLVehicleAudioLod: Full, Simple, Bed
- Data Assets und Inhalte: MS_Engine_Combustion, MS_Engine_Electric, MS_Tires, MS_Wind, MS_Impact, DA_VehAudio_* (10)
- Empfängt SL.Event.Vehicle.Entered (Actor) von Modul 050
- Empfängt SL.Event.Vehicle.Exited (Actor) von Modul 050
- Empfängt SL.Event.Vehicle.Impact (FSLHitInfo) von Modul 041

5. ABLAUF
1. MetaSound mit Eingängen Rpm, Load, Gear, Damage bauen
2. Motoraufnahmen in Körner schneiden und nach Drehzahl abspielen
3. Fahrzustand 60-mal je Sekunde aus ISLVehicleSim übergeben und glätten (20 ms)
4. Reifenklang nach Oberfläche, Schlupf und Nässe mischen
5. Innenraum: Filter 2 kHz und -8 dB außen, offenes Fenster hebt um 5 dB
6. Aufprall aus Vehicle.Impact in 4 Stärken abspielen
7. Stufenwahl nach Entfernung und Lautstärke, Wechsel in 0,3 s
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[093] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. MS_Engine_Combustion öffnen, Wave Player je Lastschicht anlegen, Crossfade by Param verbinden
2. BP_Car_Corrente: Vehicle Audio Component hinzufügen, DA_VehAudio_Corrente zuweisen
3. ATT_Vehicle anlegen: Innenradius 3 m, Abfall bis 120 m, Doppler über Submix-Effekt oder Tonhöhe
4. PIE: sl.Audio.Vehicle 1 zeigt Drehzahl, Last und Stufe

7. ASSETS UND QUELLEN
- Motoren: eigene Aufnahmen auf dem Prüfstand oder Fab-Pakete mit Spiel-Lizenz
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,15 ms (UI und Audio)
- VRAM: kein eigener Bedarf | RAM: max. 150 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Audio.093.RpmSweep: 700 bis 7.500 U/min in 10 s → kein Pegelsprung über 2 dB
2. SL.Audio.093.Latency: Gas geben und Ton messen → max. 30 ms
3. SL.Audio.093.SquealSlip: Schlupf 11 und 13 % → aus und an
4. SL.Audio.093.LodCount: 80 Autos → 6 volle, 20 einfache, Rest Rauschen
5. SL.Audio.093.Doppler: Vorbeifahrt mit 100 km/h → +8 und -7 %, Abweichung max. 1 Punkt
6. SL.Audio.093.CpuCost: Kreuzung mit 80 Autos → max. 0,15 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Klickgeräusche beim Schalten: Körner mit 5 ms überblenden.
- Stehende Autos mit Motor aus dürfen keine Stimme belegen.
- Mehrere gleiche Autos phasengleich: Startphase und Tonhöhe um 2 % streuen.

11. ABNAHME-CHECKLISTE
[ ] 5 Autos sind blind unterscheidbar
[ ] 10 min Fahrt ohne Knackser
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 093

##### ANFANG MODUL 097
MODUL 097: KARTE UND HUD
Meilenstein M2 (Lebendiges Viertel) | Bereich SLUI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue HUD und Karte in eigenem Entwurf, die alles Nötige zeigen und sonst verschwinden.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 003 Eingabe, 005 Ereignisse, 011 Straßennetz
- Nutzt: ISLRoadGraph (Modul 011): GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- HUD-Elemente erscheinen nur bei Bedarf und verschwinden nach 4 s
- Eigener Entwurf: Kompassband oben mit 180 Grad Sicht und Entfernungsangaben, keine runde Eck-Minikarte
- Karte öffnet in max. 0,3 s, zeigt 150 km², Zoom 1:2.000 bis 1:100.000 mit 60 FPS
- Route: Anzeige in max. 100 ms, neue Berechnung nach 30 m Abweichung
- Bis 300 Kartensymbole, 12 Filter
- Schrift mind. 24 px bei 1440p, Kontrast mind. 4,5:1
- Kosten: max. 0,30 ms GPU und 0,30 ms CPU

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLUI/Public und Private | Inhalte: Content/SL/UI/097_Karte-und-HUD/
- USLHudSubsystem, USLHudLayout (UCommonActivatableWidget)
- USLMapWidget, USLMapTileProvider, USLWaypointSubsystem
- ViewModels: USLVehicleViewModel, USLHealthViewModel, USLWantedViewModel (UMVVMViewModelBase)
- Data Assets und Inhalte: WBP_HUD, WBP_Map, WBP_Compass, WBP_Speed, T_MapTiles (256 px, 6 Stufen), DA_MapIcons, DA_UIStyle
- Empfängt SL.Event.Character.Switched (FName) von Modul 040
- Empfängt SL.Event.Vehicle.Entered (Actor) von Modul 050
- Empfängt SL.Event.Vehicle.Exited (Actor) von Modul 050
- Empfängt SL.Event.Damage.Applied (FSLHitInfo) von Modul 075
- Empfängt SL.Event.Wanted.LevelChanged (int32 Level) von Modul 063
- Empfängt SL.Event.Law.Arrested (FSLCrimeEvent) von Modul 067
- Empfängt SL.Event.Money.Changed (FSLMoneyPayload) von Modul 077
- Empfängt SL.Event.Mission.StateChanged (FName, ESLMissionState) von Modul 085
- Empfängt SL.Event.Save.Completed (bool) von Modul 004

5. ABLAUF
1. UI-Schichten mit CommonUI anlegen: HUD, Menü, Dialog, Meldung
2. ViewModels an Ereignisse binden, kein Abfragen je Frame
3. Kartenkacheln im Editor aus der Welt von oben rendern und nachzeichnen
4. Route aus ISLRoadGraph als Linie auf Karte und dezente Pfeile auf der Straße zeigen
5. Kompass mit Ziel, Entfernung und Himmelsrichtung bauen
6. Sichtbarkeitsregeln schreiben: Tempo nur im Auto, Gesundheit nur nach Änderung
7. Bedienung mit Maus, Tastatur und Gamepad prüfen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[097] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Plugins Common UI und UMG Viewmodel aktivieren
2. Project Settings > Engine > General Settings: Game Viewport Client Class = CommonGameViewportClient
3. Rechtsklick > User Interface > Widget Blueprint: WBP_HUD aus SLHudLayout ableiten
4. WBP_Speed öffnen > Window > Viewmodels > SLVehicleViewModel hinzufügen, Text an SpeedKmh binden
5. Widget Reflector (Tools > Debug) öffnen und unnötige Neuzeichnungen suchen

7. ASSETS UND QUELLEN
- Schrift: Open-Font-Lizenz mit deutschen Zeichen
- Symbole und Kartenstil: eigene Vektorzeichnungen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,30 ms (Post und TSR)
- CPU: 0,30 ms (UI und Audio)
- VRAM: max. 50 MB | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.UI.097.AutoHide: Gesundheit ändern → Anzeige erscheint in 0,1 s, verschwindet nach 4 s
2. SL.UI.097.MapOpenTime: 20-mal öffnen → max. 0,3 s
3. SL.UI.097.RouteUpdate: 30 m abbiegen → neue Route in max. 100 ms
4. SL.UI.097.IconLoad: 300 Symbole, Zoom über alle Stufen → max. 0,30 ms CPU
5. SL.UI.097.ContrastCheck: alle Texte vor hellem und dunklem Bild → mind. 4,5:1
6. SL.UI.097.GamepadOnly: alle Kartenfunktionen ohne Maus → 100 % erreichbar

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Ultrabreit 21:9: Elemente im sicheren Bereich von 16:9 halten, abschaltbar.
- Lange deutsche Wörter: Textfelder brauchen 35 % Reserve gegenüber Englisch.
- Karte bei Nacht zu hell: dunkles Farbschema ab EV100 unter 3.

11. ABNAHME-CHECKLISTE
[ ] 10 min Spiel ohne HUD bleibt verständlich
[ ] Kein Element erinnert an die Oberfläche eines bekannten Spiels
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 097

##### ANFANG MODUL 035
MODUL 035: GESICHTER
Meilenstein M3 (Kernspiel) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Gib Haupt- und Nebenfiguren Gesichter mit glaubwürdiger Mimik, Lippenbewegung und lebendigem Blick.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 006 Datenmodell, 025 Materialien, 034 Motion Matching
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*

3. FUNKTIONEN MIT MESSWERTEN
- 3 Stufen: Hauptfigur 100 % der Regler bis 5 m, NPC 40 % bis 15 m, darüber nur Blinzeln
- Lippen folgen dem Ton mit max. 40 ms Versatz, Deutsch und Englisch
- Blinzeln alle 2 bis 6 s, Dauer 0,15 s, Pupille 2 bis 7 mm nach Licht
- Blickziel wechselt alle 0,8 bis 3 s, Kopf folgt ab 20 Grad Augenwinkel
- 7 Grundgefühle, stufenlos mischbar, Übergang 0,3 bis 0,8 s
- Max. 2 volle und 12 mittlere Gesichter zugleich, max. 0,40 ms Animation

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/035_Gesichter/
- USLFaceComponent: Gefühl, Blick, Sprache, Stufe
- USLGazeController: Ziele nach Wichtigkeit
- USLFaceAnimInstance (UAnimInstance, thread-sicher)
- SLEditor: USLLipSyncBaker erzeugt Kurven aus Sprachdateien
- Data Assets und Inhalte: DA_Emotion_* (7), DA_FaceLod, AN_LipSync_* je Sprachzeile, ABP_Face
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Gefühl als Mischung aus 7 Posen mit Stärke 0 bis 1 schreiben
2. Blicksteuerung mit Zielliste bauen: Sprecher, Spieler, Bewegung, Zufall
3. Sprachdateien im Editor in Kurven umrechnen, Laufzeit spielt nur Kurven ab
4. Pupille an gemessene Helligkeit koppeln, Reaktion in 0,5 s
5. Stufenwahl nach Entfernung und Bildgröße mit Hysterese 10 %
6. Mit Reaktionen aus Modul 057 verbinden, z. B. Angst bei Flucht
7. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[035] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. MetaHuman-Figur öffnen, Skelett-Mesh Face prüfen, ABP_Face zuweisen
2. Sprachdatei im Content Browser wählen > Rechtsklick > MetaHuman Animator: Audio Driven Animation [PRÜFEN: Menüname]
3. Ergebnis als Animation Sequence exportieren und in AN_LipSync ablegen
4. L_Test_035 öffnen: 14 Köpfe in einer Reihe, sl.Face.Emotion Joy 1.0 ausführen

7. ASSETS UND QUELLEN
- Gesichter: MetaHuman, eigene Mischungen, keine realen Personen
- Mimikdaten: eigene Aufnahmen mit MetaHuman Animator und schriftlicher Einwilligung
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,10 ms (Haare)
- CPU: 0,40 ms (Animation)
- VRAM: in Modul 051 enthalten | RAM: max. 200 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.035.LipDelay: 20 Sätze abspielen → Versatz max. 40 ms
2. SL.Character.035.BlinkRate: 10 min beobachten → Abstand 2 bis 6 s, nie beide Augen länger als 0,4 s zu
3. SL.Character.035.GazeShare: Gespräch mit 2 Personen → Blick zu 60 bis 75 % beim Sprecher
4. SL.Character.035.PupilLight: 1 auf 1.000 lx wechseln → 6,5 auf 2,5 mm in 0,5 s, Abweichung max. 10 %
5. SL.Character.035.LodBudget: 2 volle und 12 mittlere Gesichter → max. 0,40 ms
6. SL.Character.035.EmotionBlend: Freude zu Angst → keine Pose außerhalb der Grenzen

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Starrer Blick wirkt unheimlich: kleine Augenbewegungen von 0,5 bis 1 Grad einbauen.
- Zähne ragen durch Lippen: Korrekturposen bei weiter Mundöffnung prüfen.
- Regler im ABP auf dem Game Thread berechnet: Kosten verdreifachen sich.

11. ABNAHME-CHECKLISTE
[ ] 10 Dialogzeilen aus 1 m Entfernung wirken stimmig
[ ] Fernere NPCs blinzeln und schauen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 035

##### ANFANG MODUL 036
MODUL 036: HAUT UND HAARE
Meilenstein M3 (Kernspiel) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Mache Haut, Schweiß, Schmutz und Strand-Haare aus nächster Nähe glaubwürdig und halte sie bezahlbar.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 023 Wetter, 025 Materialien, 035 Gesichter
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- Haut mit Substrate-Streuung: Reichweite 1,2 mm rot, 0,5 mm grün, 0,2 mm blau, Abweichung max. 10 %
- Schweiß ab Puls 130, voll nach 90 s Sprint, trocknet in 4 min
- Schmutz in 8 Körperzonen, je 0 bis 100 %, Wasser wäscht in 20 s ab
- Strand-Haare für max. 3 Figuren bis 6 m, je 60.000 Strähnen, danach Karten, ab 25 m Mesh
- Haarbewegung aus Wind und Lauf, nasses Haar 40 % weniger Volumen
- Haare max. 0,90 ms GPU, Speicher max. 300 MB VRAM

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/036_Haut-und-Haare/
- USLSkinStateComponent: Schweiß, Schmutz, Nässe, Blut je Zone
- USLHairComponent (nutzt UGroomComponent), USLHairLodPolicy
- FSLBodyZone: Kopf, Brust, Rücken, 2 Arme, 2 Beine, Hände
- Data Assets und Inhalte: M_Skin, M_Hair, GRM_Hair_* (24 Frisuren), DA_SkinSettings
- Empfängt SL.Event.Weather.Changed (FSLWeatherState) von Modul 023

5. ABLAUF
1. M_Skin mit Diffusionsprofil und 3 Rauheitsebenen bauen
2. Zustände je Zone als Parameter in Custom Primitive Data übergeben
3. Schweiß aus Belastung, Temperatur und Zeit berechnen
4. Schmutz aus Oberfläche, Sturz und Wetter sammeln
5. Frisuren mit Strands, Cards und Mesh in je 3 Stufen aufsetzen
6. Auswahl schreiben: nur die 3 nächsten Köpfe erhalten Strands
7. Messen im Gegenlicht, das ist der teuerste Fall
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[036] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Alembic-Frisur importieren: Import > Groom, Rotation X 90 Grad
2. Groom Asset öffnen > LOD: Stufe 0 Strands, Stufe 1 Cards, Stufe 2 Meshes
3. Rechtsklick auf Groom > Create Binding, Zielmesh Face wählen
4. BP_Character: Groom Component am Kopf anfügen, Binding zuweisen
5. Ansichtsmodus > Groom > Strands-Dichte prüfen

7. ASSETS UND QUELLEN
- Haut und Frisuren: MetaHuman, Rest eigene Grooms
- Schmutzmasken: eigene Texturen, 1K
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,90 ms (Haare)
- CPU: 0,10 ms (Animation)
- VRAM: max. 300 MB | RAM: max. 200 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.036.SweatTime: 90 s Sprint bei 25 Grad → Schweiß 100 %, Abweichung max. 5 %
2. SL.Character.036.RainWash: Schmutz 100 %, Regen 20 s → unter 5 %
3. SL.Character.036.StrandLimit: 10 Köpfe in 5 m → genau 3 mit Strands
4. SL.Character.036.HairCost: 3 Köpfe im Gegenlicht → max. 0,90 ms
5. SL.Character.036.LodSwitch: Kamera von 2 auf 30 m → kein sichtbarer Volumensprung über 10 %
6. SL.Character.036.WetHair: Nässe 100 % → Volumen 40 % kleiner in 60 s

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Haare sind in Lumen-Reflexionen teuer: dort nur Cards zulassen.
- Dunkle und helle Haut getrennt prüfen: 6 Hauttöne unter 3 Lichtarten vergleichen.
- Kapuze und Helm: passende Haarform wählen, sonst durchstoßen Strähnen.

11. ABNAHME-CHECKLISTE
[ ] Nahaufnahme aus 50 cm bei Sonne, Schatten und Neonlicht geprüft
[ ] Zustand bleibt nach Figurwechsel und Laden erhalten
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 036

##### ANFANG MODUL 037
MODUL 037: KLEIDUNG
Meilenstein M3 (Kernspiel) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Kleidung in Schichten, die fällt, nass und schmutzig wird und das Erkennen der Figur beeinflusst.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 006 Datenmodell, 023 Wetter, 025 Materialien, 034 Motion Matching
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- 9 Plätze: Kopf, Gesicht, Hals, Oberteil, Jacke, Hände, Hose, Schuhe, Tasche
- 180 Teile zum Start, 6 Farbvarianten je Teil
- Stoffsimulation für max. 4 Figuren bis 10 m, max. 0,20 ms Physik
- Durchdringung Haut zu Stoff in max. 1 % der Frames
- Nässe voll nach 60 s Regen, +12 % dunkler, trocknet in 8 min
- Wärme: Jacke bei über 32 Grad senkt Ausdauer-Erholung um 20 %
- Wechsel eines Teils in max. 150 ms ohne Bildstopp

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/037_Kleidung/
- USLOutfitComponent: Plätze, Mesh-Zusammenbau, Zustand
- SLCore: USLClothingDef (USLDefinition): Platz, Stoff, Wärme, Auffälligkeit 0 bis 1, Stil
- USLOutfitBuilder: verdeckte Hautflächen ausblenden
- Data Assets und Inhalte: DA_Clothing_* (180), SK_Clothing_*, M_Cloth, CA_Jacket (Cloth Asset)
- Empfängt SL.Event.Weather.Changed (FSLWeatherState) von Modul 023

5. ABLAUF
1. Definitionen mit Auffälligkeit und Wärme anlegen, Modul 066 nutzt diese Werte
2. Zusammenbau mit Leader Pose oder Mutable vergleichen, günstigere Lösung wählen
3. Verdeckte Haut per Maske ausblenden
4. Chaos Cloth für Jacke, Mantel und Rock einrichten
5. Nässe und Schmutz aus Modul 036 und Wetter übernehmen
6. Bewohner aus Modul 051 mit zufälligen, stimmigen Kombinationen kleiden
7. Regeln für unpassende Kombinationen schreiben, z. B. Mantel nicht über Rucksack
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[037] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Kleidungsstück als Skeletal Mesh auf das Figurenskelett importieren
2. Mesh öffnen > Rechtsklick auf Abschnitt > Create Clothing Data from Section
3. Clothing Paint aktivieren, Max Distance malen: Schulter 0, Saum 15 cm
4. Physics Asset zuweisen, Vorschau-Animation „Sprint“ starten
5. DA_Clothing anlegen, Platz, Wärme und Auffälligkeit eintragen

7. ASSETS UND QUELLEN
- Kleidung: eigene Entwürfe oder Fab, keine realen Marken und Logos
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,10 ms (Materialien)
- CPU: 0,20 ms (Physik)
- VRAM: in Modul 051 enthalten | RAM: max. 200 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.037.SwapTime: 100 Teile wechseln → je max. 150 ms, kein Frame über 20 ms
2. SL.Character.037.Clipping: 20 Outfits in 10 Animationen → Durchdringung in max. 1 % der Frames
3. SL.Character.037.ClothCost: 4 Figuren mit Mantel im Wind → max. 0,20 ms
4. SL.Character.037.WetTime: 60 s Regen → Nässe 100 %, Abweichung max. 5 %
5. SL.Character.037.CrowdVariety: 200 Passanten → max. 2 gleiche Outfits im Bild
6. SL.Character.037.SaveOutfit: speichern und laden → 9 von 9 Plätzen gleich

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Stoff explodiert nach Teleport: Simulation zurücksetzen (Teleport and Reset).
- Lange Mäntel im Auto: vereinfachte Sitzform verwenden.
- Handschuhe überdecken Fingerabdrücke in Modul 062: Merkmal am Teil setzen.

11. ABNAHME-CHECKLISTE
[ ] Alle 180 Teile an 2 Körperformen geprüft
[ ] Keine Marke ähnelt einer realen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 037

##### ANFANG MODUL 038
MODUL 038: RAGDOLL
Meilenstein M3 (Kernspiel) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Stürze, Stöße und Treffer den Körper physikalisch bewegen und danach natürlich weitermachen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 031 Laufen, 034 Motion Matching
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState

3. FUNKTIONEN MIT MESSWERTEN
- Übergang Animation zu Physik in max. 1 Frame, ohne Sprung über 2 cm
- Körpermasse 80 kg, 19 Körper, Gelenkgrenzen nach Anatomie
- Teilweise Physik: Treffer an der Schulter bewegt nur Arm und Oberkörper für 0,4 s
- Aufstehen nach 0,8 bis 2,5 s, 6 Varianten nach Lage
- Sturz ab 3 m löst Ragdoll aus, Schaden 10 % je Meter ab 4 m
- Aufprall durch Auto ab 15 km/h, Flugweite bei 50 km/h 11 m, Abweichung max. 15 %
- Max. 12 aktive Körper, max. 0,30 ms Physik

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/038_Ragdoll/
- USLRagdollComponent: Start, Teilweise, Aufstehen
- USLPhysicalReaction: Impuls auf Knochen verteilen
- USLGetUpSelector: Animation nach Lage wählen
- Data Assets und Inhalte: PA_Human (Physics Asset), DA_RagdollProfiles, AM_GetUp_* (6), PSD_GetUp
- Empfängt SL.Event.Damage.Applied (FSLHitInfo) von Modul 075

5. ABLAUF
1. Physics Asset mit 19 Körpern und Grenzen aufbauen
2. Profile anlegen: Schlaff, Schutzreflex, Betrunken
3. Physical Animation Component für teilweise Reaktionen einbinden
4. Schutzreflex: Arme zum Boden, wenn der Aufprall in 0,5 s bevorsteht
5. Pose beim Liegenbleiben sichern und passendes Aufstehen suchen
6. Kapsel dem Becken folgen lassen, damit Kamera und Logik stimmen
7. Ferne Körper nach 5 s einfrieren
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[038] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. SK_Human > Rechtsklick > Create > Physics Asset, Mindestgröße 5 cm
2. Körper prüfen, Finger zu einer Hand zusammenfassen (Merge Bodies)
3. Gelenke wählen, Swing und Twist nach Tabelle im Prompt-Ergebnis setzen
4. Simulate Selected starten und Zittern suchen
5. L_Test_038: Treppe, Hang und Autoaufprall aufbauen

7. ASSETS UND QUELLEN
- Aufsteh-Animationen: eigene Aufnahmen oder Fab, 6 Clips
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,30 ms (Physik)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.038.BlendJump: 200 Übergänge → max. 2 cm Sprung je Knochen
2. SL.Character.038.CarThrow: 10 Aufpralle mit 50 km/h → 11 m, Abweichung max. 15 %
3. SL.Character.038.GetUpTime: 100 Stürze → 0,8 bis 2,5 s, 0 Hänger
4. SL.Character.038.PartialHit: Impuls an Schulter → Füße bleiben am Boden, Ende nach 0,4 s
5. SL.Character.038.Cost12: 12 Körper die Treppe hinab → max. 0,30 ms
6. SL.Character.038.NoTunnel: 100 Stürze mit 20 m/s → 0 Körper unter dem Boden

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zittern im Liegen: Dämpfung erhöhen und nach 2 s schlafen legen.
- Aufstehen in der Wand: Platz für Kapsel vorher prüfen, sonst kriechen.
- Figur im fahrenden Auto: Ragdoll erst nach dem Hinausfallen starten.

11. ABNAHME-CHECKLISTE
[ ] 50 Stürze angesehen, keiner wirkt wie eine Puppe
[ ] Spieler hat nach max. 2,5 s wieder Kontrolle
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 038

##### ANFANG MODUL 039
MODUL 039: FITNESS UND FÄHIGKEITEN
Meilenstein M3 (Kernspiel) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Ausdauer, Kraft und die vier Spezialfähigkeiten mit dem Gameplay Ability System, das durch Nutzung wächst.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 002 Architektur, 004 Speichern, 006 Datenmodell, 031 Laufen
- Nutzt: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText

3. FUNKTIONEN MIT MESSWERTEN
- 6 Werte: Gesundheit 100, Ausdauer 100, Kraft, Fahren, Schleichen, Technik je Stufe 1 bis 10
- Sprint kostet 5 Ausdauer je s, Erholung 8 je s nach 1,5 s Pause
- Kraft Stufe 10: +30 % Nahkampfschaden, +25 % Kletterausdauer
- Fähigkeiten der 4 Figuren mit Dauer und Abklingzeit nach Master 1.2
- Zeitlupe wirkt auf Welt 40 %, auf Eingabe 100 %, Übergang 0,2 s
- Wachstum: Stufe 5 nach ca. 6 h normalem Spiel, Stufe 10 nach 25 h
- Max. 0,30 ms Gameplay bei 1 Spieler und 30 Gegnern

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/039_Fitness-und-Faehigkeiten/
- USLAbilitySystemComponent (UAbilitySystemComponent)
- USLVitalSet, USLSkillSet (UAttributeSet)
- SLCore: USLAbility (UGameplayAbility) als gemeinsame Basis
- GA_FocusDrive, GA_TraceSense, GA_DeviceControl, GA_Fortitude
- USLSkillProgression: Erfahrung aus Nutzung
- Data Assets und Inhalte: DA_AbilitySet_Mara, _Ilyas, _Noor, _Teo, GE_SprintCost, GE_Regen, GE_Cooldown_*, CT_Skills
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Component und 2 Attribut-Sätze schreiben, Grenzen in PreAttributeChange prüfen
2. Effekte für Kosten, Erholung und Abklingzeit anlegen
3. 4 Fähigkeiten mit Bedingung, Start, Ende und Abbruch schreiben
4. Zeitlupe über Global Time Dilation, Ausgleich für Spielerfahrzeug und Ton
5. Erfahrung aus Handlungen sammeln, Wachstum nach Kurve CT_Skills
6. Bewegungstempo und Schaden aus Attributen ableiten
7. Zustand je Figur speichern
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[039] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > Blueprint Class > GameplayEffect: GE_SprintCost, Duration Infinite, Period 0,1
2. Modifier hinzufügen: Stamina, Add, -0,5
3. Rechtsklick > Miscellaneous > Curve Table: CT_Skills aus CSV importieren
4. DA_AbilitySet_Mara: GA_FocusDrive eintragen, Eingabe-Tag SL.Input.Special wählen
5. PIE: showdebug abilitysystem ausführen

7. ASSETS UND QUELLEN
- Symbole für Fähigkeiten: eigene Zeichnungen
- Klang der Zeitlupe: eigene Erstellung
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,30 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.039.SprintDrain: 20 s Sprint → Ausdauer 0, Abweichung max. 2 %
2. SL.Character.039.Cooldowns: 4 Fähigkeiten auslösen → Dauer und Abklingzeit wie Master, Fehler max. 0,1 s
3. SL.Character.039.TimeScale: Zeitlupe → Welt 40 %, Kamera und Eingabe 100 %
4. SL.Character.039.SkillCurve: 6 h Nutzung simulieren → Stufe 5, Abweichung max. 0,5 Stufen
5. SL.Character.039.ClampValues: Gesundheit um 500 heilen → Wert bleibt 100
6. SL.Character.039.AbilityCancel: Tod während der Fähigkeit → alle Effekte entfernt

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zeitlupe beeinflusst Physik-Substeps: Fahrwerte in Zeitlupe gegen Modul 041 prüfen.
- Effekte doppelt nach dem Laden: vor dem Anwenden alle Dauer-Effekte entfernen.
- Attribute direkt setzen umgeht Regeln. Nur über Effekte ändern.

11. ABNAHME-CHECKLISTE
[ ] Jede Fähigkeit ändert eine Spielsituation spürbar
[ ] Werte bleiben nach Laden und Figurwechsel gleich
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 039

##### ANFANG MODUL 048
MODUL 048: SCHADEN
Meilenstein M3 (Kernspiel) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Verforme Karosserien nach Ort und Stärke des Aufpralls und lass Bauteile nachvollziehbar ausfallen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 041 Fahrphysik, 042 Autos
- Stellt bereit: ISLDamageable mit ApplyHit(const FSLHitInfo&)
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState

3. FUNKTIONEN MIT MESSWERTEN
- Verformung max. 45 cm, Ort auf 10 cm genau, sichtbar nach max. 2 Frames
- 14 Bauteile mit eigenem Zustand: Motor, Kühler, Tank, 4 Räder, Lenkung, Bremse, 2 Lichter, Scheiben, Türen, Getriebe
- Aufprall 30 km/h: Blechschaden 15 %, 60 km/h: 55 %, 100 km/h: Totalschaden
- Motorleistung sinkt linear bis 40 % bei Motorzustand 20 %
- Defekter Kühler: Überhitzung nach 90 s, Motor aus nach 180 s
- Platter Reifen: Reibwert -45 %, Zug zur Seite, Felge funkt ab 30 km/h
- Max. 6 verformte Autos zugleich, max. 0,30 ms Physik

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/048_Schaden/
- USLVehicleDamageComponent, implementiert ISLDamageable
- USLDeformationSolver: verschiebt Gitterpunkte in einem 12x6x5-Käfig
- FSLVehiclePart: Zustand 0 bis 1, Wirkung, Abfallgrenze
- Data Assets und Inhalte: DA_DamageProfile_Small, _Sedan, _Truck, M_Damage (Kratzer, Risse), NS_RadiatorSteam
- Empfängt SL.Event.Vehicle.Impact (FSLHitInfo) von Modul 041

5. ABLAUF
1. Aufprall aus Vehicle.Impact in Energie umrechnen: 0,5 x Masse x Tempo²
2. Verformungskäfig im Material auswerten (World Position Offset), Kollision bleibt einfach
3. Energie auf nahe Bauteile verteilen, Schwellen aus dem Profil
4. Wirkung auf ISLVehicleSim übertragen: Leistung, Lenkung, Bremse, Reibwert
5. Teile lösen: Stoßstange, Tür, Haube, Spiegel, max. 8 lose Teile je Auto
6. Glas in 4 Stufen: heil, Riss, gesprungen, weg
7. Reparatur auf 0 mit Zeit und Preis für Modul 079 vorbereiten
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[048] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Fahrzeug-Mesh öffnen, Bauteile als eigene Mesh-Abschnitte prüfen
2. DA_DamageProfile_Sedan anlegen, Steifigkeit je Zone eintragen: Front 0,8, Tür 0,5, Heck 0,7
3. M_CarPaint: Funktion MF_Deform einbinden, World Position Offset verbinden
4. L_Test_048: Rampe und Betonwand aufbauen, sl.Vehicle.Crash 60 ausführen

7. ASSETS UND QUELLEN
- Kratzer- und Rissmasken: eigene Texturen
- Bruchgeräusche: eigene Aufnahme oder Fab
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: 0,30 ms (Physik)
- VRAM: in Modul 042 enthalten | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.048.DamageBySpeed: Wand mit 30, 60 und 100 km/h → 15, 55 und 100 %, Abweichung max. 5 Punkte
2. SL.Vehicle.048.HitLocation: 50 Punkte treffen → größte Beule max. 10 cm entfernt
3. SL.Vehicle.048.RadiatorFail: Kühler auf 0 setzen → heiß nach 90 s, aus nach 180 s
4. SL.Vehicle.048.FlatTire: Reifen zerstören, 80 km/h bremsen → Weg länger und Zug zur Seite messbar
5. SL.Vehicle.048.PowerLoss: Motorzustand 20 % → Leistung 40 %, 0-100 entsprechend länger
6. SL.Vehicle.048.Cost6: 6 Autos zugleich crashen → max. 0,30 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Verformung drückt Räder ein: Radkasten ab 60 % Schaden sperren statt durchdringen.
- Kleine Rempler summieren sich: unter 5 km/h kein Schaden.
- Kein Auto explodiert durch Blechschaden. Brand nur bei Tankschaden und Funken, Chance 15 %.

11. ABNAHME-CHECKLISTE
[ ] 10 Unfälle im Zeitlupenvergleich wirken stimmig
[ ] Zustand bleibt nach dem Speichern erhalten
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 048

##### ANFANG MODUL 053
MODUL 053: GEDÄCHTNIS
Meilenstein M3 (Kernspiel) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Gib Bewohnern ein Gedächtnis, das Taten des Spielers 7 Spieltage behält, bewertet und weitererzählt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 005 Ereignisse, 051 Massensimulation
- Stellt bereit: ISLNpcMemory mit Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*

3. FUNKTIONEN MIT MESSWERTEN
- Erinnerung hält 7 Spieltage (336 min), schwere Taten (Stufe 5) dauerhaft
- Bis zu 12 Einträge je Person, 60.000 Einträge gesamt, max. 150 MB
- Abruf max. 5 µs je Person
- Gefühl von -1 bis 1, sinkt täglich um 12 % Richtung 0
- Weitererzählen: Freunde erfahren mit 35 % Chance je Spieltag davon, Wirkung halbiert
- Wiedererkennen: 90 % bei gleicher Kleidung, 35 % bei Maske oder neuem Outfit
- Kosten max. 0,10 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/053_Gedaechtnis/
- USLNpcMemorySubsystem (UWorldSubsystem), implementiert ISLNpcMemory und ISLSaveable
- FSLMemoryStore: kompakte Liste je FGuid
- USLRumorProcessor: Verbreitung im Hintergrund
- Data Assets und Inhalte: DA_MemoryRules: Tag, Startgefühl, Dauer, Erzählwert (32 Zeilen)
- Empfängt SL.Event.Crime.Witnessed (FSLCrimeEvent) von Modul 061

5. ABLAUF
1. Speicher als sortierte Liste mit max. 20 Byte je Eintrag schreiben
2. Remember und Recall nach Master-Schnittstelle umsetzen
3. Crime.Witnessed in Erinnerung mit Gefühl nach Schwere umrechnen
4. Gute Taten aufnehmen: Hilfe, Trinkgeld, Rettung
5. Verfall 1-mal je Spielstunde in Häppchen von 2.000 Einträgen rechnen
6. Verbreitung über Nähe am Wohnort, später über Modul 054
7. Reaktion: Begrüßung, Preisaufschlag, Notruf, Flucht als Tags ausgeben
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[053] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_MemoryRules anlegen, je Zeile Tag und Werte eintragen
2. Beispiel: SL.Crime.Assault, Startgefühl -0,8, Dauer 7, Erzählwert 0,9
3. PIE: Person ansehen, sl.Npc.Memory zeigt ihre Einträge
4. sl.Time.SkipDays 3 ausführen und Verfall beobachten

7. ASSETS UND QUELLEN
- Keine Assets nötig.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 150 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.053.SevenDays: Tat Stufe 3, 7 Spieltage warten → Eintrag weg, nach 6,9 Tagen noch da
2. SL.AI.053.DecayRate: Gefühl -0,8 nach 3 Tagen → -0,55, Abweichung max. 0,02
3. SL.AI.053.Recognize: 1.000 Begegnungen mit und ohne Maske → 35 und 90 %, Abweichung max. 3 Punkte
4. SL.AI.053.RumorSpread: 100 Freunde, 1 Spieltag → 35 wissen es, Abweichung max. 8
5. SL.AI.053.RecallSpeed: 60.000 Einträge, 10.000 Abrufe → je max. 5 µs
6. SL.AI.053.SaveLoad: speichern und laden → alle Einträge gleich, Block max. 3 MB

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Ein volles Gedächtnis verliert zuerst den Eintrag mit dem schwächsten Gefühl.
- Vier Spielfiguren getrennt merken: Täter gehört zum Schlüssel.
- Verstorbene Bewohner: Einträge löschen, Angehörige behalten sie.

11. ABNAHME-CHECKLISTE
[ ] Verkäufer erkennt einen Dieb am nächsten Spieltag
[ ] Versteckte Hilfe wird nach 1 Tag belohnt
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 053

##### ANFANG MODUL 059
MODUL 059: GRUPPEN
Meilenstein M3 (Kernspiel) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Bewohner und Gegner als Gruppen handeln, mit Rollen, Absprachen und Revieren.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 053 Gedächtnis, 057 Reaktionen
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*

3. FUNKTIONEN MIT MESSWERTEN
- Gruppen von 2 bis 12 Personen, max. 20 aktive Gruppen
- 5 Rollen: Anführer, Stellvertreter, Wächter, Läufer, Helfer
- Information erreicht alle Mitglieder in 30 m in max. 1,5 s
- Moral 0 bis 100: Rückzug unter 25, Anführer verloren -30
- 9 Reviere in Port Halden, Einfluss 0 bis 100 %, Änderung max. 5 Punkte je Spieltag
- Formation: Abstand 2 m, Abweichung max. 0,5 m beim Gehen
- Kosten max. 0,10 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/059_Gruppen/
- USLGroupSubsystem (UWorldSubsystem), USLGroup (UObject)
- USLGroupMemberComponent: Rolle, Befehle, Moralbeitrag
- USLTerritoryMap: Einfluss je 50-m-Zelle
- USLGroupDef (USLDefinition): Größe, Rollen, Stil, Haltung zum Spieler
- Data Assets und Inhalte: DA_Group_* (12, eigene Namen), DA_Territory_PortHalden, ST_GroupOrders
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Gruppe mit gemeinsamer Wissenstafel schreiben: Ziele, Bedrohung, Treffpunkt
2. Rollen verteilen, Nachrücken bei Ausfall in max. 3 s
3. Moral aus Verlusten, Überzahl und Anführer berechnen
4. Befehle: Folgen, Halten, Umstellen, Rückzug, Hilfe rufen
5. Revier-Einfluss aus Anwesenheit und Missionsergebnissen berechnen
6. Haltung zum Spieler aus Gedächtnis aller Mitglieder mitteln
7. Befehle als Gameplay Tags SL.Group.Order.* über IGameplayTagAssetInterface am Mitglied bereitstellen, Modul 074 liest sie
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[059] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_Group_Hafenwacht anlegen: Größe 6, Rollen und Haltung eintragen
2. BP_GroupSpawner in die Karte ziehen, Definition und Revier wählen
3. PIE: sl.Group.Debug 1 zeigt Rollen, Moral und Verbindungen
4. sl.Territory.Show 1 färbt die Karte nach Einfluss

7. ASSETS UND QUELLEN
- Kleidung je Gruppe: Kombinationen aus Modul 037
- Gruppennamen und Zeichen: eigene Erstellung ohne reale Vorbilder
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 30 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.059.InfoSpread: 1 Mitglied entdeckt den Spieler → alle in 30 m wissen es in max. 1,5 s
2. SL.AI.059.LeaderLoss: Anführer ausschalten → Moral -30, Nachfolger in max. 3 s
3. SL.AI.059.RetreatLimit: Moral auf 24 setzen → Rückzug, bei 26 kein Rückzug
4. SL.AI.059.Formation: 6 Personen 200 m gehen → Abstand 2 m, Abweichung max. 0,5 m
5. SL.AI.059.TerritoryCap: 10 Siege an 1 Tag → Einfluss max. 5 Punkte verändert
6. SL.AI.059.Cost: 20 Gruppen mit je 10 Personen → max. 0,10 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Gruppe über mehrere Zellen: Daten bleiben im Subsystem, nicht am Actor.
- Endlos-Hilferufe: max. 1 Ruf je Gruppe in 60 s.
- Gruppen nie über Herkunft, Religion oder Hautfarbe definieren, nur über Interessen und Reviere.

11. ABNAHME-CHECKLISTE
[ ] 3 Gruppen verhalten sich erkennbar verschieden
[ ] Rückzug und Hilferuf in 10 Begegnungen beobachtet
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 059

##### ANFANG MODUL 060
MODUL 060: NOTDIENSTE
Meilenstein M3 (Kernspiel) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Rettung, Feuerwehr und Polizei auf Notrufe mit echten Wegen, Zeiten und Aufgaben reagieren.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 055 Verkehr, 057 Reaktionen
- Stellt bereit: ISLDispatch mit RequestUnit(FGameplayTag UnitType, FVector, int32 Priority) FGuid
- Nutzt: ISLRoadGraph (Modul 011): GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*

3. FUNKTIONEN MIT MESSWERTEN
- Ankunft: Innenstadt 60 bis 120 s, Kleinstadt 180 s, Wildnis 300 s
- 3 Dienste, 6 Einheiten je Metropole und Dienst, Wachen als echte Orte
- Blaulicht: Verkehr bildet in 40 m Entfernung eine Gasse, 90 % der Autos in 4 s
- Rettung stabilisiert Verletzte in 20 s, Transport in 40 s
- Feuerwehr löscht ein Auto in 25 s
- Priorität 1 bis 5, höhere Priorität zieht nahe Einheiten ab
- Kosten max. 0,05 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/060_Notdienste/
- USLDispatchSubsystem (UWorldSubsystem), implementiert ISLDispatch
- FSLDispatchTicket: Ort, Dienst, Priorität, Status
- USLEmergencyVehicleComponent: Besatzung und Blaulicht, im Blueprint an das Fahrzeug gehängt, USLSirenComponent
- StateTree-Aufgaben: FSLTask_DriveToScene, FSLTask_Treat, FSLTask_Extinguish
- Data Assets und Inhalte: ST_Medic, ST_Firefighter, DA_Station_* (18), DA_EmergencyUnit_* (3), MS_Siren
- Empfängt SL.Event.Vehicle.Impact (FSLHitInfo) von Modul 041

5. ABLAUF
1. Leitstelle mit Warteschlange und Vergabe nach Fahrzeit schreiben
2. Einheiten von der Wache starten, außer Sicht auf vereinfachte Fahrt umstellen
3. Sondersignal: Rot langsam überfahren mit 25 km/h, Gasse anfordern
4. Rettungsablauf: Ankunft, Aussteigen, Behandeln, Tragen, Abfahrt
5. Feuerwehr mit Löschstrahl und Absperrung im Radius von 15 m
6. Unfälle über Vehicle.Impact ab 40 km/h automatisch melden
7. Rückkehr zur Wache und Freigabe nach Einsatzende
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[060] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_Station_Medic auf ein Gebäude setzen, Ausfahrt mit Pfeil markieren
2. DA_EmergencyUnit_Ambulance anlegen: Fahrzeug, 2 Personen, StateTree
3. PIE: sl.Dispatch.Request Medic 1 an der eigenen Position auslösen
4. sl.Dispatch.Debug 1 zeigt Tickets und Fahrzeiten

7. ASSETS UND QUELLEN
- Fahrzeuge: eigene Entwürfe, eigene Wappen und Farben
- Sirenen: eigene Synthese in MetaSounds, kein Mitschnitt realer Dienste nötig
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: 0,05 ms (KI)
- VRAM: in Modul 042 enthalten | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.060.ArrivalCity: 100 Notrufe in der Innenstadt → 60 bis 120 s in 90 % der Fälle
2. SL.AI.060.LaneGive: Einsatzfahrt durch Stau → 90 % weichen in 4 s aus
3. SL.AI.060.PriorityShift: Priorität 1 während Einsatz Priorität 4 → nächste Einheit wechselt
4. SL.AI.060.AllBusy: 7 Notrufe bei 6 Einheiten → 7. wartet und wird danach bedient
5. SL.AI.060.TreatTime: Verletzten behandeln → 20 s, Abweichung max. 2 s
6. SL.AI.060.Blocked: Straße versperren → neue Route in max. 5 s

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Einheit steckt fest: nach 30 s ohne Fortschritt außer Sicht versetzen.
- Fehlalarme durch Spieler: ab 3 je Spieltag kommt eine Verwarnung.
- Einsatzort im Gebäude: Fahrzeug hält am nächsten Eingang.

11. ABNAHME-CHECKLISTE
[ ] Unfall, Brand und Verletzter laufen ohne Eingriff ab
[ ] Einheiten kehren zur Wache zurück
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 060

##### ANFANG MODUL 061
MODUL 061: ZEUGEN
Meilenstein M3 (Kernspiel) | Bereich SLLaw | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Entscheide nachvollziehbar, wer eine Tat sieht oder hört, was er erkennt und ob er sie meldet.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 053 Gedächtnis, 057 Reaktionen
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- Sicht: 120 Grad, 60 m bei Tag, 25 m bei Nacht unter Laternen, 8 m im Dunkeln
- Regen und Nebel kürzen die Sicht um 30 und 70 %
- Hören nach Lautstärke: Schlag 10 m, Glas 35 m, Schuss 150 m
- Erkennungsgrad 0 bis 100 % aus Entfernung, Licht, Dauer und Verkleidung
- Meldung: Anruf dauert 6 s, unterbrechbar, 70 % melden schwere Taten
- Täterbeschreibung mit 3 Merkmalen (Kleidung, Auto, Richtung), je mit Sicherheit 0 bis 100 %
- Auswertung je Tat max. 0,1 ms, gesamt max. 0,10 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLLaw/Public und Private | Inhalte: Content/SL/Law/061_Zeugen/
- USLWitnessSubsystem (UWorldSubsystem)
- USLPerceptionMath: Sichtkegel, Licht, Verdeckung (reine Funktionen)
- FSLWitnessReport: Zeuge, Erkennungsgrad, Merkmale, Zeitpunkt
- FSLTask_CallPolice (StateTree)
- Data Assets und Inhalte: DA_WitnessRules, DA_CrimeTypes: 24 Taten mit Schwere 1 bis 5 und Lautstärke
- Sendet SL.Event.Crime.Witnessed (FSLCrimeEvent) für Modul 053, 063
- Empfängt SL.Event.Vehicle.Impact (FSLHitInfo) von Modul 041
- Empfängt SL.Event.Crime.Committed (FSLCrimeEvent) von Modul 050, 069, 070, 079

5. ABLAUF
1. Tat aus Crime.Committed übernehmen und Personen im Umkreis holen
2. Sichtprüfung mit max. 12 Strahlen je Tat, nächste Personen zuerst
3. Erkennungsgrad mit Verkleidung aus Kleidung und Gesicht berechnen
4. Meldeentscheidung aus Charakter, Beziehung und Angst ableiten
5. Anruf als sichtbare Handlung, Spieler kann einschüchtern oder ablenken
6. Bei Erfolg Crime.Witnessed senden, mit Beschreibung statt Allwissen
7. Kameras als Zeugen: Reichweite 25 m, Aufnahme nach 2 min ausgewertet
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[061] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_CrimeTypes öffnen, 24 Zeilen mit Tag, Schwere und Lautstärke füllen
2. BP_SecurityCamera an Hauswand setzen, Sichtkegel im Editor ausrichten
3. PIE: sl.Witness.Debug 1 zeichnet Sichtkegel und Erkennungsgrad
4. sl.Crime.Test Theft löst eine Testtat aus

7. ASSETS UND QUELLEN
- Kameramodell: eigene Erstellung
- Telefon-Animation: 2 Clips, eigene Aufnahme oder Fab
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Law.061.ViewRangeDay: Tat in 55 und 65 m bei Tag → gesehen und nicht gesehen
2. SL.Law.061.NightDark: Tat in 10 m im Dunkeln → nicht gesehen
3. SL.Law.061.ReportShare: 1.000 schwere Taten mit je 1 Zeugen → 70 % Meldungen, Abweichung max. 3 Punkte
4. SL.Law.061.InterruptCall: Anruf nach 4 s stören → kein Crime.Witnessed
5. SL.Law.061.NoWitness: Tat ohne Zeugen → keine Fahndung
6. SL.Law.061.CostPerCrime: 200 Personen auf dem Platz → max. 0,1 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zeuge sieht durch Glas, aber nicht durch Rauch: eigenen Trace-Kanal nutzen.
- Opfer ist immer Zeuge, solange es bei Bewusstsein ist.
- Eine Tat mit vielen Zeugen darf Schwere nicht vervielfachen: Berichte zusammenfassen.

11. ABNAHME-CHECKLISTE
[ ] Spieler versteht in 10 von 10 Fällen, warum er gemeldet wurde
[ ] Kameraaufnahme lässt sich löschen, bevor sie ausgewertet ist
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 061

##### ANFANG MODUL 062
MODUL 062: SPUREN
Meilenstein M3 (Kernspiel) | Bereich SLLaw | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Erzeuge Spuren am Tatort, die bleiben, vergehen, gesammelt werden und Ermittlungen lenken.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 006 Datenmodell, 061 Zeugen
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- 9 Spurarten: Blut, Fußabdruck, Fingerabdruck, Reifen, Hülse, Faser, Glas, Kamera, Handyort
- Max. 600 Spuren, davon 150 sichtbar, je Zelle max. 40
- Haltbarkeit: Fußabdruck im Sand 20 min, im Regen 2 min, Blut 48 min, Hülse 7 Spieltage
- Beweiswert je Spur 1 bis 40 Punkte, ab 100 Punkten Name des Täters bekannt
- Ermittler sammeln 1 Spur in 8 s, Ankunft 3 min nach der Meldung
- Spieler kann Spuren entfernen: 3 bis 10 s je nach Art
- Kosten max. 0,10 ms Gameplay

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLLaw/Public und Private | Inhalte: Content/SL/Law/062_Spuren/
- USLEvidenceSubsystem (UWorldSubsystem), implementiert ISLSaveable
- FSLEvidence: Art, Ort, Zeit, Verursacher, Wert, Zustand
- ASLEvidenceMarker, USLEvidenceDecalPool
- USLCaseFile: Akte je Spielfigur mit Punkten
- Data Assets und Inhalte: DA_EvidenceTypes (9), DEC_Blood_*, DEC_Footprint_*, DEC_TireTrack_*
- Empfängt SL.Event.Crime.Committed (FSLCrimeEvent) von Modul 050, 069, 070, 079

5. ABLAUF
1. Spuren aus Taten, Treffern, Schritten und Schlupf erzeugen
2. Verfall nach Oberfläche, Regen und Zeit rechnen, 100 Spuren je Frame
3. Decal-Vorrat mit 150 Plätzen, älteste und fernste zuerst entfernen
4. Akte führen: Punkte je Täter, Verbindung zu Kleidung und Auto
5. Spurensinn von Ilyas anbinden: Umriss bis 25 m für 10 s
6. Säubern als Interaktion mit Fortschritt bauen
7. Handschuhe und Masken verhindern Finger- und Faserspuren
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[062] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Decal-Materialien aus M_Decal ableiten, Domain „Deferred Decal“, Substrate prüfen
2. DA_EvidenceTypes füllen: Art, Haltbarkeit, Beweiswert, Säuberzeit
3. PIE: sl.Evidence.Spawn Blood am Fadenkreuz, sl.Evidence.List öffnet die Akte
4. Regen einschalten und Verfall im Sand beobachten

7. ASSETS UND QUELLEN
- Decals: eigene Texturen, 512 px, keine realen Tatortbilder
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 025 enthalten
- CPU: 0,10 ms (Gameplay)
- VRAM: in Modul 025 enthalten | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Law.062.SandDecay: Fußabdruck im Sand trocken und bei Regen → weg nach 20 und 2 min, Abweichung max. 5 %
2. SL.Law.062.CaseThreshold: Spuren mit 99 und 101 Punkten → Name unbekannt und bekannt
3. SL.Law.062.DecalLimit: 1.000 Spuren erzeugen → max. 150 sichtbar, max. 600 gespeichert
4. SL.Law.062.Gloves: Tat mit Handschuhen → 0 Fingerabdrücke
5. SL.Law.062.CleanUp: Blut säubern → Dauer laut Tabelle, Punkte sinken
6. SL.Law.062.PersistCells: Ort verlassen, 5 min später zurück → Spuren mit korrektem Restwert

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Spuren auf bewegten Autos: an Bauteil hängen, nicht an die Welt.
- Eigene Fußspuren überall: nur im Umkreis von 40 m um Taten speichern.
- Verfall im entladenen Gebiet: beim Laden nachrechnen.

11. ABNAHME-CHECKLISTE
[ ] Ermittler folgen einer Spur vom Tatort zum Auto
[ ] Gründliches Säubern verhindert Fahndung nachweisbar
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 062

##### ANFANG MODUL 063
MODUL 063: FAHNDUNGSSTUFEN
Meilenstein M3 (Kernspiel) | Bereich SLLaw | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Steuere Fahndung in Stufen von 0 bis 5, die aus Beweisen entsteht und durch kluges Verhalten sinkt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 061 Zeugen
- Stellt bereit: ISLWanted mit GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- 6 Stufen (0 bis 5) aus Hitze 0 bis 100: Grenzen 5, 20, 40, 65, 85
- Schwere 1 bis 5 bringt 6, 12, 25, 45 und 70 Hitze
- Sinken ohne Sichtkontakt: 1 Hitze je 2 s nach 20 s Wartezeit
- Suchgebiet: Radius 80 m plus 12 m je s Flucht, max. 1.200 m
- Fahndung gilt je Spielfigur, Merkmal Auto verfällt in 6 min, Kleidung in 4 min
- Anzeige als Text und Suchgebiet, keine Sterne, Änderung in max. 0,2 s
- Kosten max. 0,05 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLLaw/Public und Private | Inhalte: Content/SL/Law/063_Fahndungsstufen/
- USLWantedSubsystem (UWorldSubsystem), implementiert ISLWanted und ISLSaveable
- FSLSuspectProfile: Merkmale, Sicherheit, letzter Ort, Zeit
- USLSearchArea: Fläche und Wahrscheinlichkeit je 50-m-Zelle
- Data Assets und Inhalte: DA_WantedRules: Grenzen, Hitze je Schwere, Verfall, Einheiten je Stufe
- Sendet SL.Event.Wanted.LevelChanged (int32 Level) für Modul 064, 065, 067, 095, 097
- Empfängt SL.Event.Crime.Witnessed (FSLCrimeEvent) von Modul 061

5. ABLAUF
1. Hitze-Konto je Figur mit Grenzen und 3 Punkten Hysterese schreiben
2. Meldungen aus Crime.Witnessed mit Erkennungsgrad gewichten
3. Täterprofil führen: Auto wechseln senkt Sicherheit um 40 %, Kleidung um 35 %
4. Suchgebiet als Wahrscheinlichkeitskarte über Straßen ausbreiten
5. Sichtkontakt der Polizei meldet neuen Ort und stoppt den Verfall
6. Stufenwechsel senden, Regeln für Einheiten je Stufe bereitstellen
7. Dauerakte: ab 100 Beweispunkten Grundstufe 1 für 3 Spieltage
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[063] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_WantedRules anlegen und Tabelle aus Abschnitt 3 eintragen
2. PIE: sl.Wanted.Set 3 und sl.Wanted.Debug 1 zeigen Hitze und Suchgebiet
3. Auto wechseln und Profilwerte in der Debug-Anzeige prüfen
4. L_Test_063: 3 Polizisten und 1 Fluchtweg von 2 km aufbauen

7. ASSETS UND QUELLEN
- Keine Fremd-Assets, Texte der Fahndungsmeldung selbst schreiben
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 10 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Law.063.HeatToLevel: Hitze 0 bis 100 durchfahren → Wechsel genau bei 5, 20, 40, 65, 85
2. SL.Law.063.DecayTime: Hitze 40 ohne Kontakt → Stufe 0 nach 96 s (20 s Wartezeit, Sinken bis 2 wegen Hysterese), Abweichung max. 5 %
3. SL.Law.063.CarSwap: Auto außer Sicht wechseln → Sicherheit -40 %
4. SL.Law.063.ContactStops: Sichtkontakt alle 15 s → Hitze sinkt nicht
5. SL.Law.063.PerCharacter: Mara gesucht, Wechsel zu Teo → Teo hat Stufe 0
6. SL.Law.063.SaveLoad: mit Stufe 3 speichern und laden → Stufe, Gebiet und Profil gleich

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Stufe flackert an der Grenze: Hysterese von 3 Punkten beachten.
- Tat gegen Polizisten: Schwere mindestens 4.
- Verlassen der Region: Suchgebiet endet nicht an der Stadtgrenze.

11. ABNAHME-CHECKLISTE
[ ] Flucht durch Verstecken, Umziehen und Autowechsel je 5-mal gelungen
[ ] Kein Polizist kennt den Ort ohne Sichtkontakt oder Meldung
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 063

##### ANFANG MODUL 064
MODUL 064: VERFOLGUNG
Meilenstein M3 (Kernspiel) | Bereich SLLaw | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Verfolgungen, in denen die Polizei fair fährt, sich abspricht und verloren gehen kann.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 055 Verkehr, 063 Fahndungsstufen
- Nutzt: ISLWanted (Modul 063): GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLRoadGraph (Modul 011): GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLDispatch (Modul 060): RequestUnit(FGameplayTag UnitType, FVector, int32 Priority) FGuid

3. FUNKTIONEN MIT MESSWERTEN
- Einheiten je Stufe: 1, 2, 4, 7 und 10 Autos, ab Stufe 4 ein Hubschrauber
- Streifenwagen nutzt dieselbe Fahrphysik, 0-100 km/h in 6,8 s, kein Tempobonus
- Funk: Sichtung erreicht andere Einheiten in 2 s, Ort auf 15 m genau
- Kontakt verloren nach 6 s ohne Sicht, Suche in 5 Zonen
- 5 Manöver: Folgen, Überholen, Abdrängen ab Stufe 3, Einkesseln ab 4 Autos, Abkürzen
- Unfallquote der Polizei: max. 1 je 5 min bei Stufe 3
- Kosten max. 0,15 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLLaw/Public und Private | Inhalte: Content/SL/Law/064_Verfolgung/
- USLPursuitSubsystem: Rollen, Funk, Zonen
- USLPursuitDriver: Lenken, Bremsen, Manöver über ISLVehicleSim
- USLRadioChatter: Meldungen als Textzeilen für Modul 095
- ESLPursuitRole: Lead, Support, Cutoff, Search, Air
- Data Assets und Inhalte: ST_Pursuit, DA_PursuitTactics, DA_PoliceUnit_* (5)
- Empfängt SL.Event.Wanted.LevelChanged (int32 Level) von Modul 063

5. ABLAUF
1. Rollen je nach Ort und Zahl der Einheiten verteilen, alle 2 s prüfen
2. Fahrer mit Vorausblick von 1,5 s und Kurventempo aus Reibwert schreiben
3. Abkürzung über Wegsuche: Ziel ist der vorhergesagte Ort in 8 s
4. Abdrängen nur bei freiem Umfeld: 0 Fußgänger in 15 m
5. Suche: Suchgebiet aus Modul 063 in Zonen teilen und abfahren
6. Hubschrauber vorläufig als Lichtkegel mit einfacher Bewegung, Modul 047 ersetzt ihn
7. Abbruch: Stufe 0 oder 60 s ohne Hinweis
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[064] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_PoliceUnit_Patrol anlegen: Fahrzeug, 2 Personen, Stufe 1
2. ST_Pursuit: Zustände Respond, Chase, Lost, Search, Return anlegen
3. L_Test_064: Rundkurs 4 km, automatische Flucht mit Aufnahme aus Modul 007
4. PIE: sl.Pursuit.Debug 1 zeigt Rollen, Funk und Zonen

7. ASSETS UND QUELLEN
- Streifenwagen, Uniform, Wappen: eigene Entwürfe
- Funkgeräusch: eigene Synthese
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,15 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 30 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Law.064.UnitCount: Stufe 1 bis 5 setzen → 1, 2, 4, 7 und 10 Autos
2. SL.Law.064.NoCheat: Polizei auf dem Messstand → 6,8 s, gleiche Physik wie Spielerauto
3. SL.Law.064.LoseContact: Sicht 6 s unterbrechen → Zustand Lost, dann Search
4. SL.Law.064.RadioDelay: 2 Einheiten, 1 Sichtung → zweite weiß es nach 2 s, Abweichung max. 0,3 s
5. SL.Law.064.SafeRam: Fußgänger in 10 m → kein Abdrängen
6. SL.Law.064.EscapeRate: 100 automatische Fluchten Stufe 2 → 45 bis 65 % gelingen

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Autos erscheinen vor dem Spieler: nur außer Sicht und aus Richtung einer Wache starten.
- Einheiten blockieren sich in Gassen: max. 3 in derselben Straße.
- Gummiband-Verhalten ist verboten. Schwierigkeit nur über Zahl und Taktik.

11. ABNAHME-CHECKLISTE
[ ] 10 Testfahrten: Flucht gelingt durch Können, nicht durch Fehler der KI
[ ] Funk passt zum Geschehen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 064

##### ANFANG MODUL 065
MODUL 065: STRASSENSPERREN
Meilenstein M3 (Kernspiel) | Bereich SLLaw | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Straßensperren, die sinnvoll platziert, rechtzeitig sichtbar und auf mehreren Wegen überwindbar sind.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 011 Straßennetz, 064 Verfolgung
- Nutzt: ISLWanted (Modul 063): GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLRoadGraph (Modul 011): GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>
- Nutzt: ISLDispatch (Modul 060): RequestUnit(FGameplayTag UnitType, FVector, int32 Priority) FGuid
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState

3. FUNKTIONEN MIT MESSWERTEN
- Ab Stufe 3, max. 2 Sperren zugleich, Aufbau 25 s
- Platz 400 bis 900 m vor dem Spieler auf der wahrscheinlichsten Route
- Sichtbar ab mindestens 120 m, bei Nacht mit Blaulicht ab 250 m
- 4 Arten: 2 Autos, 4 Autos, Nagelband, Kontrollstelle
- Nagelband: Reifen platt in 100 % der Fälle über 10 km/h
- Mindestens 1 Ausweichmöglichkeit: Gasse, Gehweg oder Wendeplatz
- Kosten max. 0,05 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLLaw/Public und Private | Inhalte: Content/SL/Law/065_Strassensperren/
- USLRoadblockPlanner: bewertet Straßenstücke
- ASLRoadblock: Autos, Personen, Sperren, Zustand
- ASLSpikeStrip
- Data Assets und Inhalte: DA_Roadblock_* (4), SM_Barrier_*, SM_SpikeStrip
- Empfängt SL.Event.Wanted.LevelChanged (int32 Level) von Modul 063

5. ABLAUF
1. Route des Spielers aus Tempo, Richtung und Straßennetz für 40 s vorhersagen
2. Straßenstücke bewerten: Breite, Sicht, Ausweichweg, Nähe zu Einheiten
3. Autos quer stellen, Lücke max. 1,8 m, Personen in Deckung
4. Kontrollstelle: Verkehr anhalten, Ausweis und Merkmale prüfen, 8 s je Auto
5. Verkehr hinter der Sperre über Modul 055 umleiten
6. Durchbruch werten: 25 Hitze, Schaden am Auto aus Modul 048
7. Abbau nach 90 s ohne Kontakt oder bei sinkender Stufe
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[065] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_Roadblock_Heavy aus ASLRoadblock ableiten, 4 Plätze als Pfeile setzen
2. DA_Roadblock_Heavy: Mindeststufe 4, Straßenbreite ab 12 m
3. PIE: sl.Roadblock.Spawn Heavy 200 stellt eine Sperre in 200 m auf
4. sl.Roadblock.Debug 1 zeigt Bewertung der Straßenstücke

7. ASSETS UND QUELLEN
- Sperren, Kegel, Nagelband: eigene Modelle oder Fab
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: 0,05 ms (KI)
- VRAM: in Modul 042 enthalten | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Law.065.Distance: 100 Sperren → 400 bis 900 m vor dem Spieler
2. SL.Law.065.SightLine: alle Plätze prüfen → sichtbar ab mind. 120 m
3. SL.Law.065.SpikeHit: 50 Überfahrten mit 40 km/h → 100 % platte Reifen
4. SL.Law.065.EscapeWay: 100 Plätze → jeder hat mind. 1 Ausweichweg
5. SL.Law.065.MaxTwo: Stufe 5 für 5 min → nie mehr als 2 Sperren
6. SL.Law.065.TrafficFlow: Kontrollstelle 5 min → Stau löst sich danach in max. 90 s

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Sperre auf Brücke oder im Tunnel ohne Ausweg: Platz ablehnen.
- Zellen noch nicht geladen: erst ISLStreaming anfragen, sonst nächsten Platz nehmen.
- Spieler dreht um: Sperre nach 20 s auflösen statt hinterherziehen.

11. ABNAHME-CHECKLISTE
[ ] Alle 4 Arten je 5-mal überwunden
[ ] Sperren wirken nie wie aus dem Nichts
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 065

##### ANFANG MODUL 066
MODUL 066: TARNUNG
Meilenstein M3 (Kernspiel) | Bereich SLLaw | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass den Spieler durch Kleidung, Verhalten und Umgebung untertauchen, mit klarer Rückmeldung.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 037 Kleidung, 061 Zeugen, 063 Fahndungsstufen
- Nutzt: ISLWanted (Modul 063): GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState

3. FUNKTIONEN MIT MESSWERTEN
- Auffälligkeit 0 bis 100 aus 6 Faktoren, Aktualisierung 5-mal je s
- Gewichte: Kleidung 25, Tempo 15, sichtbare Waffe 25, Blut 15, Ort 10, Verhalten 10
- Unter 30 wird der Spieler ab 12 m nicht erkannt, über 70 ab 50 m
- Outfitwechsel außer Sicht dauert 6 s und senkt um bis zu 35 Punkte
- Menge: ab 8 Personen in 6 m -20 Punkte, Sitzen auf Bank -15
- 5 Verkleidungen öffnen Bereiche, z. B. Lieferdienst, Wartung
- Kosten max. 0,05 ms Gameplay

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLLaw/Public und Private | Inhalte: Content/SL/Law/066_Tarnung/
- USLDisguiseComponent: Faktoren, Gesamtwert, Zonen
- USLConspicuityMath (reine Funktionen)
- ASLAccessZone: erlaubte Verkleidungen, Strenge
- Data Assets und Inhalte: DA_DisguiseRules, DA_Disguise_* (5), WBP_Conspicuity
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Rechnung mit 6 Faktoren und Gewichten aus dem Data Asset schreiben
2. Kleidungswerte aus Modul 037 über Tags und Auffälligkeit lesen
3. Wert an Erkennung in Modul 061 und Merkmale in 063 weitergeben
4. Zonen mit Verdachtsstufen bauen: frei, geduldet, verboten
5. Wächter prüfen verdächtige Personen: Ansprache in 3 m, 4 s Zeit
6. Tätigkeiten zum Untertauchen: Zeitung, Telefon, Bank, Bus
7. Anzeige dezent am Kompass, nur bei Änderung über 10 Punkte
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[066] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_AccessZone als Volumen um das Hafenbüro legen, Verkleidung „Wartung“ erlauben
2. DA_Disguise_Maintenance: Kleidungsteile und Zonen eintragen
3. PIE: sl.Disguise.Debug 1 zeigt alle 6 Faktoren live
4. L_Test_066: Platz mit 30 Personen und 4 Wächtern aufbauen

7. ASSETS UND QUELLEN
- Verkleidungen: Kombinationen aus Modul 037, eigene Firmenlogos
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 10 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Law.066.FactorSum: 20 Kombinationen rechnen → Ergebnis wie Tabelle, Fehler 0
2. SL.Law.066.RecognizeRange: Auffälligkeit 25 und 75 → Erkennung ab 12 und 50 m, Abweichung max. 10 %
3. SL.Law.066.CrowdBonus: 7 und 8 Personen in 6 m → 0 und -20 Punkte
4. SL.Law.066.OutfitChange: Wechsel in Sicht und außer Sicht → 0 und bis -35 Punkte
5. SL.Law.066.ZoneRules: Bereich mit und ohne passende Verkleidung → geduldet und verboten
6. SL.Law.066.GuardTimeout: Ansprache ignorieren → Alarm nach 4 s

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Sprint in Verkleidung hebt den Schutz auf: +25 Punkte für 10 s.
- Bekannte Figur bei alten Zeugen: Gedächtnis schlägt Verkleidung in 35 % der Fälle.
- Wert springt an Türschwellen: Übergang über 0,5 s glätten.

11. ABNAHME-CHECKLISTE
[ ] Mission lässt sich ohne Kampf nur mit Tarnung lösen
[ ] Tester nennen den stärksten Faktor ohne Erklärung richtig
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 066

##### ANFANG MODUL 067
MODUL 067: FESTNAHME
Meilenstein M3 (Kernspiel) | Bereich SLLaw | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Beende eine Fahndung durch Festnahme oder Aufgabe, mit fairen Folgen und mehreren Auswegen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 031 Laufen, 063 Fahndungsstufen, 064 Verfolgung
- Nutzt: ISLWanted (Modul 063): GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- Aufforderung ab 8 m, 5 s Zeit zum Reagieren
- Aufgeben mit 1 Taste, Handschellen in 3 s, Fahrt zur Wache überspringbar
- 4 Ausgänge: Bußgeld, Kaution, Verhandlung, Flucht vor der Wache
- Zeitverlust: Stufe 1 bis 5 kostet 2, 4, 8, 16 und 24 Spielstunden
- Strafe 5 bis 12 % des Bargelds, min. 50 und max. 25.000 Credits
- Waffen werden eingezogen, Rückkauf 40 % des Preises in 3 Spieltagen
- Vom Aufgeben bis zur Kontrolle max. 45 s mit Überspringen

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLLaw/Public und Private | Inhalte: Content/SL/Law/067_Festnahme/
- USLArrestSubsystem: Ablauf, Ausgänge, Folgen
- USLArrestComponent am Polizisten: Ansprechen, Zielen, Fesseln
- FSLArrestResult: Ausgang, Zeit, Strafe, eingezogene Dinge
- Data Assets und Inhalte: DA_ArrestRules, AM_Surrender, AM_Cuff_A, AM_Cuff_B, LS_Release
- Sendet SL.Event.Law.Arrested (FSLCrimeEvent) für Modul 077, 085, 097
- Empfängt SL.Event.Wanted.LevelChanged (int32 Level) von Modul 063

5. ABLAUF
1. Zustände schreiben: Aufforderung, Bedenkzeit, Fesseln, Transport, Wache, Ergebnis
2. Handlungen des Spielers auswerten: aufgeben, fliehen, angreifen, reden
3. Reden: Erfolg aus Akte, Stufe und Auftreten, max. 60 %
4. Folgen berechnen und Law.Arrested mit Strafe senden, Modul 077 bucht
5. Uhr vorspulen, Wetter und Bewohner nachrechnen lassen
6. Flucht aus dem Streifenwagen: Zeitfenster 2 s an Ampeln
7. Verhandlung: bis 3 Beweise anfechten, Akte sinkt um 30 Punkte je Erfolg
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[067] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. AM_Cuff_A und AM_Cuff_B als Paar-Animation mit Motion Warping ausrichten
2. BP_PoliceStation: Startpunkt nach Freilassung setzen
3. DA_ArrestRules: Tabelle für Zeit und Strafe eintragen
4. PIE: sl.Wanted.Set 2, danach Taste Aufgeben halten

7. ASSETS UND QUELLEN
- Paar-Animationen: eigene Aufnahmen mit 2 Personen
- Wache: Innenraum aus Modul 014, bis dahin einfache Kulisse
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Law.067.ReactWindow: Aufforderung ignorieren → Polizei handelt nach 5 s, Abweichung max. 0,2 s
2. SL.Law.067.TimeLoss: Festnahme bei Stufe 1 bis 5 → 2, 4, 8, 16 und 24 Spielstunden
3. SL.Law.067.FineRange: Bargeld 0, 10.000 und 1.000.000 → 50, 500 bis 1.200 und max. 25.000
4. SL.Law.067.WeaponsBack: nach 2 und 4 Spieltagen → Rückkauf möglich und nicht mehr möglich
5. SL.Law.067.ControlBack: Ablauf überspringen → Kontrolle in max. 45 s
6. SL.Law.067.MissionArrest: Festnahme in Mission → Mission meldet Failed, Neustart möglich

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Festnahme im Wasser, auf Dächern oder im fahrenden Auto: erst Lage beenden, dann fesseln.
- Spieler greift während der Bedenkzeit an: Stufe +1, Festnahme abgebrochen.
- Speichern während der Festnahme sperren.

11. ABNAHME-CHECKLISTE
[ ] Alle 4 Ausgänge je 3-mal durchgespielt
[ ] Spieler versteht Strafe und Zeitverlust ohne Hilfe
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 067

##### ANFANG MODUL 069
MODUL 069: NAHKAMPF
Meilenstein M3 (Kernspiel) | Bereich SLCombat | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue einen Nahkampf mit Gewicht, klarer Lesbarkeit und Wirkung aus Körperbau, Müdigkeit und Umgebung.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 034 Motion Matching, 038 Ragdoll, 039 Fitness und Fähigkeiten
- Nutzt: ISLDamageable (Modul 048): ApplyHit(const FSLHitInfo&)
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*

3. FUNKTIONEN MIT MESSWERTEN
- 6 Aktionen: leichter und schwerer Schlag, Griff, Block, Ausweichen, Stoßen
- Leicht 8 Schaden in 0,45 s, schwer 20 Schaden in 0,95 s, Teo +25 %
- Vorwarnung der Gegner 0,35 bis 0,60 s sichtbar
- Perfekter Block: Fenster 0,18 s, öffnet den Gegner für 1,2 s
- Ausdauer: leicht 6, schwer 15, Ausweichen 12
- Max. 2 Angreifer zugleich, übrige halten 2,5 m Abstand
- Handabstand zum Trefferpunkt max. 5 cm, Kosten max. 0,10 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCombat/Public und Private | Inhalte: Content/SL/Combat/069_Nahkampf/
- USLMeleeComponent: Eingaben, Kombinationen, Trefferfenster
- GA_MeleeLight, GA_MeleeHeavy, GA_Grapple, GA_Block, GA_Dodge (USLAbility)
- USLMeleeTracer: Trefferprüfung entlang der Handbahn
- USLAttackTokenSubsystem: verteilt Angriffsrechte
- Data Assets und Inhalte: DA_MeleeStyle_Mara, _Ilyas, _Noor, _Teo, AM_Melee_* (48), DA_ImprovisedItem_* (15)
- Sendet SL.Event.Crime.Committed (FSLCrimeEvent) für Modul 061, 062

5. ABLAUF
1. Trefferfenster als Notify States in Montagen anlegen
2. Trefferprüfung mit 5 Zwischenschritten je Frame schreiben
3. Ausrichten auf Ziel bis 1,2 m mit Motion Warping
4. Treffer als FSLHitInfo melden, Reaktion über Modul 038
5. Angriffsrechte verteilen, Wechsel alle 1,5 bis 3 s
6. Umgebung nutzen: Wand, Tisch, Geländer, 15 Gegenstände
7. Aufgeben der Gegner unter 20 % Gesundheit zu 60 %, kein Zwang zum Töten
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[069] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. AM_Melee_Light_01 öffnen > Notifies > Add Notify State > SL Hit Window, Dauer 0,10 s
2. Montage-Slot „UpperBody“ für Block, „FullBody“ für schwere Schläge wählen
3. DA_MeleeStyle_Teo: Schaden 1,25, eigene Montagen eintragen
4. L_Test_069: Ring mit 4 Gegnern, sl.Melee.Debug 1 zeigt Trefferbahnen

7. ASSETS UND QUELLEN
- Kampfbewegungen: eigene Aufnahmen mit Stuntpersonen oder Fab, 48 Clips
- Trefferklänge: eigene Aufnahme
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (Animation)
- VRAM: kein eigener Bedarf | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Combat.069.DamageValues: 10 Treffer je Art → 8 und 20, Teo 10 und 25
2. SL.Combat.069.BlockWindow: Block 0,17 und 0,20 s vor dem Treffer → perfekt und normal
3. SL.Combat.069.AttackerCap: 6 Gegner, 5 min → nie mehr als 2 greifen zugleich an
4. SL.Combat.069.HandContact: 200 Treffer → Abstand max. 5 cm in 95 %
5. SL.Combat.069.StaminaCost: Ausdauer 10, schwerer Schlag → nicht möglich, Hinweis sichtbar
6. SL.Combat.069.Surrender: 100 Gegner auf 19 % → 60 geben auf, Abweichung max. 8

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Schläge durch Wände: Trefferprüfung mit Sichttest zwischen Brust und Ziel.
- Kamera im Getümmel: Modus Aim mit 2,2 m Abstand und Gegner im Bild halten.
- Treppen: Ausrichtung nur bei Höhenunterschied bis 60 cm.

11. ABNAHME-CHECKLISTE
[ ] 5 Tester gewinnen ohne Tastenhämmern
[ ] Vier Kampfstile sind sichtbar verschieden
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 069

##### ANFANG MODUL 070
MODUL 070: WAFFENVERHALTEN IM SPIEL
Meilenstein M3 (Kernspiel) | Bereich SLCombat | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Gib Spielwaffen klare, ausgewogene Werte für Schaden, Streuung, Rückstoß und Klang, rein als Spielmechanik.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 006 Datenmodell, 028 Partikel, 039 Fitness und Fähigkeiten
- Nutzt: ISLDamageable (Modul 048): ApplyHit(const FSLHitInfo&)
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- 5 Klassen: Pistole, Maschinenpistole, Schrotflinte, Gewehr, Präzisionsgewehr, zusammen 14 erfundene Modelle
- Schaden Körper: 24, 18, 9 x 11, 32 und 85, Kopf x2,5
- Wirkbereich: voller Schaden bis 20, 15, 8, 45 und 150 m, danach linear bis 40 %
- Zeit bis zum Ausschalten eines normalen Gegners: 0,8 bis 1,4 s
- Rückstoß als feste Kurve plus 15 % Zufall, Beruhigung in 0,35 s
- Nachladen 1,6 bis 3,4 s, taktisch 20 % schneller
- Eingabe bis Mündungsblitz max. 2 Frames, Kosten max. 0,10 ms Physik und 0,10 ms Gameplay

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCombat/Public und Private | Inhalte: Content/SL/Combat/070_Waffenverhalten-im-Spiel/
- ASLWeapon, USLWeaponDef (USLDefinition), GA_Fire, GA_Reload
- USLBallisticsSolver: Strahl oder Geschoss mit Spielwerten
- USLRecoilComponent, USLWeaponHandlingComponent
- Data Assets und Inhalte: DA_Weapon_* (14), CF_Recoil_*, NS_Muzzle_*, AM_Reload_*
- Sendet SL.Event.Crime.Committed (FSLCrimeEvent) für Modul 061, 062

5. ABLAUF
1. Definition mit reinen Spielwerten schreiben, ohne Angaben zu realer Bauart
2. Feuern als Ability: Prüfen, Strahl, Treffer, Effekt, Ton, Ereignis
3. Durchschlag vereinfacht: Holz 50 %, Glas 90 %, Blech 40 % Restschaden, Beton 0
4. Rückstoß auf Kamera und Hand getrennt anwenden
5. Zustand: Verschmutzung erhöht Streuung um max. 20 %, keine Ladehemmung im Kampf
6. Schussgeräusch als Reiz 150 m, mit Dämpfer im Spiel 35 m
7. Balancetabelle automatisch erzeugen: Schaden je Sekunde und Zeit bis Ausschalten
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[070] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_Weapon_Pistol aus ASLWeapon ableiten, Mesh und Sockets Muzzle, Grip, Hand_L setzen
2. DA_Weapon_Pistol_01: Werte aus der Tabelle eintragen
3. Curve Float CF_Recoil_Pistol zeichnen: Punkte 0/0, 0,05/1,2, 0,35/0
4. L_Test_070: Scheiben in 10, 25, 50 und 150 m, sl.Weapon.Table 1 zeigt Messwerte

7. ASSETS UND QUELLEN
- Waffenmodelle: eigene Fantasieentwürfe ohne reale Marken oder Baupläne
- Klänge: eigene Gestaltung oder Fab
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 028 enthalten
- CPU: 0,10 ms (Physik) + 0,10 ms (Gameplay)
- VRAM: in Modul 025 enthalten | RAM: max. 80 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Combat.070.DamageFalloff: jede Klasse auf 5 Entfernungen → Werte wie Tabelle, Abweichung max. 1 %
2. SL.Combat.070.TimeToDown: 100 Duelle je Klasse → 0,8 bis 1,4 s
3. SL.Combat.070.RecoilRepeat: 20 Salven, fester Zufallswert → gleiche Kurve, Abweichung max. 1 %
4. SL.Combat.070.Penetration: 5 Materialien → Restschaden 50, 90, 40, 0 % und Luft 100 %
5. SL.Combat.070.InputLatency: Abzug bis Blitz → max. 2 Frames
6. SL.Combat.070.AmmoCount: 1.000 Schüsse mit Nachladen → Vorrat stimmt auf 0 genau

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Strahl startet in der Wand, wenn die Figur dicht davor steht: Waffe absenken ab 40 cm.
- Niedrige Bildrate darf Feuerrate nicht ändern: Zeitkonto statt Tick nutzen.
- Schuss in Wohngebieten hat immer Folgen: Tat mit Schwere 3 melden.

11. ABNAHME-CHECKLISTE
[ ] Keine Waffe ist in allen Lagen die beste
[ ] Kein Name, Zeichen oder Umriss einer realen Waffe
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 070

##### ANFANG MODUL 071
MODUL 071: ZIELEN
Meilenstein M3 (Kernspiel) | Bereich SLCombat | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue ein Zielen, das sich mit Maus und Gamepad präzise anfühlt und vom Zustand der Figur abhängt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 003 Eingabe, 029 Kamera, 034 Motion Matching, 070 Waffenverhalten im Spiel
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState

3. FUNKTIONEN MIT MESSWERTEN
- Anvisieren in 0,20 s, Rückkehr in 0,18 s
- Streuung: ruhig 0,4 Grad, gehend 1,2, laufend 3,0, hinter Deckung 0,3
- Schwanken 0,15 Grad, bei Ausdauer unter 20 % 0,6 Grad, Luft anhalten 3 s
- Zielhilfe Gamepad: 4 Stufen, Verlangsamung bis 45 % in 3 Grad Umkreis, Maus 0 %
- Waffe zeigt auf den Trefferpunkt, Abweichung max. 0,5 Grad
- Schulterwechsel in 0,25 s, Zoom 1,3- bis 6-fach
- Kosten max. 0,05 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCombat/Public und Private | Inhalte: Content/SL/Combat/071_Zielen/
- USLAimComponent: Zustand, Streuung, Schwanken, Hilfe
- USLAimAssistSolver (reine Funktionen)
- USLReticleViewModel (UMVVMViewModelBase)
- Data Assets und Inhalte: DA_AimSettings, AO_Pistol, AO_Rifle, WBP_Reticle, DA_CameraMode_Aim
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Kamerastrahl und Waffenstrahl getrennt rechnen, Hindernis vor der Waffe anzeigen
2. Streuung aus Bewegung, Haltung, Deckung und Müdigkeit mischen, Glättung 0,15 s
3. Oberkörper mit Aim Offset und Hand-IK führen
4. Zielhilfe mit Verlangsamung und leichter Anziehung nur für Gamepad
5. Eingabekurven je Gerät, Empfindlichkeit getrennt für Zielen und Umsehen
6. Zielen aus dem Auto: Winkelgrenze 120 Grad je Seite, Streuung x2
7. Fadenkreuz zeigt Streuung in echter Größe
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[071] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. AO_Rifle anlegen: Rechtsklick > Animation > Aim Offset, 9 Posen von -90 bis 90 Grad
2. ABP_Character: Aim Offset über Slot „UpperBody“ mischen
3. DA_CameraMode_Aim: Abstand 1,4 m, Schulter 45 cm, Sichtfeld 60 Grad
4. PIE: sl.Aim.Debug 1 zeigt beide Strahlen und den Streukegel

7. ASSETS UND QUELLEN
- Zielposen: eigene Aufnahme oder Fab
- Fadenkreuze: 6 eigene Vektorformen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Animation)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Combat.071.AimTime: 20-mal anvisieren → 0,20 s, Abweichung max. 5 %
2. SL.Combat.071.SpreadStates: 4 Zustände à 200 Schuss → 0,4, 1,2, 3,0 und 0,3 Grad, Abweichung max. 5 %
3. SL.Combat.071.AssistMouse: Maus nutzen → Zielhilfe 0 %
4. SL.Combat.071.AssistSlow: Stick über Ziel → Tempo 45 % geringer bei Stufe 4
5. SL.Combat.071.MuzzleBlocked: Kante vor der Waffe → Hinweis sichtbar, Treffer an der Kante
6. SL.Combat.071.CarAngle: im Auto 119 und 121 Grad → möglich und gesperrt

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Nahes Ziel: Kamera- und Waffenstrahl schneiden falsch. Mindestabstand 1 m rechnen.
- Zielhilfe springt zwischen Gegnern: aktuelles Ziel 0,5 s bevorzugen.
- Verbündete und Unbeteiligte nie anziehen.

11. ABNAHME-CHECKLISTE
[ ] 5 Gamepad- und 5 Maus-Spieler erreichen auf dem Parcours 60 % Treffer
[ ] Zielhilfe lässt sich ganz abschalten
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 071

##### ANFANG MODUL 072
MODUL 072: DECKUNG
Meilenstein M3 (Kernspiel) | Bereich SLCombat | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue ein Deckungssystem, das Kanten zuverlässig erkennt und sich ohne Kleben nutzen lässt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 031 Laufen, 034 Motion Matching, 071 Zielen
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- Deckung in max. 0,30 s aus bis zu 2,5 m Entfernung
- Erkennung: Höhe 0,7 bis 1,3 m niedrig, ab 1,5 m hoch, Tiefe mind. 40 cm
- 98 % der geeigneten Kanten in der Stadt nutzbar, ohne Handmarkierung
- Wechsel zur nächsten Deckung bis 6 m mit Pfadvorschau
- Schutz: 100 % für verdeckte Körperteile, Heraussehen zeigt max. 35 % des Körpers
- Verlassen durch Wegbewegen in 0,15 s, kein extra Knopf
- Suche max. 0,05 ms je Frame

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCombat/Public und Private | Inhalte: Content/SL/Combat/072_Deckung/
- USLCoverComponent an der Figur
- USLCoverQuerySubsystem: Kanten suchen, Ergebnis je 5-m-Zelle merken
- FSLCoverSpot: Ort, Richtung, Höhe, Ecken, belegt von
- Data Assets und Inhalte: DA_CoverSettings, PSD_Cover_Low, PSD_Cover_High, AM_Cover_Vault
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Kantensuche mit 12 Strahlen in 3 Höhen schreiben
2. Plätze bewerten: Schutz gegen bekannte Gegner, Entfernung, Fluchtweg
3. Haltung über Motion Matching mit Schlagwort Cover wählen
4. Heraussehen, Blindfeuer mit Streuung x3 und Überspringen ab Höhe 1,3 m
5. Bewegliche Deckung zulassen: geparkte Autos, Türen, max. 2 m/s
6. Zerstörte Deckung melden, sobald Modul 020 Teile entfernt
7. Plätze für Gegner-KI in Modul 074 bereitstellen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[072] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. L_Test_072: 40 Hindernisse mit Höhen von 0,5 bis 2,5 m aufbauen
2. PIE: sl.Cover.Debug 1 färbt Kanten grün, gelb und rot
3. DA_CoverSettings: Suchradius, Höhen und Zeiten eintragen
4. In PSD_Cover_Low Animationen hineinziehen und Mirror aktivieren

7. ASSETS UND QUELLEN
- Deckungs-Animationen: eigene Aufnahme oder Fab, 36 Clips
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Animation)
- VRAM: kein eigener Bedarf | RAM: max. 40 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Combat.072.DetectRate: 200 Kanten im Block → 98 % erkannt, 0 falsche in der Luft
2. SL.Combat.072.EnterTime: 50-mal in Deckung gehen → max. 0,30 s
3. SL.Combat.072.ExposedShare: Heraussehen messen → max. 35 % Körperfläche sichtbar
4. SL.Combat.072.MovingCar: Auto rollt mit 1,5 und 3 m/s → Deckung hält und löst sich
5. SL.Combat.072.LeaveCover: Stick wegbewegen → frei nach 0,15 s, Abweichung max. 0,05 s
6. SL.Combat.072.QueryCost: 30 Figuren suchen → max. 0,05 ms je Frame

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Figur klebt ungewollt: Deckung nur mit Taste betreten, nie durch Nähe.
- Zäune und Geländer schützen nicht: Durchschlagswert der Oberfläche prüfen.
- Zwei Figuren am selben Platz: Belegung mit 1 m Abstand.

11. ABNAHME-CHECKLISTE
[ ] Wechsel zwischen 5 Deckungen ohne Fehlgriff
[ ] Kamera zeigt immer den Gegner und die Kante
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 072

##### ANFANG MODUL 073
MODUL 073: SCHLEICHEN
Meilenstein M3 (Kernspiel) | Bereich SLCombat | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Schleichen mit verständlichen Regeln für Licht, Geräusch und Aufmerksamkeit.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 031 Laufen, 034 Motion Matching, 057 Reaktionen, 061 Zeugen
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*

3. FUNKTIONEN MIT MESSWERTEN
- Lautstärke: Schleichen 2 m, Gehen 5 m, Joggen 12 m, Sprint 20 m hörbar
- Oberfläche ändert um: Gras -40 %, Kies +60 %, Metall +50 %
- Licht am Körper in 4 Stufen: unter 1, 10, 100 lx und darüber
- 4 Alarmstufen: Ruhe, Verdacht, Suche, Alarm, Übergang 0,5 bis 3 s
- Regen dämpft Geräusche um 35 %, Donner überdeckt 2 s lang alles
- Überwältigen von hinten in 1,8 s, aus max. 1,2 m
- Kosten max. 0,05 ms Gameplay

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCombat/Public und Private | Inhalte: Content/SL/Combat/073_Schleichen/
- USLStealthComponent: Lichtwert, Lautstärke, Haltung
- USLNoiseSubsystem: Geräusche als Reize für Modul 057
- USLAwarenessComponent an NPCs: Füllstand 0 bis 100 je Ziel
- Data Assets und Inhalte: DA_StealthSettings, AM_Takedown_A, AM_Takedown_B, WBP_Awareness
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Schrittgeräusch aus Tempo, Oberfläche und Schuhen berechnen
2. Licht am Körper aus Lumen-naher Abschätzung: Sonne, Mond, 4 nächste Lampen mit Schattenstrahl
3. Aufmerksamkeit füllen: Sichtanteil x Licht x Nähe, volle Entdeckung in min. 0,6 s
4. Suche: letzter Ort, 3 Verstecke in 15 m, Dauer 40 s
5. Überwältigen als Paar-Animation, Körper tragen mit 1,2 m/s
6. Ablenkung: Gegenstand werfen bis 20 m, Reiz mit 15 m Radius
7. Anzeige: Pfeil zum Beobachter mit Füllstand
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[073] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. L_Test_073: Lagerhalle mit 6 Wächtern, 10 Lampen, 4 Bodenarten
2. DA_StealthSettings: Radien und Faktoren eintragen
3. PIE: sl.Stealth.Debug 1 zeigt Hörkreis, Lichtwert und Füllstände
4. Lampen ausschalten und Lichtstufe an der Figur prüfen

7. ASSETS UND QUELLEN
- Paar-Animationen: eigene Aufnahme
- Schrittklänge je Oberfläche aus Modul 092
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Combat.073.NoiseRadius: 4 Gangarten auf Asphalt → 2, 5, 12 und 20 m, Abweichung max. 5 %
2. SL.Combat.073.SurfaceFactor: Gehen auf Kies → 8 m, Abweichung max. 5 %
3. SL.Combat.073.DetectTime: stehend, hell, 5 m → Entdeckung nach 0,6 s, dunkel frühestens nach 4 s
4. SL.Combat.073.SearchEnds: Kontakt verlieren → Ruhe nach 40 s Suche, Abweichung max. 3 s
5. SL.Combat.073.TakedownRange: 1,1 und 1,4 m → möglich und gesperrt
6. SL.Combat.073.ThunderMask: Glas zerbrechen bei Donner → keine Reaktion

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Lichtwert flackert unter Bäumen: Mittel über 0,5 s bilden.
- Wächter hören durch 3 Wände: Verdeckung aus Modul 092 nutzen.
- Gefundene Bewusstlose lösen Suche aus, kein sofortiges Wissen über den Täter.

11. ABNAHME-CHECKLISTE
[ ] Halle in 3 verschiedenen Wegen ohne Alarm gelöst
[ ] Jede Entdeckung ist für Tester erklärbar
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 073

##### ANFANG MODUL 074
MODUL 074: GEGNER-KI
Meilenstein M3 (Kernspiel) | Bereich SLCombat | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Gegner, die sich absprechen, Deckung nutzen, Fehler machen und ihr Leben schätzen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 057 Reaktionen, 059 Gruppen, 070 Waffenverhalten im Spiel, 072 Deckung
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Nutzt: ISLDamageable (Modul 048): ApplyHit(const FSLHitInfo&)

3. FUNKTIONEN MIT MESSWERTEN
- Max. 24 aktive Gegner, max. 0,30 ms KI
- Entscheidung alle 0,3 bis 0,8 s, Reaktion auf neue Gefahr 0,25 bis 0,70 s
- Treffer: normal 22 %, geübt 35 %, ersten Schuss absichtlich daneben
- 7 Taktiken: Halten, Umgehen, Unterdrücken, Vorrücken, Rückzug, Retten, Aufgeben
- Umgehen: 1 von 4 Gegnern, wenn der Spieler 6 s am selben Ort bleibt
- Kein Gegner steht länger als 3 s ohne Deckung im Schussfeld
- 5 Gegnertypen, 4 Schwierigkeiten ohne Änderung der Gesundheit über 25 %

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCombat/Public und Private | Inhalte: Content/SL/Combat/074_Gegner-KI/
- USLCombatBrain (UStateTreeComponent), USLCombatDirector: Druck und Pausen
- USLTacticalQuery: Plätze bewerten
- USLEnemyDef (USLDefinition): Typ, Können, Mut, Ausrüstung
- FSLTask_TakeCover, FSLTask_Flank, FSLTask_Suppress, FSLTask_RescueMate
- Data Assets und Inhalte: ST_Combat, DA_Enemy_* (5), DA_Difficulty_* (4), EQS_Cover, EQS_Flank
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Wahrnehmung aus Modul 073 in eine Zielliste übernehmen
2. Platzsuche: Deckung aus Modul 072, Sicht, Entfernung 12 bis 35 m
3. Gruppenbefehle aus Modul 059 über die Tags SL.Group.Order.* lesen und auf Taktiken abbilden
4. Regie: Druck steigt bis 40 s, danach 8 bis 15 s Pause
5. Trefferchance aus Können, Entfernung, Bewegung und Deckung rechnen
6. Rufe vor jeder Handlung, damit der Spieler Absichten hört
7. Aufgeben und Flucht nach Mut und Moral, Verletzte werden gerettet
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[074] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. ST_Combat anlegen: Zustände Alert, Engage, Reposition, Retreat, Surrender
2. Rechtsklick > Artificial Intelligence > Environment Query: EQS_Flank mit 3 Tests
3. BP_Enemy_Guard: ST_Combat und DA_Enemy_Guard zuweisen
4. L_Test_074: Hof mit 20 Deckungen, 8 Gegnern, sl.Combat.Debug 1

7. ASSETS UND QUELLEN
- Ausrüstung und Kleidung aus Modul 037 und 070
- Kampfrufe: 60 Zeilen je Typ, eigene Texte
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,30 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 80 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Combat.074.HitRate: 1.000 Schüsse auf laufendes Ziel → 22 und 35 %, Abweichung max. 3 Punkte
2. SL.Combat.074.FirstMiss: 50 Gefechte → erster Schuss trifft nie
3. SL.Combat.074.OpenTime: 20 Gefechte → kein Gegner länger als 3 s ungedeckt
4. SL.Combat.074.FlankStart: Spieler bleibt 6 s stehen → Umgehung beginnt in max. 2 s
5. SL.Combat.074.DirectorPause: 5 min Kampf → Pausen von 8 bis 15 s nach max. 40 s Druck
6. SL.Combat.074.Cost24: 24 Gegner → max. 0,30 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Alle werfen sich in dieselbe Deckung: Belegung vor dem Loslaufen reservieren.
- KI kennt den Spielerort durch Wände: nur letzte Sichtung verwenden.
- Gegner auf Dächern ohne Weg: Halten statt Zittern.

11. ABNAHME-CHECKLISTE
[ ] 10 Gefechte: Tester nennen mindestens 4 verschiedene Taktiken
[ ] Aufgebende Gegner werden nicht erneut feindlich
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 074

##### ANFANG MODUL 075
MODUL 075: TREFFER UND HEILUNG
Meilenstein M3 (Kernspiel) | Bereich SLCombat | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Verrechne Treffer nach Körperzone, zeige Wirkung am Körper und baue eine Heilung mit echten Entscheidungen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 038 Ragdoll, 039 Fitness und Fähigkeiten, 070 Waffenverhalten im Spiel
- Stellt bereit: ISLDamageable mit ApplyHit(const FSLHitInfo&)
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- 6 Zonen: Kopf x2,5, Brust x1,0, Bauch x1,1, Arm x0,6, Bein x0,7, Hand x0,4
- Folgen: Bein -25 % Tempo, Arm +40 % Streuung, Kopf 1,5 s Unschärfe
- Gesundheit erholt sich bis 40 % nach 6 s Ruhe, 4 Punkte je s
- 4 Heilmittel: Verband 25 in 3 s, Medikit 70 in 6 s, Arzt 100, Essen 10
- Bewusstlos statt Tod: 12 s Zeit für Hilfe durch Begleiter
- Fallschaden ab 4 m, tödlich ab 12 m
- Rückmeldung nach Treffer max. 1 Frame, Kosten max. 0,10 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCombat/Public und Private | Inhalte: Content/SL/Combat/075_Treffer-und-Heilung/
- USLHealthComponent, implementiert ISLDamageable
- USLDamageExecution (UGameplayEffectExecutionCalculation)
- USLWoundComponent: Zone, Schwere, Heilung
- GA_UseHeal (USLAbility)
- Data Assets und Inhalte: GE_Damage, GE_Bleed, GE_Heal_*, DA_BodyZones, AM_Bandage_* (6)
- Sendet SL.Event.Damage.Applied (FSLHitInfo) für Modul 038, 057, 097

5. ABLAUF
1. ApplyHit in Gameplay Effect mit Zone, Schaden und Verursacher umrechnen
2. Schutzkleidung einrechnen: Weste -35 % auf Brust und Bauch, hält 120 Schaden
3. Wunden als Zustand speichern, sichtbar über Modul 036 und 037
4. Damage.Applied nach jeder Änderung senden
5. Heilmittel mit Abbruch bei Treffer schreiben, Verbrauch erst am Ende
6. Ausschalten: Aufwachen in der Klinik, Kosten 2 % des Bargelds, max. 5.000 Credits
7. Barrierefreiheit: Bildeffekte und Ton getrennt regelbar
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[075] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Physics Asset: Knochen über Physical Materials PM_Head, PM_Chest usw. Zonen zuweisen
2. GE_Damage anlegen: Instant, Executions > SLDamageExecution
3. DA_BodyZones: Faktoren und Folgen eintragen
4. L_Test_075: Trefferpuppe, sl.Damage.Hit Head 20 ausführen

7. ASSETS UND QUELLEN
- Verbände und Heilmittel: eigene Modelle und Etiketten
- Heil-Animationen: 6 Clips, eigene Aufnahme
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 30 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Combat.075.ZoneFactors: 20 Schaden auf 6 Zonen → 50, 20, 22, 12, 14 und 8
2. SL.Combat.075.RegenCap: Gesundheit 10, 60 s warten → 40, nicht mehr
3. SL.Combat.075.LegSlow: Beintreffer → Tempo -25 %, nach Verband normal
4. SL.Combat.075.HealCancel: Treffer bei 2 s Verband → Abbruch, Verband noch vorhanden
5. SL.Combat.075.FallDamage: 3, 6 und 12 m → 0, 20 % und tödlich, Abweichung max. 5 %
6. SL.Combat.075.ClinicFee: 0, 10.000 und 1.000.000 Bargeld → 0, 200 und 5.000 Credits

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Mehrere Effekte in 1 Frame: Reihenfolge Schutz, Zone, Schaden festlegen.
- Tod im Auto, im Wasser, in Mission: je eigener Ablauf.
- Darstellung ohne Zergliederung, Blutmenge in 3 Stufen einstellbar.

11. ABNAHME-CHECKLISTE
[ ] Alle 6 Zonen haben sichtbare Folgen
[ ] Heilung ist im Kampf möglich, aber riskant
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 075

##### ANFANG MODUL 076
MODUL 076: AUSRÜSTUNG
Meilenstein M3 (Kernspiel) | Bereich SLCombat | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Verwalte Ausrüstung mit Gewicht, Plätzen und Zustand so, dass sie sich am Körper zeigt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 006 Datenmodell, 070 Waffenverhalten im Spiel
- Stellt bereit: ISLInventory mit AddItem(FName, int32), RemoveItem(FName, int32) bool, GetCount(FName) int32
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- Am Körper: 1 Langwaffe, 1 Kurzwaffe, 1 Nahkampf, 8 Taschenplätze
- Gewicht bis 15 kg frei, darüber -2 % Tempo je kg, Grenze 30 kg
- Kofferraum 120 bis 600 l, Wohnung 400 Plätze
- 320 Gegenstände in 9 Gruppen, Stapel max. 99
- Schnellwahl mit 8 Plätzen öffnet in 0,1 s, Zeit läuft mit 30 %
- 4 Dinge sichtbar am Körper: Langwaffe, Kurzwaffe, Tasche, Werkzeug
- Kosten max. 0,05 ms, Suche nach ID max. 1 µs

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCombat/Public und Private | Inhalte: Content/SL/Combat/076_Ausruestung/
- USLInventoryComponent, implementiert ISLInventory und ISLSaveable
- SLCore: USLItemDef aus Modul 006 erweitern: Gewicht, Volumen, Stapel, Gruppe, Preis
- USLEquipmentComponent: Sockets, Ziehen, Wegstecken
- ASLContainer: Kofferraum, Schrank, Versteck
- Data Assets und Inhalte: DA_Item_* (320), WBP_QuickWheel, WBP_Inventory
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Datensatz je Stapel klein halten: ID, Anzahl, Zustand, Eigenschaft
2. AddItem, RemoveItem und GetCount nach Master umsetzen, Teilmengen sauber melden
3. Gewicht an Bewegung aus Modul 031 übergeben
4. Ziehen in 0,5 s, Wegstecken in 0,4 s mit Sockets und Animation
5. Behälter mit gemeinsamer Oberfläche verbinden, Verschieben per Ziehen
6. Schnellwahl mit letzter Waffe auf 1 Tastendruck bauen
7. Verlust bei Festnahme und Klinik über Tags steuern
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[076] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > Data Asset > SLItemDef oder CSV mit 320 Zeilen importieren
2. Skelett: Sockets Back_Long, Hip_R, Belt_Tool anlegen, Vorschau-Mesh anhängen
3. WBP_QuickWheel: 8 Felder, Auswahl per Stickrichtung
4. PIE: sl.Item.Add Verband 5 und sl.Item.List ausführen

7. ASSETS UND QUELLEN
- Symbole: 320 eigene Bilder, aus Modellen im Editor gerendert, 256 px
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Combat.076.WeightSlow: 15, 20 und 30 kg → 0, -10 und -30 % Tempo
2. SL.Combat.076.StackSplit: 120 Stück bei Stapel 99 → 2 Plätze mit 99 und 21
3. SL.Combat.076.FullInventory: 9. Gegenstand in 8 Taschenplätze → abgelehnt, nichts geht verloren
4. SL.Combat.076.MoveAtomic: Verschieben mit Abbruch → Gegenstand genau 1-mal vorhanden
5. SL.Combat.076.SaveLoad: 320 Arten speichern und laden → Anzahl und Zustand gleich
6. SL.Combat.076.DrawTime: Waffe 50-mal ziehen → 0,5 s, Abweichung max. 5 %

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Entfernte Definitionen in alten Ständen: durch Platzhalter ersetzen und Wert erstatten.
- Verdoppeln durch Speichern im Verschieben: Vorgang als eine Buchung behandeln.
- Sichtbare Waffen in Zivil erhöhen Auffälligkeit in Modul 066.

11. ABNAHME-CHECKLISTE
[ ] Alle 9 Gruppen aufgenommen, benutzt, abgelegt
[ ] Schnellwahl in 20 Fällen ohne Blick bedienbar
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 076

##### ANFANG MODUL 077
MODUL 077: GELD
Meilenstein M3 (Kernspiel) | Bereich SLEconomy | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Führe Geld als fehlerfreies Konto mit Bargeld, Bank und Buchungsverlauf.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 005 Ereignisse, 006 Datenmodell
- Stellt bereit: ISLWallet mit GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- Beträge als int64 in Cent, 0 Rundungsfehler bei 1 Mio. Buchungen
- 2 Konten je Figur (Bargeld, Bank) plus 1 gemeinsame Kasse
- Verlauf der letzten 500 Buchungen mit Zeit, Grund und Ort
- Startgeld 850 Credits, Zielwert nach Akt 1 ca. 25.000, nach Akt 3 ca. 400.000
- Bargeld über 50.000 ist auffällig: Kontrollen finden es zu 40 %
- Laufende Kosten 1-mal je Spieltag um 6 Uhr
- Buchung max. 2 µs, Kosten gesamt max. 0,05 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLEconomy/Public und Private | Inhalte: Content/SL/Economy/077_Geld/
- USLWalletSubsystem (UGameInstanceSubsystem), implementiert ISLWallet und ISLSaveable
- FSLTransaction: Betrag, Grund, Konto, Zeit, Gegenpartei
- USLRecurringPayments: Miete, Löhne, Unterhalt
- Data Assets und Inhalte: DA_EconomyBalance: Einnahmen und Ausgaben je Quelle, DA_MoneyReasons (40 Tags)
- Sendet SL.Event.Money.Changed (FSLMoneyPayload) für Modul 083, 096, 097
- Empfängt SL.Event.Law.Arrested (FSLCrimeEvent) von Modul 067

5. ABLAUF
1. Konten mit geprüfter Addition schreiben, Überlauf und Minus verhindern
2. TryPay als eine Buchung: ganz oder gar nicht
3. Verlauf als Ringpuffer mit Gründen aus DA_MoneyReasons führen
4. Money.Changed mit Betrag und Grund senden
5. Strafen aus Law.Arrested abbuchen
6. Automaten: Ein- und Auszahlen bis 5.000 Credits je Vorgang
7. Simulation schreiben: 40 h Spiel in 10 s rechnen, Kurve als CSV ausgeben
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[077] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_EconomyBalance anlegen: je Quelle Betrag je Stunde und Grenze eintragen
2. BP_Atm an Hauswand setzen, Interaktion prüfen
3. PIE: sl.Money.Add 1000 Test und sl.Money.History ausführen
4. sl.Economy.Simulate 40 starten, CSV in einer Tabelle öffnen

7. ASSETS UND QUELLEN
- Geldscheine und Bank: eigene Gestaltung, Währung „Credits“ ohne realen Bezug
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 10 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Economy.077.MillionBookings: 1 Mio. zufällige Buchungen → Summe stimmt auf 0 Cent
2. SL.Economy.077.NotEnough: 100 Credits, 101 zahlen → false, Konto unverändert
3. SL.Economy.077.Overflow: Konto nahe int64-Grenze → Buchung abgelehnt, Meldung im Log
4. SL.Economy.077.DailyCosts: 3 Spieltage vorspulen → genau 3 Abbuchungen
5. SL.Economy.077.FineBooking: Festnahme mit Strafe 500 → 1 Buchung mit Grund Strafe
6. SL.Economy.077.CurveAct1: Simulation 8 h → 25.000 Credits, Abweichung max. 20 %

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Kommazahlen für Geld sind verboten, auch in Blueprints.
- Zeitsprung durch Festnahme: fällige Kosten nachholen, aber nur 1-mal je Tag.
- Minus durch Pflichtkosten: Schuld führen statt Betrag abschneiden.

11. ABNAHME-CHECKLISTE
[ ] Jede Buchung im Verlauf ist für Spieler verständlich
[ ] Keine Quelle bringt mehr als 20 % über dem Plan
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 077

##### ANFANG MODUL 085
MODUL 085: MISSIONSSYSTEM
Meilenstein M3 (Kernspiel) | Bereich SLStory | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue ein Missionssystem, mit dem Designer Aufträge aus Bausteinen zusammensetzen, ohne Code zu schreiben.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 005 Ereignisse, 006 Datenmodell, 050 Ein- und Aussteigen
- Stellt bereit: ISLMission mit StartMission(FName), GetState(FName) ESLMissionState
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- 26 Bausteine, z. B. Gehen, Fahren, Folgen, Sammeln, Reden, Schützen, Entkommen
- 5 Zustände nach Master, 3 aktive Missionen, 1 verfolgte
- Sicherungspunkt mindestens alle 3 min, Neustart dort in max. 5 s
- Bis 80 Haupt- und 200 Nebenmissionen, Prüfung aller Abhängigkeiten in max. 5 s
- 7 Bedingungen: Ort, Zeit, Wetter, Figur, Geld, Entscheidung, Fahndung
- Scheitern nennt immer den Grund in max. 60 Zeichen
- Kosten max. 0,15 ms Gameplay

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLStory/Public und Private | Inhalte: Content/SL/Story/085_Missionssystem/
- USLMissionSubsystem (UGameInstanceSubsystem), implementiert ISLMission und ISLSaveable
- SLCore: USLMissionDef aus Modul 006 erweitern: Schritte, Bedingungen, Lohn
- SLCore: USLMissionStep (UObject, EditInlineNew) als Basis, 26 Ableitungen in SLStory
- USLMissionCondition, USLMissionCheckpoint
- SLEditor: USLMissionGraphView, USLMissionValidator
- Data Assets und Inhalte: DA_Mission_Test_01 bis _05, DL_Mission_Test
- Sendet SL.Event.Mission.StateChanged (FName, ESLMissionState) für Modul 088, 095, 096, 097
- Empfängt SL.Event.Character.Switched (FName) von Modul 040
- Empfängt SL.Event.Law.Arrested (FSLCrimeEvent) von Modul 067

5. ABLAUF
1. Definition als Graph aus Schritten mit Ausgängen Erfolg, Fehlschlag, Abbruch schreiben
2. Laufzeit: nur aktive Schritte rechnen, Rest wartet auf Ereignisse
3. Sicherungspunkte über Modul 004 mit Ort, Ausrüstung und Weltzustand
4. Weltänderung über Data Layer laden, am Ende zurücknehmen
5. Lohn auszahlen: Geld, Gegenstand, Beziehung, Freischaltung
6. Validator: unerreichbare Schritte, fehlende Ziele, Kreise ohne Ausgang
7. Mission.StateChanged bei jedem Wechsel senden
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[085] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > Data Asset > SLMissionDef: DA_Mission_Test_01
2. Schritte mit + hinzufügen: Drive To > Pick Up > Escape > Drive To
3. Zielpunkte als BP_MissionPoint setzen und per ID verbinden
4. SLEditor-Menü > Mission Graph öffnen und Pfade prüfen
5. PIE: sl.Mission.Start Test_01 und sl.Mission.SkipStep ausführen

7. ASSETS UND QUELLEN
- Keine Fremd-Assets. Texte über String Table ST_Missions.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,15 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Story.085.HappyPath: 5 Testmissionen automatisch spielen → 5-mal Succeeded
2. SL.Story.085.FailReason: jeden Baustein scheitern lassen → 26 Gründe mit max. 60 Zeichen
3. SL.Story.085.CheckpointLoad: nach Punkt 2 scheitern → Neustart in max. 5 s mit gleicher Ausrüstung
4. SL.Story.085.ValidatorLoop: Kreis ohne Ausgang bauen → Fehler nennt beide Schritte
5. SL.Story.085.LayerCleanup: Mission abbrechen → Data Layer entladen, Welt wie vorher
6. SL.Story.085.SaveMidStep: in Schritt 3 speichern und laden → Schritt 3 aktiv

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Ziel stirbt oder verschwindet, bevor der Schritt beginnt: Vorprüfung mit Ersatz.
- Spieler verlässt das Gebiet: Warnung ab 150 m, Scheitern ab 300 m, je Mission einstellbar.
- 2 Missionen brauchen dieselbe Person: Belegung zentral vergeben.

11. ABNAHME-CHECKLISTE
[ ] Ein Designer baut in 30 min eine neue Mission ohne Code
[ ] Alle 26 Bausteine einzeln getestet
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 085

##### ANFANG MODUL 086
MODUL 086: DIALOGE
Meilenstein M3 (Kernspiel) | Bereich SLStory | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Dialoge, die Haltung, Wissen und Unterbrechungen berücksichtigen und in jeder Sprache funktionieren.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 006 Datenmodell, 035 Gesichter, 085 Missionssystem
- Stellt bereit: ISLDialogue mit PlayLine(FName LineId, AActor* Speaker), StartConversation(FName)
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- Zeile startet max. 100 ms nach dem Auslöser
- 3 Arten: Gespräch mit Auswahl, Zuruf im Vorbeigehen, Rede während der Fahrt
- Max. 4 Antworten, Bedenkzeit 6 s einstellbar, Schweigen ist eine Antwort
- Unterbrechung durch Schuss oder Unfall, Wiederaufnahme mit Übergangssatz in 80 % der Fälle
- Zurufe wiederholen sich frühestens nach 25 min
- Untertitel: max. 2 Zeilen à 42 Zeichen, mind. 1,2 s sichtbar
- 2 Sprachen zum Start, Textlänge +35 % ohne Überlauf

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLStory/Public und Private | Inhalte: Content/SL/Story/086_Dialoge/
- USLDialogueSubsystem, implementiert ISLDialogue
- USLDialogueDef (USLDefinition): Knoten, Bedingungen, Wirkungen
- USLBarkSelector: Zuruf nach Lage, Charakter und Wiederholung
- USLSubtitleQueue
- Data Assets und Inhalte: DT_Lines (ID, Text, Sprecher, Ton, Gefühl), DA_Conversation_*, WBP_Choice, WBP_Subtitle
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Zeilen in String Tables mit fester ID verwalten, Text nie im Code
2. Gesprächsgraph mit Bedingungen aus Gedächtnis, Zeit, Geld und Entscheidungen
3. Auswahl zeigt Haltung als Wort, z. B. „Drohen“, plus volle Zeile
4. Zurufe nach Punkten wählen: Lage, Nähe, Charakter, zuletzt gehört
5. Unterbrechen und Fortsetzen mit Merkpunkt je Gespräch
6. Gesicht, Blick und Gestik aus Modul 035 je Zeile auslösen
7. Export und Import für Übersetzung und Tonaufnahme als CSV
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[086] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > Miscellaneous > String Table: ST_Dialogue_Test anlegen
2. DA_Conversation_Test: Knoten, Antworten und Bedingungen eintragen
3. Tools > Localization Dashboard: Ziel „Dialogue“, Kulturen de und en anlegen
4. PIE: sl.Dialogue.Start Test und sl.Dialogue.Interrupt ausführen

7. ASSETS UND QUELLEN
- Texte: eigene Bücher. Stimmen: Sprecher mit Vertrag, bis dahin stumme Platzhalter mit Zeitangabe.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 200 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Story.086.StartDelay: 100 Zeilen → max. 100 ms
2. SL.Story.086.BarkRepeat: 2 h durch die Stadt gehen → kein Zuruf doppelt in 25 min
3. SL.Story.086.ResumeShare: 100 Unterbrechungen → 80 % Wiederaufnahme, Abweichung max. 5 Punkte
4. SL.Story.086.SubtitleLimits: alle Zeilen in 2 Sprachen → max. 2 x 42 Zeichen, mind. 1,2 s
5. SL.Story.086.SilentChoice: 6 s nichts wählen → Knoten „Schweigen“ aktiv
6. SL.Story.086.MissingAudio: Tondatei fehlt → Untertitel läuft, Warnung im Log

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Sprecher geht weg: ab 8 m lauter rufen, ab 15 m beenden.
- Zwei Gespräche zugleich: Hauptgespräch senkt andere um 12 dB und sperrt Zurufe.
- Satire: Freigabeliste mit 2 Personen, keine geschützten Gruppen als Ziel.

11. ABNAHME-CHECKLISTE
[ ] 3 Testgespräche mit allen Antworten durchgespielt
[ ] Umschalten der Sprache ohne Neustart
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 086

##### ANFANG MODUL 087
MODUL 087: ZWISCHENSEQUENZEN
Meilenstein M3 (Kernspiel) | Bereich SLStory | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Zwischensequenzen in Echtzeit, die ohne Schnitt aus dem Spiel entstehen und dorthin zurückführen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 029 Kamera, 035 Gesichter, 085 Missionssystem, 086 Dialoge
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)
- Nutzt: ISLDialogue (Modul 086): PlayLine(FName LineId, AActor* Speaker), StartConversation(FName)
- Nutzt: ISLMission (Modul 085): StartMission(FName), GetState(FName) ESLMissionState
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool

3. FUNKTIONEN MIT MESSWERTEN
- Übergang aus dem Spiel in max. 0,5 s, kein schwarzes Bild
- Aktuelle Kleidung, Wunden, Wetter und Auto erscheinen zu 100 %
- 60 FPS auf dem Zielsystem, Mittel max. 16,6 ms
- Überspringen nach 1 s Halten, Weiterspiel in max. 2 s
- Max. 3 Strand-Frisuren, Schärfentiefe mit Blende f/2,0 bis f/8
- Start- und Endposition weichen max. 5 cm vom Spiel ab
- Animation max. 0,20 ms zusätzlich

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLStory/Public und Private | Inhalte: Content/SL/Story/087_Zwischensequenzen/
- USLCinematicSubsystem: Start, Ende, Überspringen
- USLCinematicBinding: ersetzt Platzhalter durch echte Figuren
- ASLCinematicStage: Ort, Zellen, Data Layer
- Data Assets und Inhalte: LS_Test_01, LS_Act1_Opening, DA_Cinematic_*, BP_CineRig
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Ablauf schreiben: vorladen, sperren, binden, abspielen, freigeben
2. Figuren über Bindings zur Laufzeit in die Level Sequence einsetzen
3. Kamera von ISLCameraDirector zu Cine Camera und zurück blenden
4. Überspringen: Endzustand direkt setzen, Ereignisse trotzdem senden
5. Umgebung schützen: Verkehr und Bewohner im Radius von 30 m umleiten
6. Untertitel und Ton über Modul 086 mit Zeitleiste verbinden
7. Auswahl mitten in der Szene über Pausenpunkt ermöglichen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[087] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Cinematics > Add Level Sequence: LS_Test_01 anlegen
2. + Track > Actor to Sequencer: Mara als Possessable, Binding-Tag „Lead“ setzen
3. + Track > Camera Cut Track, Cine Camera Actor hinzufügen, Brennweite 35 mm
4. Start- und Endpose mit Match With This Bone In Previous Clip angleichen
5. PIE: sl.Cine.Play Test_01 und während der Szene Leertaste halten

7. ASSETS UND QUELLEN
- Bewegung und Mimik: eigene Aufnahmen mit schriftlicher Einwilligung
- Requisiten: Fab oder eigene Modelle
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 021 und 036 enthalten
- CPU: 0,20 ms (Animation)
- VRAM: in Modul 025 enthalten | RAM: max. 200 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Story.087.EnterBlend: 20 Starts aus Lauf und Stand → max. 0,5 s, 0 schwarze Frames
2. SL.Story.087.OutfitMatch: 10 Outfits → Szene zeigt 10-mal die aktuelle Kleidung
3. SL.Story.087.SkipState: überspringen und normal ansehen → gleicher Weltzustand
4. SL.Story.087.EndPosition: Ende prüfen → max. 5 cm Abweichung
5. SL.Story.087.FrameTime: 3 Szenen messen → Mittel max. 16,6 ms, 99. Perzentil max. 20 ms
6. SL.Story.087.PauseResume: mitten in der Szene pausieren → Ton und Bild laufen synchron weiter

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Spieler ist gesucht: Szene verschieben oder Fahndung vorher auflösen.
- Eigenes Auto steht am Drehort: in Lücke versetzen, Schaden behalten.
- Kleidung mit Kapuze verdeckt Gesicht: Kameraposition je Szene prüfen.

11. ABNAHME-CHECKLISTE
[ ] Eröffnungsszene bei Tag, Nacht und Regen angesehen
[ ] Überspringen an 5 Stellen ohne Fehler
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 087

##### ANFANG MODUL 089
MODUL 089: HAUPTMISSIONEN
Meilenstein M3 (Kernspiel) | Bereich SLStory | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Schreibe und baue die Hauptmissionen, zuerst 3 spielbare für M3, dann den Plan für alle 80.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 063 Fahndungsstufen, 074 Gegner-KI, 075 Treffer und Heilung, 085 Missionssystem, 086 Dialoge, 087 Zwischensequenzen
- Nutzt: ISLMission (Modul 085): StartMission(FName), GetState(FName) ESLMissionState
- Nutzt: ISLDialogue (Modul 086): PlayLine(FName LineId, AActor* Speaker), StartConversation(FName)
- Nutzt: ISLWanted (Modul 063): GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- M3: 3 Missionen mit je 12 bis 18 min Spielzeit
- Plan: 80 Missionen in 5 Akten mit 14, 16, 18, 18 und 14
- Je Mission mind. 2 Lösungswege, 3 Sicherungspunkte, 1 optionales Ziel
- Figuren: jede der 4 führt mind. 15 Missionen, 20 gemeinsam
- Abwechslung: gleicher Ablauf frühestens nach 5 Missionen
- Abschlussquote im Test mind. 85 % beim ersten oder zweiten Versuch
- Lohn nach DA_EconomyBalance, Abweichung max. 10 %

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLStory/Public und Private | Inhalte: Content/SL/Story/089_Hauptmissionen/
- 3 USLMissionDef-Assets mit Schritten aus Modul 085
- USLStoryArcDef (USLDefinition): Akt, Reihenfolge, Voraussetzungen
- Docs/Story/Missionsplan.csv mit 80 Zeilen
- Data Assets und Inhalte: DA_Mission_A1_01 „Trockener Hahn“, DA_Mission_A1_02 „Nachtlieferung“, DA_Mission_A1_03 „Sauberes Wasser“
- Data Assets und Inhalte: LS_A1_01_Intro bis LS_A1_03_Outro, DL_Mission_A1_01 bis _03
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Missionsplan als Tabelle schreiben: Nummer, Akt, Figur, Ort, Ziel, Wendung, Lösungswege, Freischaltung
2. „Trockener Hahn“ bauen: Mara fährt einen Tankwagen, Laufen, Fahren, erste Entscheidung, 12 min
3. „Nachtlieferung“ bauen: Einbruch ins Klarwerk-Lager, leise oder mit Ablenkung, Flucht Stufe 2, 15 min
4. „Sauberes Wasser“ bauen: Konvoi, Verfolgung und Kampf, Rettung einer Zeugin, 18 min
5. Dialoge, Szenen und Zurufe mit Modul 086 und 087 einbauen
6. Durchläufe mit 10 Testern messen: Zeit, Tode, Abbruchpunkte
7. Vorlage für die übrigen 77 Missionen aus den Erfahrungen ableiten
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[089] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_Mission_A1_01 öffnen, Schritte und Sicherungspunkte eintragen
2. BP_MissionPoint an Hafen, Tankstelle und Lager setzen
3. DL_Mission_A1_02: Wachen, Licht und Kisten auf den Data Layer legen
4. World Partition Editor: Missionsort markieren und Zellen laden
5. PIE: sl.Mission.Start A1_01, komplett durchspielen

7. ASSETS UND QUELLEN
- Drehbuch und Figuren: eigene Texte
- Stimmen und Musik: mit Vertrag, vorher Platzhalter
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: im Budget von Modul 085 enthalten
- VRAM: kein eigener Bedarf | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Story.089.AutoPlay: 3 Missionen je 20-mal automatisch → 100 % Abschluss ohne Hänger
2. SL.Story.089.TwoWays: je Mission beide Wege → beide erreichen Succeeded
3. SL.Story.089.Duration: 10 Tester → 12 bis 18 min, Abweichung max. 20 %
4. SL.Story.089.Checkpoints: an jedem Punkt scheitern → Neustart in max. 5 s, max. 3 min Verlust
5. SL.Story.089.PlanValid: Missionsplan.csv prüfen → 80 Zeilen, Summen je Akt 14, 16, 18, 18, 14
6. SL.Story.089.RewardPlan: Lohn gegen DA_EconomyBalance → Abweichung max. 10 %

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Spieler kommt mit zerstörtem Auto oder ohne Geld: jede Mission muss lösbar bleiben.
- Zufälliges Wetter macht Mission unlösbar: Wetter für kritische Abschnitte anfordern.
- Wichtige Personen dürfen nicht vor ihrer Mission sterben: Schutz bis zum Ende des Akts.

11. ABNAHME-CHECKLISTE
[ ] M3 ist von Mission 1 bis 3 am Stück spielbar
[ ] Handlung ist ohne Vorwissen verständlich
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 089

##### ANFANG MODUL 095
MODUL 095: SPRACHE UND DYNAMISCHE MUSIK
Meilenstein M3 (Kernspiel) | Bereich SLAudio | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine Tonregie, in der Sprache immer verständlich ist und Musik ohne Schnitt dem Geschehen folgt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 086 Dialoge, 092 Umgebung und Raumklang
- Nutzt: ISLDialogue (Modul 086): PlayLine(FName LineId, AActor* Speaker), StartConversation(FName)
- Nutzt: ISLWanted (Modul 063): GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLMission (Modul 085): StartMission(FName), GetState(FName) ESLMissionState

3. FUNKTIONEN MIT MESSWERTEN
- Sprache mind. 9 dB über Umgebung, Absenkung anderer Busse in 80 ms
- Musik mit 5 Intensitäten, Wechsel auf dem nächsten Takt, max. 2,5 s
- 8 Zustände: Ruhe, Erkunden, Spannung, Verfolgung, Kampf, Trauer, Sieg, Stille
- Mind. 35 % der Spielzeit ohne Musik
- 60 min eigene Musik in Spuren, für M3 mindestens 15 min
- Funk- und Telefonstimme: Band 300 bis 3.400 Hz
- Kosten max. 0,10 ms, Speicher max. 250 MB

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAudio/Public und Private | Inhalte: Content/SL/Audio/095_Sprache-und-dynamische-Musik/
- USLMusicDirector (UGameInstanceSubsystem): Zustand, Intensität, Takt
- USLVoiceSubsystem: Warteschlange, Priorität, Filter
- USLMusicCueDef (USLDefinition): Spuren, Tempo, Takt, Übergänge
- Data Assets und Inhalte: MS_MusicPlayer, DA_MusicCue_* (12), SMX_Voice, SMX_Music, DA_DuckingRules
- Empfängt SL.Event.Wanted.LevelChanged (int32 Level) von Modul 063
- Empfängt SL.Event.Mission.StateChanged (FName, ESLMissionState) von Modul 085

5. ABLAUF
1. Takt mit Quartz führen: Quartz Clock je Musikstück
2. Musik als 4 bis 6 Spuren aufbauen, Lautstärke je Intensität steuern
3. Zustand aus Fahndung, Kampf und Mission ableiten, Mindestdauer 12 s
4. Absenkung mit Sidechain auf Submixen einrichten
5. Sprachwarteschlange: Mission vor Funk vor Zuruf
6. Stille bewusst setzen: nach Höhepunkten 20 bis 60 s
7. Radio aus Modul 094 hat Vorrang vor Filmmusik im Auto, außer in Missionen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[095] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. MS_MusicPlayer: 6 Wave Player mit gleichem Startsignal, Gain je Intensität
2. SMX_Music > Submix Effect Chain > Dynamics Processor, Key Source SMX_Voice
3. DA_MusicCue_Pursuit: 128 BPM, 4/4, Übergang „NextBar“
4. PIE: sl.Music.State Pursuit und sl.Music.Intensity 4 ausführen

7. ASSETS UND QUELLEN
- Musik: eigene Kompositionen oder Auftragswerke mit vollen Rechten
- Stimmen: Sprecher mit Vertrag, keine nachgeahmten realen Stimmen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (UI und Audio)
- VRAM: kein eigener Bedarf | RAM: max. 250 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Audio.095.BarSync: 50 Wechsel → Einsatz auf Taktanfang, Fehler max. 10 ms
2. SL.Audio.095.DuckTime: Sprachzeile starten → Musik -9 dB in 80 ms, Rückkehr in 600 ms
3. SL.Audio.095.VoicePriority: Zuruf und Missionszeile zugleich → Missionszeile zuerst
4. SL.Audio.095.SilenceShare: 60 min freies Spiel → mind. 35 % ohne Musik
5. SL.Audio.095.StateHold: Fahndung wechselt 5-mal in 10 s → max. 1 Musikwechsel
6. SL.Audio.095.Cost: Kampf mit 6 Spuren → max. 0,10 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Pausemenü: Takt anhalten, sonst laufen Spuren auseinander.
- Zeitlupe: Musik nicht verlangsamen, nur filtern.
- Zwei Sprecher zugleich: Untertitel mit Namen kennzeichnen.

11. ABNAHME-CHECKLISTE
[ ] Verständlichkeit: 10 Testhörer schreiben 95 % der Wörter richtig mit
[ ] Kein hörbarer Schnitt in 30 min Spiel
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 095

##### ANFANG MODUL 096
MODUL 096: HANDY
Meilenstein M3 (Kernspiel) | Bereich SLUI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue ein Handy als zentrales Werkzeug für Kontakte, Aufträge, Karte, Kamera und Geld.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 003 Eingabe, 077 Geld, 085 Missionssystem, 097 Karte und HUD
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Nutzt: ISLMission (Modul 085): StartMission(FName), GetState(FName) ESLMissionState
- Nutzt: ISLDialogue (Modul 086): PlayLine(FName LineId, AActor* Speaker), StartConversation(FName)

3. FUNKTIONEN MIT MESSWERTEN
- Öffnen in 0,25 s, Figur hält es sichtbar in der Hand
- 9 Apps: Anrufe, Nachrichten, Karte, Aufträge, Bank, Kamera, Netz, Einstellungen, Notruf
- Gehen mit max. 1,8 m/s während der Nutzung, im Auto nur Freisprechen
- Nachrichten: Verlauf von 200 je Kontakt, 60 Kontakte
- Kamera: Foto in max. 0,2 s, 200 Bilder im Speicher, je max. 500 KB
- Akku 48 Spielstunden, Funklöcher in 6 Gebieten
- Kosten max. 0,10 ms, Bildschirm mit 30 Hz

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLUI/Public und Private | Inhalte: Content/SL/UI/096_Handy/
- USLPhoneSubsystem: Apps, Zustand, Akku, Empfang
- USLPhoneApp (UCommonActivatableWidget) und 9 Ableitungen
- USLPhoneMeshComponent: zeigt Oberfläche auf dem Modell
- USLContactDef (USLDefinition)
- Data Assets und Inhalte: WBP_Phone_*, DA_Contact_* (60), DA_PhoneTheme_* (4), AM_Phone_* (8)
- Empfängt SL.Event.Character.Switched (FName) von Modul 040
- Empfängt SL.Event.Money.Changed (FSLMoneyPayload) von Modul 077
- Empfängt SL.Event.Mission.StateChanged (FName, ESLMissionState) von Modul 085

5. ABLAUF
1. Rahmen mit App-Stapel, Zurück und Benachrichtigungen schreiben
2. Oberfläche in Render Target zeichnen und auf das Modell legen, Vollbild wahlweise
3. Anrufe und Nachrichten aus Missionen und Bewohnern verbinden
4. Karte aus Modul 097 als App wiederverwenden
5. Bank zeigt Verlauf aus Modul 077
6. Kamera mit Zoom, Selbstbild und Fotozielen für Missionen
7. Modul 082 hängt später die Börse als 10. App ein: Registrierung per Data Asset
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[096] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. WBP_Phone_Home: 3 x 3 Symbole, Navigation mit Pfeilen und Stick prüfen
2. SM_Phone: Materialslot „Screen“ mit M_PhoneScreen belegen
3. Socket Hand_R_Phone am Skelett anlegen und ausrichten
4. PIE: sl.Phone.Message Teo „Test“ ausführen, Benachrichtigung prüfen

7. ASSETS UND QUELLEN
- Handymodell, Symbole, Klingeltöne: eigene Entwürfe ohne Ähnlichkeit zu Marken
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 097 enthalten
- CPU: 0,10 ms (UI und Audio)
- VRAM: in Modul 097 enthalten | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.UI.096.OpenTime: 30-mal öffnen → 0,25 s, Abweichung max. 5 %
2. SL.UI.096.AllAppsGamepad: 9 Apps mit Gamepad → jede Funktion erreichbar
3. SL.UI.096.PhotoTarget: Missionsziel zu 60 und 30 % im Bild → erkannt und nicht erkannt
4. SL.UI.096.MessageOrder: 50 Nachrichten durcheinander → sortiert nach Spielzeit
5. SL.UI.096.DeadBattery: Akku 0 → nur Notruf möglich, Laden im Auto
6. SL.UI.096.Cost: Handy offen in der Stadt → max. 0,10 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Missionsanruf im Funkloch: beim nächsten Empfang zustellen.
- Handy im Kampf: automatisch wegstecken in 0,2 s.
- Fotos enthalten keine Debug-Texte und kein HUD.

11. ABNAHME-CHECKLISTE
[ ] Alle 9 Apps 10 min benutzt
[ ] Aufträge lassen sich komplett über das Handy verfolgen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 096

##### ANFANG MODUL 012
MODUL 012: STADTGENERATOR
Meilenstein M4 (Erste Metropole) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Erzeuge Port Halden mit einem Stadtgenerator, der Viertel nach Regeln baut und Handarbeit respektiert.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 010 World Partition, 011 Straßennetz, 013 Gebäude, 015 Vegetation
- Nutzt: ISLRoadGraph (Modul 011): GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool

3. FUNKTIONEN MIT MESSWERTEN
- 12 km² Stadt mit 9 Vierteln, 160 Blöcken und ca. 2.400 Gebäuden
- Neubau eines Blocks im Editor max. 8 s, der ganzen Stadt max. 40 min
- Gleicher Zufallswert ergibt 100 % gleiche Stadt
- Handgebaute Orte: mind. 60, werden nie überschrieben
- Bauhöhe: Altstadt 3 bis 5 Geschosse, Zentrum 12 bis 48, Hafen 1 bis 3
- Gleiche Gebäudevariante frühestens nach 120 m, je Block mind. 4 Nutzungen in Mischgebieten
- Laufzeit nutzt nur fertige Zellen: Streaming max. 0,10 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/012_Stadtgenerator/
- SLEditor: USLCityGenerator, USLLotSplitter, USLDistrictRules
- ASLCityBlock: Ergebnis je Block mit Zufallswert und Sperren
- USLDistrictDef (USLDefinition): Höhe, Stil, Nutzung, Dichte, Einkommen
- Data Assets und Inhalte: DA_District_* (9), PCG_Block, PCG_Sidewalk, PCG_Rooftop, DA_CityPlan_PortHalden
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Blöcke aus geschlossenen Straßenringen des Netzes bestimmen
2. Blöcke in Grundstücke von 12 bis 60 m Breite teilen, Zufahrt zur Straße prüfen
3. Gebäude nach Viertelregeln wählen und mit USLBuildingDef aus Modul 013 aufbauen
4. Gehwegmöbel, Dachaufbauten, Schilder und Müll mit PCG streuen
5. Handarbeit über Sperr-Volumen schützen
6. Ergebnis als Actors je Zelle mit HLOD speichern
7. Adressen vergeben: Straße, Hausnummer, Nutzung für Modul 052 und 080
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[012] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. PCG Volume je Viertel ziehen, DA_District zuweisen
2. SLEditor-Menü > City Generator: Viertel wählen, Zufallswert eintragen, „Generate“ klicken
3. BP_LockVolume über den Hafenplatz legen, neu erzeugen, Handarbeit prüfen
4. Build > World Partition > Build HLODs für das Viertel starten
5. Flug über die Stadt mit sl.Teleport Altstadt und Kamera in 200 m Höhe

7. ASSETS UND QUELLEN
- Gebäudeteile aus Modul 013, je Viertelstil 40 weitere Teile von Fab oder eigene
- Straßenschilder und Läden: eigene Namen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 013 enthalten
- CPU: 0,10 ms (Streaming)
- VRAM: in Modul 013 enthalten | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.012.Deterministic: Viertel 2-mal mit gleichem Wert bauen → identische Actor-Liste
2. SL.World.012.LockKept: 10 gesperrte Orte, Stadt neu bauen → 10 unverändert
3. SL.World.012.RoadAccess: alle Grundstücke prüfen → 100 % mit Zugang zur Straße
4. SL.World.012.RepeatDistance: gleiche Varianten messen → mind. 120 m Abstand
5. SL.World.012.HeightRules: je Viertel 50 Gebäude → alle innerhalb der Regeln
6. SL.World.012.CellBudget: dichteste Zelle prüfen → max. 60 MB

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Spitze Blöcke unter 40 Grad: Platz oder Park statt Gebäude.
- Hanglage: Sockel bis 2,5 m Höhe, darüber Terrassen.
- Neuerzeugung ändert Adressen: Kennung an Lage binden, nicht an Reihenfolge.

11. ABNAHME-CHECKLISTE
[ ] 20 min Fahrt durch alle 9 Viertel, jedes ist wiedererkennbar
[ ] Tester finden 20 von 20 zufälligen Adressen über die Karte
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 012

##### ANFANG MODUL 014
MODUL 014: INNENRÄUME
Meilenstein M4 (Erste Metropole) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Mache Gebäude ohne Ladebildschirm betretbar, mit Räumen, Türen, Licht und nutzbaren Dingen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 010 World Partition, 013 Gebäude, 021 Beleuchtung
- Stellt bereit: ISLInteractable mit CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- Port Halden: 220 betretbare Innenräume aus 45 Grundrissen
- Tür auf bis Raum vollständig: max. 0,8 s, Vorladen ab 35 m
- Max. 4 Innenräume zugleich geladen, je max. 120 MB
- Übergang außen zu innen ohne Helligkeitssprung, Belichtung in 1 s
- Türen: 5 Arten, Öffnen in 0,6 s, Schloss mit Zustand
- 30 % der Gegenstände bewegbar, 15 % nutzbar
- Budget: Geometrie 0,20 ms, Lumen 0,20 ms, Streaming 0,20 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/014_Innenraeume/
- ASLInterior: Grundriss, Räume, Zustand, implementiert ISLSaveable
- ASLDoor, implementiert ISLInteractable
- USLRoomSubsystem: Raum der Kamera, sichtbare Nachbarräume
- USLInteriorDef (USLDefinition), USLFurnishingRules
- Data Assets und Inhalte: DA_Interior_* (45), PCG_Furnish_Flat, _Shop, _Office, BP_Door_* (5)
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Innenräume als Level Instances im 32-m-Raster bauen
2. Türzustände schreiben: zu, offen, verschlossen, aufgebrochen, blockiert
3. Raumgraph anlegen: Raum, Portal, sichtbare Räume
4. Einrichtung mit PCG aus Einkommen, Beruf und Zufallswert erzeugen
5. Licht: Lampen schaltbar, Fensterlicht über Lumen, dünne Wände mind. 10 cm
6. Zustand veränderter Dinge speichern: max. 200 je Innenraum, 14 Spieltage
7. NavMesh und Wege an Straße anbinden
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[014] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Level Instance anlegen: Actors wählen > Rechtsklick > Level > Create Level Instance
2. BP_Door_Wood in die Öffnung setzen, Drehpunkt an der Angel prüfen
3. BP_RoomVolume je Zimmer aufziehen und Portale verbinden
4. PCG_Furnish_Flat zuweisen, Zufallswert ändern, Laufwege von 80 cm prüfen
5. PIE: sl.Room.Debug 1 zeigt Raum, Portale und geladene Zellen

7. ASSETS UND QUELLEN
- Möbel: Fab und Megascans, ca. 400 Modelle
- Bilder, Bücher, Verpackungen: eigene Gestaltung
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,20 ms (Geometrie) + 0,20 ms (Lumen)
- CPU: 0,20 ms (Streaming)
- VRAM: in Modul 013 enthalten | RAM: max. 400 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.014.LoadTime: 50 Türen öffnen → Raum fertig in max. 0,8 s
2. SL.World.014.MaxLoaded: Straße mit 20 Innenräumen entlanggehen → nie mehr als 4 geladen
3. SL.World.014.WalkWidth: alle 45 Grundrisse → Laufwege mind. 80 cm
4. SL.World.014.DoorBlocked: Auto vor der Tür → öffnet bis zum Kontakt, klemmt nichts ein
5. SL.World.014.StatePersist: 10 Dinge verschieben, 5 Spieltage warten → unverändert
6. SL.World.014.LightLeak: mittags in fensterlosem Raum messen → max. 1 lx

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Fensterblick von außen: Interior-Mapping gegen echten Raum bei 12 m tauschen.
- Tür halb offen beim Entladen: Zustand auf offen oder zu runden.
- Bewohner im Raum beim Entladen: Position im Datenmodell weiterführen.

11. ABNAHME-CHECKLISTE
[ ] 20 Gebäude besucht, kein Ladebild
[ ] Jeder Raum lässt auf seine Bewohner schließen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 014

##### ANFANG MODUL 020
MODUL 020: ZERSTÖRUNG
Meilenstein M4 (Erste Metropole) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Objekte und Gebäudeteile nach Material brechen, mit bleibenden Spuren und festem Budget.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 013 Gebäude, 028 Partikel
- Stellt bereit: ISLDamageable mit ApplyHit(const FSLHitInfo&)
- Nutzt: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool

3. FUNKTIONEN MIT MESSWERTEN
- 7 Materialien mit Festigkeit: Glas 1, Holz 4, Gips 3, Ziegel 9, Beton 16, Metall 12, Keramik 2
- 180 zerstörbare Objektarten, tragende Wände bleiben stehen
- Max. 600 aktive Bruchstücke, max. 0,40 ms Physik
- Bruch sichtbar 1 Frame nach dem Treffer
- Bruchstücke unter 15 cm verschwinden nach 12 s, große bleiben 2 Spieltage
- Reparatur durch die Stadt nach 3 Spieltagen
- Laternen, Zäune und Hydranten brechen ab 25, 15 und 40 km/h

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/020_Zerstoerung/
- USLDestructionSubsystem: Budget, Speicher, Reparatur
- ASLBreakable (nutzt UGeometryCollectionComponent), implementiert ISLDamageable
- USLMaterialStrengthDef (USLDefinition)
- Data Assets und Inhalte: GC_Window_*, GC_Fence_*, GC_Wall_*, DA_Strength_* (7), NS_Debris_*
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Heile Objekte als Static Mesh halten, erst beim Bruch auf Geometry Collection wechseln
2. Schaden in Bruchenergie umrechnen, Schwellen je Material
3. Bruch in 2 bis 3 Ebenen vorbereiten, max. 120 Teile je Objekt
4. Budget: älteste und fernste Teile zuerst schlafen legen oder entfernen
5. Deckung, Lichter und NavMesh nach Bruch aktualisieren
6. Zustand als Bitfeld je Objekt speichern
7. Reparaturtrupp als sichtbares Ereignis oder Reparatur außer Sicht
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[020] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Modus Fracture öffnen (Umschalt+6), Fensterscheibe wählen > New > Geometry Collection
2. Fracture > Radial für Glas, Uniform für Beton, Cluster in 2 Ebenen
3. Damage Threshold je Ebene eintragen, z. B. 50, 20, 5
4. L_Test_020: je Material 3 Wände, sl.Damage.Hit 100 am Fadenkreuz
5. Chaos Visual Debugger öffnen und Teilezahl prüfen

7. ASSETS UND QUELLEN
- Innenmaterialien für Bruchflächen: Megascans, 1K
- Bruchklänge je Material: eigene Aufnahme oder Fab
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,10 ms (Geometrie)
- CPU: 0,40 ms (Physik)
- VRAM: in Modul 013 enthalten | RAM: max. 200 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.020.StrengthOrder: gleicher Schlag auf 7 Materialien → Bruch in Reihenfolge der Festigkeit
2. SL.World.020.PieceCap: 40 Objekte zugleich zerstören → max. 600 aktive Teile, max. 0,40 ms
3. SL.World.020.LampSpeed: Laterne mit 20 und 30 km/h → steht und fällt
4. SL.World.020.Persist: Zelle verlassen und nach 1 Spieltag zurück → Schaden noch da
5. SL.World.020.RepairTime: 3 Spieltage warten → heil
6. SL.World.020.NavUpdate: Zaun zerstören → Bewohner nutzen die Lücke nach max. 2 s

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Teile fliegen durch den Boden: Mindestgröße 5 cm und Bewegungsprüfung (CCD) für große Teile.
- Bruch beim Laden: Geometry Collections schlafend starten.
- Zerstörte Missionsorte: Schutzkennzeichen für wichtige Objekte.

11. ABNAHME-CHECKLISTE
[ ] Verfolgung durch Zäune und Marktstände bleibt im Budget
[ ] Bruchbild passt bei allen 7 Materialien
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 020

##### ANFANG MODUL 024
MODUL 024: WASSER
Meilenstein M4 (Erste Metropole) | Bereich SLRender | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Meer, Flüsse und Becken mit Wellen, Strömung und Auftrieb, die zu Wind und Wetter passen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 009 Terrain, 022 Himmel und Wolken, 023 Wetter, 025 Materialien
- Stellt bereit: ISLWaterQuery mit GetWaterHeight(FVector) float, GetFlow(FVector) FVector, SetTideOffset(float Cm)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState

3. FUNKTIONEN MIT MESSWERTEN
- Wellenhöhe nach Wind: 2 m/s 0,2 m, 7 m/s 0,8 m, 18 m/s 3,5 m
- Bild und Abfrage der Wasserhöhe weichen max. 5 cm ab
- Höhenabfrage max. 2 µs je Punkt, 500 Punkte je Frame
- Auftrieb: Körper 80 kg schwimmt zu 90 % eingetaucht, Autos sinken in 25 bis 60 s
- Strömung in Flüssen 0,3 bis 2,5 m/s
- Brandung und Schaum ab 1,2 m Tiefe, nasser Sand 2 m breit
- Kosten: Material 0,40 ms, Physik 0,10 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLRender/Public und Private | Inhalte: Content/SL/Render/024_Wasser/
- USLWaterSubsystem (UWorldSubsystem), implementiert ISLWaterQuery: Höhe, Strömung, Gezeitenversatz
- USLWaveMath: 16 Gerstner-Wellen (reine Funktionen, gleich im Material)
- USLBuoyancyComponent: 4 bis 24 Auftriebspunkte
- ASLWaterBody: Meer, Fluss, See, Becken
- Data Assets und Inhalte: M_Water, DA_Wave_Calm, _Rain, _Storm, NS_Splash, NS_Foam
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Water-Plugin prüfen und entscheiden: nutzen oder eigene Fläche mit Clipmap [PRÜFEN: Status in 5.9]
2. Wellenfunktion in C++ und HLSL mit gleichen Konstanten schreiben
3. Material mit Absorption, Streuung, Schaum und Brechung bauen
4. Auftrieb mit Widerstand und Drehung je Punkt rechnen
5. Wellen über 60 s an neuen Wind anpassen
6. Wassertiefe an ISLSurfaceQuery melden: Fahrzeug bremst ab 20 cm, Motor aus ab 70 cm
7. Uferzone: Wellen brechen nach Tiefe, Sand wird nass
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[024] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_WaterBody_Ocean in L_Veyara setzen, Höhe 0 m, Bereich auf Küste beschränken
2. Flusslauf als Spline ziehen, Breite und Strömung je Punkt eintragen
3. M_Water: Absorption für Hafen grün, für offenes Meer blau einstellen
4. PIE: sl.Water.Debug 1 zeigt Höhenpunkte, sl.Weather.Set Thunderstorm 10 testet Sturm

7. ASSETS UND QUELLEN
- Schaum- und Normaltexturen: eigene Erstellung oder Megascans
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: 0,40 ms (Materialien)
- CPU: 0,10 ms (Physik)
- VRAM: in Modul 025 enthalten | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Render.024.HeightMatch: 200 Punkte Bild gegen Abfrage → max. 5 cm
2. SL.Render.024.WaveByWind: 3 Windstärken → 0,2, 0,8 und 3,5 m, Abweichung max. 10 %
3. SL.Render.024.BodyFloat: 80-kg-Körper → 90 % eingetaucht, Abweichung max. 3 Punkte
4. SL.Render.024.CarSink: 10 Autos ins Wasser → sinken in 25 bis 60 s
5. SL.Render.024.DeepDrive: 60 und 80 cm Wassertiefe → fährt und Motor aus
6. SL.Render.024.Cost: Sturm mit 6 Booten → max. 0,40 ms GPU und 0,10 ms CPU

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Wasser in Booten und Kellern: Sperrvolumen für die Wasserfläche nutzen.
- Zeitlupe und Pause: Wellenzeit an Weltzeit binden.
- Kamera an der Wasserlinie: Linie mit 1 cm Übergang statt Flackern zeichnen.

11. ABNAHME-CHECKLISTE
[ ] Meer bei Ruhe, Regen und Sturm aus 1 m und 200 m Höhe geprüft
[ ] Kein Unterschied zwischen sichtbarer Welle und Bootslage
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 024

##### ANFANG MODUL 032
MODUL 032: KLETTERN
Meilenstein M4 (Erste Metropole) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass die Figur über, unter und an fast allem klettern, was ein trainierter Mensch schaffen könnte.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 031 Laufen, 034 Motion Matching, 039 Fitness und Fähigkeiten
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- 8 Bewegungen: Übersteigen, Aufstützen, Hochziehen, Hangeln, Leiter, Rohr, Sprung zur Kante, Hinabrutschen
- Höhen: Übersteigen bis 1,2 m, Hochziehen bis 2,4 m, Sprung bis 3,0 m Weite
- Erkennung in max. 0,03 ms, ohne Markierung im Level, Treffer 95 %
- Handabstand zur Kante max. 2 cm
- Ausdauer: Hängen 4 je s, Hochziehen 12, Hangeln 6 je m
- Nasse Flächen: Rutschen ab 60 % Nässe, Ausdauer +40 %
- Kosten max. 0,05 ms Animation

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/032_Klettern/
- USLTraversalComponent: Suche, Auswahl, Ablauf
- USLTraversalQuery: Kante, Tiefe, Platz oben (reine Logik)
- Bewegungsmodi Climb und Ladder in USLCharacterMovement
- FSLTraversalCandidate
- Data Assets und Inhalte: DA_TraversalSettings, AM_Traverse_* (32), CHT_Traversal
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Suche mit Kapsel nach vorn, Strahl von oben und Platzprüfung schreiben
2. Kandidaten bewerten: Höhe, Winkel, Tempo, Eingabe
3. Animation über Chooser wählen und mit Motion Warping an die Kante ziehen
4. Hangeln und Ecken mit Hand-IK bauen
5. Leitern und Rohre als Spline mit Sprossenabstand 30 cm
6. Loslassen, Absturz und Festhalten im letzten Moment (Fenster 0,4 s)
7. Ausdauer und Nässe anbinden
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[032] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. AM_Traverse_Vault > Notify State > Motion Warping: Ziele FrontLedge und BackFloor setzen
2. L_Test_032: Kisten von 0,4 bis 3,0 m, Mauer, Leiter, Rohr aufbauen
3. DA_TraversalSettings: Grenzen je Bewegung eintragen
4. PIE: sl.Traversal.Debug 1 zeigt Kanten und Ablehnungsgrund

7. ASSETS UND QUELLEN
- Animationen: Game Animation Sample über Fab, dazu eigene Kletteraufnahmen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Animation)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.032.HeightTable: 13 Kisten von 0,4 bis 3,0 m → richtige Bewegung je Höhe
2. SL.Character.032.DetectRate: 200 Kanten in der Stadt → 95 % richtig
3. SL.Character.032.HandGap: 200 Griffe → max. 2 cm in 95 % der Fälle
4. SL.Character.032.WetSlip: Nässe 50 und 70 % → hält und rutscht
5. SL.Character.032.NoSpace: Kante mit 60 cm Deckenhöhe → Hochziehen abgelehnt
6. SL.Character.032.StaminaHang: mit 100 Ausdauer hängen → Absturz nach 25 s, Abweichung max. 5 %

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Ungewolltes Klettern beim Rennen an Autos: Eingabe Springen verlangen.
- Bewegte Ziele: bis 1 m/s mitführen, sonst ablehnen.
- Dünne Zäune: Übersteigen erlauben, Stehen darauf nicht.

11. ABNAHME-CHECKLISTE
[ ] 15 Dächer in Port Halden ohne Hilfsmittel erreicht
[ ] Keine Figur steckt nach 30 min Klettern fest
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 032

##### ANFANG MODUL 033
MODUL 033: SCHWIMMEN UND TAUCHEN
Meilenstein M4 (Erste Metropole) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Schwimmen und Tauchen mit Luft, Kälte, Strömung und fließenden Übergängen zum Land.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 024 Wasser, 031 Laufen, 034 Motion Matching, 039 Fitness und Fähigkeiten
- Nutzt: ISLWaterQuery (Modul 024): GetWaterHeight(FVector) float, GetFlow(FVector) FVector, SetTideOffset(float Cm)
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- Tempo: ruhig 0,9 m/s, schnell 1,7 m/s, Tauchen 1,2 m/s, mit Flossen +45 %
- Luft 45 s, mit Flasche 12 min, Warnung bei 25 %
- Tiefe: ohne Ausrüstung 15 m, mit Flasche 60 m
- Kälte: unter 14 Grad Wasser -1 Ausdauer je 2 s
- Übergang waten ab 0,9 m, schwimmen ab 1,3 m Wassertiefe, in 0,4 s
- Ausstieg an Kanten bis 0,8 m über Wasser
- Kosten max. 0,05 ms Animation

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/033_Schwimmen-und-Tauchen/
- USLSwimComponent: Zustand, Luft, Kälte, Ausrüstung
- Bewegungsmodi SwimSurface und Dive in USLCharacterMovement
- USLUnderwaterView: Nebel, Farbe, Ton
- Data Assets und Inhalte: DA_SwimSettings, PSD_Swim, PSD_Dive, DA_Item_Tank, DA_Item_Fins, WBP_Air
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Zustände Land, Waten, Oberfläche, Tauchen mit Hysterese 10 cm schreiben
2. Körper folgt der Welle aus Modul 024, Kopf bleibt über Wasser
3. Tauchen in 3 Achsen steuern, Auftauchen ohne Eingabe mit 0,4 m/s
4. Luft über Gameplay Effects, bei 0 verliert die Figur 10 Gesundheit je s
5. Sicht unter Wasser: Reichweite 8 m im Hafen, 35 m im klaren Meer
6. Ton filtern: Tiefpass 800 Hz, Atemgeräusch
7. Waffen und Handy im Wasser sperren
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[033] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. PSD_Swim anlegen, 24 Clips einfügen, Schema mit Hüfte und Händen
2. Project Settings > Collision: Kanal „Water“ als Trace anlegen
3. Post Process Volume unter Wasser über USLUnderwaterView steuern, nicht von Hand setzen
4. L_Test_033: Becken 50 m mit Tiefe von 0 bis 20 m aufbauen

7. ASSETS UND QUELLEN
- Schwimm- und Tauchbewegungen: eigene Aufnahme oder Fab
- Flasche, Flossen, Maske: eigene Modelle
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Animation)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.033.SwimSpeeds: 50 m je Art → 0,9, 1,7 und 1,2 m/s, Abweichung max. 5 %
2. SL.Character.033.AirTime: ohne und mit Flasche → 45 s und 12 min, Abweichung max. 2 %
3. SL.Character.033.WadeSwitch: in Becken laufen → Wechsel bei 0,9 und 1,3 m
4. SL.Character.033.LedgeExit: Kante 0,7 und 0,9 m → Ausstieg möglich und nicht möglich
5. SL.Character.033.ColdDrain: 12 Grad, 60 s → -30 Ausdauer, Abweichung max. 5 %
6. SL.Character.033.WaveHead: Welle 0,8 m → Mund in 95 % der Zeit über Wasser

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Übergang am flachen Strand flackert: Hysterese und Mindestdauer 0,3 s.
- Tauchen unter Booten: Auftauchen nur bei freiem Raum von 60 cm.
- Bewusstlos im Wasser: Gegner und Bewohner retten sich oder werden geborgen.

11. ABNAHME-CHECKLISTE
[ ] Hafenbecken durchschwommen, getaucht, an Leiter und Strand ausgestiegen
[ ] Schwimmen im Sturm ist spürbar gefährlich
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 033

##### ANFANG MODUL 040
MODUL 040: FIGURENWECHSEL
Meilenstein M4 (Erste Metropole) | Bereich SLCharacter | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Wechsle in Sekunden zwischen Mara, Ilyas, Noor und Teo, die auch ohne Spieler ein eigenes Leben führen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 010 World Partition, 029 Kamera, 031 Laufen, 039 Fitness und Fähigkeiten
- Nutzt: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- Wechsel über 10 km in max. 8 s, unter 500 m in max. 2 s
- 7 Werte getrennt je Figur: Ort, Gesundheit, Outfit, Ausrüstung, Fahndung, Kontakte, Geld
- Nicht gespielte Figuren: 24 mögliche Alltagsszenen je Figur
- Wechsel gesperrt in 3 Fällen (Mission, Kampf, Sturz), Grund erscheint in max. 0,2 s
- Nach dem Wechsel Kontrolle in max. 1,5 s nach Bildstart
- Gemeinsame Einsätze: 3 Begleiter, Wechsel im Kampf in 0,6 s
- Kosten max. 0,05 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLCharacter/Public und Private | Inhalte: Content/SL/Character/040_Figurenwechsel/
- USLCharacterSwitchSubsystem: Ablauf, Sperren, Zustand
- FSLCharacterRecord: alle getrennten Werte
- USLOffscreenLife: wählt Szene nach Uhrzeit, Ort, letztem Zustand
- USLCompanionBrain (StateTree) für Begleiter
- Data Assets und Inhalte: DA_Char_Mara, DA_Char_Ilyas, DA_Char_Noor, DA_Char_Teo, DA_LifeScene_* (96), LS_Switch_*
- Sendet SL.Event.Character.Switched (FName) für Modul 029, 085, 096, 097

5. ABLAUF
1. Zustand je Figur in FSLCharacterRecord sammeln und wiederherstellen
2. Ablauf bauen: Ziel vorladen, Kamera zieht hoch, Flug über die Stadt, Kamera senkt sich
3. Bei kurzer Entfernung direkte Kamerafahrt ohne Flug
4. Alltagsszenen mit Einstiegspose schreiben, aus der man sofort loslaufen kann
5. Zeit für Abwesende nachrechnen: Weg, Ausdauer, Heilung
6. Begleiter folgen, fahren mit, helfen, nutzen ihre Fähigkeit auf Befehl
7. Character.Switched nach vollständiger Übergabe senden
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[040] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_LifeScene_Mara_Garage: Ort, Uhrzeit 18 bis 22, Montage, Requisit eintragen
2. LS_Switch_Up und LS_Switch_Down als kurze Level Sequences anlegen
3. WBP_SwitchWheel: 4 Felder mit Porträt, Zustand und Entfernung
4. PIE: sl.Char.Switch Teo ausführen, Zeit in der Anzeige ablesen

7. ASSETS UND QUELLEN
- 4 Figuren: MetaHuman, eigene Gestaltung
- 96 Alltagsszenen: eigene Aufnahmen, Start mit 24
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Character.040.SwitchTimeFar: 20 Wechsel über 10 km → max. 8 s
2. SL.Character.040.StateIsolation: Mara verletzt und gesucht, zu Noor wechseln → Noor gesund, Stufe 0
3. SL.Character.040.RoundTrip: 100 zufällige Wechsel → alle Werte unverändert
4. SL.Character.040.LockReason: Wechsel im Sturz → abgelehnt mit Text
5. SL.Character.040.SceneFit: 200 Wechsel → Szene passt immer zu Uhrzeit und Ort
6. SL.Character.040.CombatSwitch: Wechsel zum Begleiter → 0,6 s, Abweichung max. 0,1 s

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zielort nicht geladen: Kamera länger in der Höhe halten statt leere Stadt zeigen.
- Figur wurde in eine Wand gestellt: Platz prüfen, nächste Stelle in 5 m nehmen.
- Zwei Figuren am selben Ort: Begrüßung statt doppelter Szene.

11. ABNAHME-CHECKLISTE
[ ] 30 Wechsel an einem Abend ohne Fehler
[ ] Jede Figur ist an der Szene ohne Namen erkennbar
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 040

##### ANFANG MODUL 043
MODUL 043: MOTORRÄDER
Meilenstein M4 (Erste Metropole) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Motorräder und Fahrräder mit Schräglage, Balance und Sturz, die sich klar von Autos unterscheiden.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 041 Fahrphysik, 042 Autos, 050 Ein- und Aussteigen
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText

3. FUNKTIONEN MIT MESSWERTEN
- 6 Modelle: Roller, Straßenmaschine, Tourer, Geländemaschine, Chopper, Fahrrad
- Straßenmaschine 195 kg: 0-100 km/h in 3,4 s, Bremsweg aus 100 km/h 42 m trocken
- Schräglage bis 48 Grad, Aufbau 0,45 s von 0 auf 40 Grad
- Kurventempo: Radius 50 m bei 40 Grad ca. 73 km/h
- Vorderrad hebt ab 0,95 g, Überschlag ab Winkel 65 Grad
- Sturz ab 12 km/h Aufprall oder Schlupf über 30 %, Fahrer in Ragdoll
- Kosten im Budget von Modul 041

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/043_Motorraeder/
- ASLMotorcycle, ASLBicycle (ASLVehicle)
- USLBikeBalance: Lenkmoment, Schräglage, Stabilisierung
- USLRiderPoseComponent: Gewichtsverlagerung, Fuß am Boden
- Data Assets und Inhalte: DA_Vehicle_Moto_* (5), DA_Vehicle_Bicycle, DA_VehiclePhys_Moto_*, ABP_Rider
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. 2-Rad-Modell auf Chaos-Radaufhängung setzen, Schräglage über Regler halten
2. Zusammenhang prüfen: Tan der Schräglage = Tempo² / (Radius x 9,81)
3. Fahrer als Masse von 75 kg nach vorn, hinten und innen verlagern
4. Reifenmodell um Sturzwinkel ergänzen
5. Sturz: Fahrer lösen, Maschine rutscht mit Reibwert 0,45
6. Aufheben der Maschine in 3 s als Interaktion
7. Fahrrad: Antrieb aus Ausdauer, max. 32 km/h
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[043] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Skelett mit Root, Fork, Wheel_F, Wheel_R importieren
2. BP_Moto_Street aus ASLMotorcycle ableiten, 2 Wheel Setups eintragen
3. Sockets für Hände, Füße und Sitz setzen, IK in ABP_Rider prüfen
4. L_Test_043: Kreis 50 m, Bremsstrecke, Rampe, Slalom mit 15 m Abstand

7. ASSETS UND QUELLEN
- Modelle: eigene Entwürfe ohne reales Vorbild
- Fahrerposen: eigene Aufnahme auf Simulator
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: im Budget von Modul 041 enthalten
- VRAM: in Modul 042 enthalten | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.043.LeanPhysics: Kreis 50 m mit 73 km/h → 40 Grad, Abweichung max. 2 Grad
2. SL.Vehicle.043.AccelBrake: 10 Läufe → 3,4 s und 42 m, Abweichung unter 5 %
3. SL.Vehicle.043.LowSpeed: 5 km/h geradeaus 30 s → kein Umfallen, Fuß setzt im Stand auf
4. SL.Vehicle.043.CrashThrow: Aufprall mit 50 km/h → Fahrer löst sich, Kontrolle nach max. 2,5 s
5. SL.Vehicle.043.Wheelie: Vollgas mit Gewicht hinten → Vorderrad hebt, Überschlag bei 65 Grad
6. SL.Vehicle.043.BikeStamina: Fahrrad voll treten → Ausdauer leer nach 75 s, Abweichung max. 5 %

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Aufrichten im Stand wirkt magisch: unter 3 km/h Fußstütze zeigen.
- Bordstein längs angefahren: Sturz ab 25 Grad Anfahrwinkel erlauben, darunter abgleiten.
- Beifahrer verändert Schwerpunkt: +65 kg einrechnen.

11. ABNAHME-CHECKLISTE
[ ] Slalom mit 45 km/h ist mit Gamepad und Tastatur machbar
[ ] Alle 6 Modelle im Verkehr aus Modul 055 vertreten
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 043

##### ANFANG MODUL 049
MODUL 049: TUNING
Meilenstein M4 (Erste Metropole) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Fahrzeuge in Werkstätten optisch und technisch umbauen, mit messbarer Wirkung und Preis.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 042 Autos, 048 Schaden, 077 Geld
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText

3. FUNKTIONEN MIT MESSWERTEN
- 12 Gruppen: Motor, Getriebe, Bremsen, Reifen, Fahrwerk, Turbo, Lack, Folie, Felgen, Anbauteile, Licht, Innenraum
- 3 Leistungsstufen: +8, +16 und +25 % Leistung, 0-100 der Limousine max. auf 5,9 s
- Bremsen Stufe 3: Bremsweg -12 %, Sportreifen +8 % Haftung trocken, -10 % nass
- 180 Teile, 40 Lackarten, 60 Folien
- Vorschau in max. 0,2 s, Umbau dauert 1 bis 6 Spielstunden
- Vergleich zeigt 6 Werte vor und nach dem Kauf
- Wechsel von Lack und Kennzeichen senkt Erkennung um 40 %

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/049_Tuning/
- USLTuningComponent, implementiert ISLSaveable
- USLTuningPartDef (USLDefinition): Gruppe, Wirkung, Preis, passend für
- ASLWorkshop: Ablauf, Kamera, Hebebühne
- USLTuningMath: Teile zu Fahrwerten (reine Funktionen)
- Data Assets und Inhalte: DA_Tuning_* (180), DA_Paint_* (40), T_Livery_* (60), WBP_Workshop
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Teile als Faktoren auf DA_VehiclePhys anwenden, Grenzen +30 % und -30 %
2. Abhängigkeiten prüfen: Turbo Stufe 3 braucht Getriebe Stufe 2
3. Vorschau am echten Auto, erst nach Zahlung übernehmen
4. Folien über zweiten UV-Satz und 3 Farben zeichnen
5. Fahrzeugakte FSLVehicleRecord in SLCore führen: Teile, Schaden, Wert, Besitzer
6. Werte mit dem Messstand aus Modul 041 gegenprüfen
7. Reparatur aus Modul 048 in dieselbe Oberfläche einbauen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[049] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_Workshop in Halle setzen, Fahrzeugplatz und 5 Kamerapunkte ausrichten
2. Fahrzeug-Sockets für Spoiler, Schweller und Auspuff anlegen
3. CSV mit 180 Teilen importieren, Validator starten
4. PIE: sl.Tuning.Apply Brake_3 und Messlauf sl.Vehicle.Test Brake

7. ASSETS UND QUELLEN
- Anbauteile: eigene Modelle, 6 je Fahrzeugklasse
- Folien: eigene Grafiken, keine realen Sponsoren
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: kein eigenes Laufzeitbudget
- VRAM: in Modul 042 enthalten | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.049.PowerSteps: Stufe 1 bis 3 auf Messstand → +8, +16, +25 %, Abweichung max. 2 Punkte
2. SL.Vehicle.049.BrakeStage3: 10 Läufe → 33,4 m statt 38 m, Abweichung unter 5 %
3. SL.Vehicle.049.WetTradeoff: Sportreifen nass → Bremsweg länger als Serie
4. SL.Vehicle.049.Dependency: Turbo 3 ohne Getriebe 2 → Kauf gesperrt mit Grund
5. SL.Vehicle.049.CancelPreview: Vorschau verlassen → Auto und Geld unverändert
6. SL.Vehicle.049.SaveParts: 50 Autos mit Zufallsteilen speichern und laden → 100 % gleich

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Tieferlegung lässt Räder in Kotflügel schneiden: Federweg mit begrenzen.
- Schmutz und Schaden auf neuem Lack: beim Lackieren auf 0 setzen.
- Gestohlene Autos: Umbau erlaubt, Verkauf 35 % des Werts.

11. ABNAHME-CHECKLISTE
[ ] Serien- und Umbauwagen fahren sich blind unterscheidbar
[ ] Jede Verbesserung hat Preis oder Nachteil
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 049

##### ANFANG MODUL 052
MODUL 052: TAGESABLÄUFE
Meilenstein M4 (Erste Metropole) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Gib Bewohnern Wohnung, Arbeit und einen Tagesablauf, der sich verfolgen lässt und auf Ereignisse reagiert.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 051 Massensimulation, 056 Fußgängerwege
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- 20.000 Bewohner, davon 1.200 mit fester Wohnung, Beruf und Namen
- 14 Berufe, 5 Wochenmuster, Woche mit 7 Spieltagen
- Pünktlichkeit: 90 % erreichen ihr Ziel mit max. 10 Spielminuten Abweichung
- 60 Tätigkeiten an 4.000 Plätzen, z. B. essen, warten, putzen, reparieren
- Störung (Unfall, Regen, Sperre) führt in 30 s zu neuem Plan
- Verfolgen einer Person über 24 h zeigt 0 Sprünge
- Kosten max. 0,10 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/052_Tagesablaeufe/
- USLScheduleSubsystem: Pläne, Uhr, Verteilung der Rechenzeit
- FSLScheduleFragment (max. 32 Byte), FSLDailyPlan
- USLJobDef, USLActivityDef (USLDefinition)
- USLHousingRegistry: Wohnung und Arbeitsplatz je FGuid
- Data Assets und Inhalte: DA_Job_* (14), DA_Activity_* (60), SO_* (Smart Object Definitions), DA_WeekPattern_* (5)
- Empfängt SL.Event.Time.HourChanged (int32 Hour) von Modul 002

5. ABLAUF
1. Wohnungen und Arbeitsplätze aus Adressen von Modul 012 vergeben, Weg max. 25 min
2. Tagesplan aus Beruf, Wochentag und Charakter erzeugen, 6 bis 12 Abschnitte
3. Plätze mit Smart Objects reservieren, belegt führt zu Ersatz in 150 m
4. Wege wählen: zu Fuß bis 1,2 km, sonst Bus oder Auto
5. Ferne Bewohner nur als Abschnitt und Fortschritt rechnen
6. Stündlich 1/24 der Pläne prüfen, damit keine Spitzen entstehen
7. Neuplanung bei Ereignissen und Schließzeiten
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[052] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Rechtsklick > Artificial Intelligence > Smart Object Definition: SO_Bench, 2 Plätze
2. BP_Bench: Smart Object Component hinzufügen, SO_Bench zuweisen
3. DA_Job_Baker: Arbeitszeit 4 bis 12 Uhr, Tätigkeiten zuweisen
4. PIE: Bewohner ansehen, sl.Npc.Plan zeigt den Tag, sl.Npc.Follow heftet die Kamera an
5. sl.Time.Scale 60 und Kreuzung im Zeitraffer beobachten

7. ASSETS UND QUELLEN
- Tätigkeits-Animationen: 60 Schleifen, Fab und eigene Aufnahmen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,10 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 150 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.052.OnTime: 1.200 Bewohner, 1 Tag → 90 % mit max. 10 min Abweichung
2. SL.AI.052.FollowDay: 20 Personen 24 h verfolgen → 0 Sprünge über 1 m
3. SL.AI.052.PlaceConflict: 10 Personen, 1 Bank mit 2 Plätzen → 2 sitzen, 8 finden Ersatz
4. SL.AI.052.Replan: Bäckerei schließen → neuer Plan in 30 s
5. SL.AI.052.WeekPattern: 7 Tage zählen → Verkehr am Wochenende -35 %, Abweichung max. 5 Punkte
6. SL.AI.052.Cost: 20.000 Pläne → max. 0,10 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Alle gehen um Punkt 8 los: Streuung von 20 min einbauen.
- Bewohner stirbt: Wohnung und Arbeit nach 5 Spieltagen neu vergeben.
- Zeitsprung von 24 h: Endzustand direkt berechnen, nicht abspielen.

11. ABNAHME-CHECKLISTE
[ ] Ein Bäcker ist um 4 Uhr in der Backstube und abends zu Hause
[ ] Stadt wirkt um 7, 13 und 23 Uhr klar verschieden
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 052

##### ANFANG MODUL 054
MODUL 054: BEZIEHUNGEN
Meilenstein M4 (Erste Metropole) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Verbinde Bewohner in Familien, Freundschaften und Feindschaften, die Verhalten und Nachrichtenwege bestimmen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 052 Tagesabläufe, 053 Gedächtnis
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*

3. FUNKTIONEN MIT MESSWERTEN
- 1.200 benannte Bewohner mit 4 bis 14 Verbindungen, max. 12.000 insgesamt
- 6 Arten: Familie, Partner, Freund, Kollege, Nachbar, Gegner, Stärke 0 bis 100
- Abfrage aller Verbindungen einer Person max. 3 µs
- Nachricht über schwere Tat erreicht enge Familie in max. 2 Spielstunden
- 60 Kontakte des Spielers mit Vertrauen 0 bis 100, 5 Stufen mit Vorteilen
- Vertrauen sinkt ohne Kontakt um 1 je Spieltag, min. 20 nach Stufe 3
- Kosten max. 0,05 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/054_Beziehungen/
- USLRelationshipSubsystem, implementiert ISLSaveable
- FSLRelation: Person A, Person B, Art, Stärke (12 Byte)
- USLTrustComponent für Kontakte, USLRelationshipGenerator
- Data Assets und Inhalte: DA_RelationRules, DA_TrustRewards, DA_Contact_* erweitern
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Netz aus Wohnung, Arbeit und Alter erzeugen, Familien teilen Nachnamen und Adresse
2. Verbindungen als sortierte Listen speichern, Suche in beide Richtungen
3. Verbreitung aus Modul 053 auf dieses Netz umstellen
4. Verhalten ableiten: gemeinsam gehen, helfen, trauern, Rache, Zeuge schweigt
5. Vertrauen der Kontakte aus Hilfe, Geschenken, Versprechen und Verrat rechnen
6. Vorteile: Rabatt 10 %, Fluchtwagen, Versteck, Information, Begleitung
7. Beziehungen verändern sich höchstens um 15 Punkte je Spieltag
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[054] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. SLEditor-Menü > Relationship Graph: Person suchen, Netz ansehen
2. DA_TrustRewards: je Stufe Vorteil und Text eintragen
3. PIE: sl.Npc.Relations am Fadenkreuz, sl.Trust.Set Teo 60 ausführen
4. Familie im Haus besuchen und gemeinsame Mahlzeit um 19 Uhr prüfen

7. ASSETS UND QUELLEN
- Namen: eigene Liste mit 1.500 Vor- und Nachnamen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (KI)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.054.FamilyConsistent: alle Familien prüfen → gleiche Adresse, plausible Altersabstände von 18 bis 45 Jahren
2. SL.AI.054.NewsSpeed: Tat an Person, 100 Fälle → Familie weiß es in max. 2 Spielstunden
3. SL.AI.054.TrustDecay: 10 Tage ohne Kontakt → -10 Punkte, nie unter 20 nach Stufe 3
4. SL.AI.054.WitnessSilent: Freund mit Stärke 80 als Zeuge → meldet in max. 15 % der Fälle
5. SL.AI.054.QuerySpeed: 100.000 Abfragen → je max. 3 µs
6. SL.AI.054.SaveSize: speichern → Block max. 400 KB

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Beziehung zu verstorbener Person: in Trauer umwandeln, nicht löschen.
- Vier Spielfiguren haben eigenes Vertrauen bei denselben Kontakten.
- Minderjährige nur als Familienmitglieder zu Hause oder in der Schule, nie Ziel von Gewalt oder Aufträgen.

11. ABNAHME-CHECKLISTE
[ ] Eine Tat an einem Händler verändert das Verhalten seiner Familie
[ ] 5 Vertrauensstufen mit einem Kontakt durchgespielt
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 054

##### ANFANG MODUL 068
MODUL 068: KOPFGELD
Meilenstein M4 (Erste Metropole) | Bereich SLLaw | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Kopfgeld auf den Spieler und auf gesuchte Personen entstehen, mit fairer Jagd in beide Richtungen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 059 Gruppen, 063 Fahndungsstufen, 077 Geld
- Nutzt: ISLWanted (Modul 063): GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Nutzt: ISLDispatch (Modul 060): RequestUnit(FGameplayTag UnitType, FVector, int32 Priority) FGuid

3. FUNKTIONEN MIT MESSWERTEN
- Kopfgeld 500 bis 50.000 Credits, entsteht ab 3 schweren Taten gegen dieselbe Gruppe
- Jäger kommen alle 25 bis 60 min, je 1 bis 4 Personen, nie zweimal am selben Ort
- Warnung durch Kontakt oder Handy mind. 90 s vorher zu 70 %
- 4 Wege, es loszuwerden: zahlen (120 %), verhandeln, Auftraggeber überführen, 10 Spieltage warten
- 24 gesuchte Personen als Aufträge, lebend 100 %, sonst 40 % Lohn
- Festsetzen einer Person: 1 bis 3 min Verfolgung im Mittel
- Kosten max. 0,05 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLLaw/Public und Private | Inhalte: Content/SL/Law/068_Kopfgeld/
- USLBountySubsystem (UGameInstanceSubsystem), implementiert ISLSaveable
- FSLBounty: Ziel, Auftraggeber, Betrag, Ablauf
- USLHunterSpawner, ASLCaptureTarget
- Data Assets und Inhalte: DA_BountyRules, DA_BountyTarget_* (24), DA_Hunter_* (4), WBP_BountyBoard
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Taten je Gruppe aus dem Gedächtnis zählen und Betrag berechnen
2. Jägertrupp nach Betrag wählen, Anfahrt mit echtem Auto aus 600 m
3. Warnung über Handy und auffällige Personen in der Umgebung geben
4. 4 Lösungswege mit Dialog und Buchung umsetzen
5. Zielpersonen mit Versteck, Gewohnheit und Fluchtplan anlegen
6. Festsetzen: überwältigen, überreden oder in die Enge treiben, dann abliefern
7. Lohn und Vertrauen buchen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[068] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_BountyBoard an die Wache setzen, WBP_BountyBoard zuweisen
2. DA_BountyTarget_07: Steckbrief, 3 Aufenthaltsorte und Fluchtweg eintragen
3. PIE: sl.Bounty.Set 5000 Hafenwacht und sl.Bounty.SendHunters ausführen
4. Fluchtweg im Zeitraffer prüfen

7. ASSETS UND QUELLEN
- Steckbriefe: eigene Porträts aus MetaHuman-Figuren
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 10 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Law.068.TriggerRule: 2 und 3 schwere Taten → kein Kopfgeld und Kopfgeld
2. SL.Law.068.HunterInterval: 10 h Simulation → Abstand 25 bis 60 min
3. SL.Law.068.WarningShare: 200 Angriffe → 70 % mit Warnung, Abweichung max. 6 Punkte
4. SL.Law.068.PayOff: 5.000 Kopfgeld zahlen → 6.000 abgebucht, Jäger drehen um
5. SL.Law.068.AliveBonus: Ziel lebend und nicht lebend → 100 und 40 %
6. SL.Law.068.Expire: 10 Spieltage warten → Kopfgeld weg

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Angriff in Mission, Zwischensequenz oder Menü sperren und verschieben.
- Jäger und Polizei zugleich: Polizei greift auch Jäger an.
- Wohnung ist sicher: Jäger warten außerhalb in 60 m.

11. ABNAHME-CHECKLISTE
[ ] Alle 4 Lösungswege je 2-mal gespielt
[ ] Jagd fühlt sich angekündigt an, nicht willkürlich
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 068

##### ANFANG MODUL 078
MODUL 078: JOBS
Meilenstein M4 (Erste Metropole) | Bereich SLEconomy | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Biete ehrliche Jobs mit eigenem Spielgefühl, Aufstieg und Lohn passend zum Wirtschaftsplan.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 077 Geld, 085 Missionssystem
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Nutzt: ISLMission (Modul 085): StartMission(FName), GetState(FName) ESLMissionState
- Nutzt: ISLRoadGraph (Modul 011): GetNearestLane(FVector) FSLLaneInfo, FindRoute(FVector From, FVector To) TArray<FVector>
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText

3. FUNKTIONEN MIT MESSWERTEN
- 10 Jobs: Taxi, Lieferdienst, Bus, Müllabfuhr, Hafenkran, Kurier, Mechaniker, Fotograf, Rettungssanitäter, Security
- Schicht 8 bis 12 min, 5 Ränge je Job, Aufstieg nach 3 bis 10 Schichten
- Lohn 900 bis 3.200 Credits je Schicht, 35 bis 60 % des Ertrags illegaler Wege
- Bewertung nach 4 Kriterien, je 0 bis 5 Punkte
- Auftrag steht in max. 1 s bereit, Fahrstrecke 0,8 bis 4 km
- Mind. 30 verschiedene Ereignisse, verteilt auf alle 10 Jobs
- Kosten max. 0,05 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLEconomy/Public und Private | Inhalte: Content/SL/Economy/078_Jobs/
- USLJobSubsystem: Anmeldung, Schicht, Rang
- USLJobTask (USLMissionStep) und 14 Ableitungen
- USLJobRating (reine Funktionen)
- Data Assets und Inhalte: DA_PlayerJob_* (10), DA_JobEvent_* (30), WBP_JobResult
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Schicht als kurze Mission aus Bausteinen des Moduls 085 erzeugen
2. Ziele aus Adressen und Straßennetz ziehen, Strecke und Zeit berechnen
3. Taxi: Fahrgast mit Charakter, Trinkgeld nach Fahrweise 0 bis 30 %
4. Mechaniker und Kran als eigene kleine Bedienaufgaben bauen
5. Ereignisse einstreuen: Streit im Bus, verlorene Tasche, Unfall
6. Bewertung und Rang speichern, Vorteil je Rang freischalten
7. Lohn mit DA_EconomyBalance abgleichen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[078] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_JobPoint an Taxizentrale setzen, DA_PlayerJob_Taxi zuweisen
2. DA_JobEvent anlegen: Auslöser, Dialog, Wirkung auf Bewertung
3. PIE: sl.Job.Start Taxi und sl.Job.Finish 4 ausführen
4. 3 Schichten je Job spielen und Zeiten notieren

7. ASSETS UND QUELLEN
- Arbeitskleidung, Dienstwagen, Schilder: eigene Gestaltung
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Economy.078.ShiftLength: 10 Jobs automatisch fahren → 8 bis 12 min
2. SL.Economy.078.PayRange: 100 Schichten → 900 bis 3.200 Credits, Mittel im Plan mit max. 10 % Abweichung
3. SL.Economy.078.RatingMath: 20 Beispiele → Punkte wie Tabelle
4. SL.Economy.078.TaxiTip: ruhige und rabiate Fahrt → 20 bis 30 % und 0 %
5. SL.Economy.078.RankUp: 5 Bestwertungen → Rang 2 erreicht, Vorteil aktiv
6. SL.Economy.078.RouteVariety: 50 Aufträge → max. 10 % gleiche Start-Ziel-Paare

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Dienstwagen zerstört: Schicht endet mit Abzug, nicht mit Sperre.
- Fahrgast stirbt: Tat, Kündigung für 2 Spieltage.
- Endlos-Verdienst: ab der 4. Schicht am Tag -25 % Lohn.

11. ABNAHME-CHECKLISTE
[ ] Jeder der 10 Jobs macht nach 3 Schichten noch Spaß (Testernote mind. 3,5 von 5)
[ ] Ein Spieler kann Akt 1 ohne Straftat finanzieren
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 078

##### ANFANG MODUL 079
MODUL 079: LÄDEN
Meilenstein M4 (Erste Metropole) | Bereich SLEconomy | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Läden mit Personal, Öffnungszeiten, echten Waren und Folgen bei Diebstahl.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 014 Innenräume, 057 Reaktionen, 077 Geld
- Stellt bereit: ISLInteractable mit CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Nutzt: ISLInventory (Modul 076): AddItem(FName, int32), RemoveItem(FName, int32) bool, GetCount(FName) int32
- Nutzt: ISLPricing (Modul 083, bis dahin Null-Implementierung): GetPriceCents(FName Item, FName Shop) int64
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- 14 Ladenarten, 120 Läden in Port Halden, davon 70 betretbar
- Kauf in max. 3 Eingaben, Ware sofort in der Tasche oder im Kofferraum
- Lager je Artikel 0 bis 40, Lieferung 1-mal je Spieltag mit echtem Lieferwagen
- Öffnungszeiten je Art, 8 % rund um die Uhr
- Anprobe wechselt Kleidung in 0,2 s
- Diebstahl: Personal bemerkt ihn in 3 m und 100 Grad Sicht nach 0,8 s
- Kosten max. 0,05 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLEconomy/Public und Private | Inhalte: Content/SL/Economy/079_Laeden/
- ASLShop, implementiert ISLInteractable
- USLShopSubsystem: Lager, Zeiten, Lieferungen, implementiert ISLSaveable
- SLCore: USLShopDef aus Modul 006 erweitern: Warenliste, Zeiten, Personal
- ASLShelfItem
- FSLTask_ServeCustomer (StateTree)
- Data Assets und Inhalte: DA_Shop_* (14), WBP_Shop, WBP_TryOn, ST_Shopkeeper
- Sendet SL.Event.Crime.Committed (FSLCrimeEvent) für Modul 061, 062
- Empfängt SL.Event.Time.HourChanged (int32 Hour) von Modul 002

5. ABLAUF
1. Warenliste je Ladenart mit Anteil und Lager anlegen
2. Regale zeigen genau das Lager, max. 60 Artikel je Raum sichtbar
3. Kauf als eine Buchung: Preis, Geld, Ware, Lager
4. Bis Modul 083 liefert die Null-Implementierung den Grundpreis aus USLItemDef
5. Personal mit StateTree: bedienen, einräumen, Pause, Kasse
6. Diebstahl und Überfall als Tat melden, Hausverbot 3 Spieltage
7. Stammkunden: ab 10 Käufen 5 % Rabatt
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[079] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_Shop_Grocery in Innenraum aus Modul 014 setzen, Kasse und Regale verbinden
2. DA_Shop_Grocery: Warenliste, Zeiten 6 bis 22 Uhr, 2 Angestellte
3. WBP_Shop: Filter, Vergleich und Menge mit Gamepad prüfen
4. PIE: sl.Time.Set 23 und Tür testen, sl.Shop.Deliver Grocery_03 ausführen

7. ASSETS UND QUELLEN
- Waren: 200 eigene Modelle und Etiketten mit erfundenen Marken
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 013 enthalten
- CPU: 0,05 ms (Gameplay)
- VRAM: in Modul 013 enthalten | RAM: max. 80 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Economy.079.BuyAtomic: Kauf bei voller Tasche → abgelehnt, Geld und Lager unverändert
2. SL.Economy.079.StockMatch: 5 Dosen kaufen → Regal zeigt 5 weniger
3. SL.Economy.079.OpeningHours: 120 Läden, 24 h → Türen folgen den Zeiten zu 100 %
4. SL.Economy.079.TheftNotice: Griff in Sicht 0,7 und 0,9 s → unbemerkt und bemerkt
5. SL.Economy.079.Delivery: Lager 0, 1 Spieltag warten → aufgefüllt durch Lieferwagen
6. SL.Economy.079.LoyalDiscount: 10. und 11. Kauf → Preis normal und 5 % niedriger

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Laden schließt, während der Spieler drin ist: Hinweis, 60 s Zeit, dann Hinausbegleiten.
- Lager wird über Speichern vervielfacht: Lager gehört in denselben Stand wie Geld.
- Personal ausgeschaltet: Laden zu für 1 Spieltag, Ersatz kommt.

11. ABNAHME-CHECKLISTE
[ ] Einkauf, Anprobe und Diebstahl je 5-mal durchgespielt
[ ] Verkäufer erkennt Stammkunden und Diebe
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 079

##### ANFANG MODUL 080
MODUL 080: IMMOBILIEN
Meilenstein M4 (Erste Metropole) | Bereich SLEconomy | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass den Spieler Wohnungen und Häuser kaufen, einrichten und als Rückzugsort nutzen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 014 Innenräume, 077 Geld
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLInventory (Modul 076): AddItem(FName, int32), RemoveItem(FName, int32) bool, GetCount(FName) int32

3. FUNKTIONEN MIT MESSWERTEN
- 28 Objekte in Port Halden, Preis 18.000 bis 4,2 Mio. Credits
- 4 Startwohnungen, 1 je Figur, mietfrei in Akt 1
- 7 Funktionen: Schlafen, Speichern, Schrank, Lager, Garage 1 bis 12 Plätze, Küche, Funkraum
- Schlafen spult 1 bis 12 Spielstunden vor in max. 6 s, heilt 8 je Stunde
- 6 Einrichtungsstile, 90 Möbel, Umbau in max. 1 s
- Unterhalt 0,15 % des Preises je Spieltag, Wertänderung max. 3 % je Spieltag
- Kosten max. 0,02 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLEconomy/Public und Private | Inhalte: Content/SL/Economy/080_Immobilien/
- USLPropertySubsystem, implementiert ISLSaveable
- USLPropertyDef (USLDefinition), ASLProperty
- USLGarageStorage: Fahrzeuge mit Teilen und Schaden
- USLDecorMode: Möbel wählen und setzen
- Data Assets und Inhalte: DA_Property_* (28), DA_DecorStyle_* (6), DA_Furniture_* (90), WBP_RealEstate
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Objekte aus Adressen von Modul 012 und Innenräumen aus 014 zusammensetzen
2. Kauf, Verkauf (85 % des Werts) und Besichtigung mit Termin bauen
3. Funktionen als Interaktionen an Bett, Schrank, Kühlschrank und Tisch hängen
4. Schlafen: Uhr vorspulen, Bewohner und Wetter nachrechnen
5. Garage: echte Fahrzeugakten aus Modul 049 laden und zeigen
6. Einrichten mit Raster 10 cm, Laufwege 80 cm frei halten
7. Besuch von Kontakten ab Vertrauen Stufe 3
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[080] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_Property auf Haustür setzen, DA_Property_Kai12 zuweisen
2. Garage: Stellplätze als Pfeile anlegen, Ausfahrt frei prüfen
3. WBP_RealEstate: Bilder je Objekt mit sl.Photo.Property aufnehmen
4. PIE: sl.Property.Give Kai12, sl.Property.Sleep 8 ausführen

7. ASSETS UND QUELLEN
- Möbel: Fab oder eigene Modelle
- Immobilienfirma „Kai & Partner“: eigenes Logo und eigene Texte
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 013 enthalten
- CPU: 0,02 ms (Gameplay)
- VRAM: in Modul 013 enthalten | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Economy.080.SleepSkip: 8 h schlafen → Uhr +8 h, Gesundheit +64, max. 6 s
2. SL.Economy.080.GarageRoundTrip: 12 Autos mit Schaden und Teilen abstellen → 100 % gleich zurück
3. SL.Economy.080.SellValue: Objekt kaufen und verkaufen → 85 %, Abweichung 0 Cent
4. SL.Economy.080.DailyUpkeep: Haus 1 Mio., 1 Tag → 1.500 Credits Abbuchung
5. SL.Economy.080.DecorPath: 200 zufällige Einrichtungen → Weg Tür zu Bett immer frei
6. SL.Economy.080.WantedSleep: Fahndung aktiv, Bett nutzen → gesperrt mit Grund

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Unterhalt nicht bezahlt: 3 Mahnungen, dann Verkauf mit 60 % Erlös.
- Auto in Garage und draußen: Fahrzeug hat genau einen Ort.
- Wohnung einer anderen Figur: Zutritt ja, Lager getrennt.

11. ABNAHME-CHECKLISTE
[ ] Kauf bis Schlafen in einem Durchgang getestet
[ ] Alle 4 Startwohnungen erzählen etwas über ihre Figur
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 080

##### ANFANG MODUL 083
MODUL 083: DYNAMISCHE PREISE
Meilenstein M4 (Erste Metropole) | Bereich SLEconomy | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Preise auf Angebot, Nachfrage, Wetter, Region und Ereignisse reagieren, nachvollziehbar und ohne Lücken zum Ausnutzen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 077 Geld, 079 Läden
- Stellt bereit: ISLPricing mit GetPriceCents(FName Item, FName Shop) int64
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- 320 Waren in 9 Gruppen, Preis je Ware und Laden
- Preisband 60 bis 180 % des Grundpreises, max. 12 % Änderung je Spieltag
- Trinkwasser: in der Dürre bis 240 %, Teil der Handlung
- Berechnung 1-mal je Spielstunde, max. 0,03 ms je Frame verteilt
- Kaufen und sofort verkaufen bringt immer Verlust: mind. 25 %
- Ansehen beim Händler: -10 bis +30 %
- Preisverlauf der letzten 30 Spieltage abrufbar

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLEconomy/Public und Private | Inhalte: Content/SL/Economy/083_Dynamische-Preise/
- USLPricingSubsystem, implementiert ISLPricing und ISLSaveable
- USLPriceMath: Faktoren zu Preis (reine Funktionen)
- FSLMarketEvent: Gruppe, Region, Stärke, Dauer
- Data Assets und Inhalte: DA_PriceGroups (9), DA_MarketEvent_* (20), DA_RegionPrices
- Empfängt SL.Event.Time.HourChanged (int32 Hour) von Modul 002
- Empfängt SL.Event.Money.Changed (FSLMoneyPayload) von Modul 077

5. ABLAUF
1. Formel schreiben: Grundpreis x Region x Lager x Ereignis x Ansehen
2. Faktoren einzeln begrenzen, danach das Preisband anwenden
3. Lagerstände aus Modul 079 und Verkäufe des Spielers einrechnen
4. Marktereignisse: Streik, Sturm, Ernte, Skandal, Lieferstopp
5. Preise auf volle Credits runden, Rundung immer zugunsten des Ladens
6. Verlauf als Ringpuffer mit 30 Werten je Gruppe
7. Simulation 100 Spieltage rechnen, Kurven prüfen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[083] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_PriceGroups: Grundwerte und Empfindlichkeit je Gruppe eintragen
2. DA_MarketEvent_Drought: Wasser +80 %, Dauer 10 Tage
3. PIE: sl.Price.Why Wasser Grocery_03 zeigt alle Faktoren
4. sl.Price.Simulate 100 schreibt CSV nach Saved/SL/Economy

7. ASSETS UND QUELLEN
- Keine Assets nötig. Nachrichtentexte zu Ereignissen selbst schreiben.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,03 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Economy.083.Bounds: 100 Tage mit Zufallsereignissen → alle Preise in 60 bis 180 %, Wasser max. 240 %
2. SL.Economy.083.NoArbitrage: 10.000 Kauf-Verkauf-Paare in allen Läden → 0 mit Gewinn am selben Tag
3. SL.Economy.083.DailyCap: starkes Ereignis → max. 12 % je Spieltag
4. SL.Economy.083.Explain: Preisabfrage mit Gründen → Produkt der Faktoren ergibt den Preis
5. SL.Economy.083.Reputation: bester und schlechtester Ruf → -10 und +30 %
6. SL.Economy.083.SaveLoad: speichern und laden → Preise und Verlauf gleich

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Händler zwischen Regionen: Gewinn erlaubt, aber max. 18 % und mit Fahrzeit.
- Spieler kauft alles auf: Nachfrage steigt, Lager füllt sich nach 2 Tagen.
- Missionspreise sind fest und umgehen die Formel.

11. ABNAHME-CHECKLISTE
[ ] Tester erklären 8 von 10 Preisänderungen richtig
[ ] Wirtschaftssimulation bleibt über 100 Tage stabil
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 083

##### ANFANG MODUL 084
MODUL 084: FREIZEIT
Meilenstein M4 (Erste Metropole) | Bereich SLEconomy | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Freizeitangebote, die für sich Spaß machen, Figuren stärken und Beziehungen vertiefen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 014 Innenräume, 039 Fitness und Fähigkeiten, 077 Geld
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)

3. FUNKTIONEN MIT MESSWERTEN
- 9 Angebote: Boxen, Basketball, Billard, Darts, Angeln, Straßenrennen, Kartbahn, Konzert, Kino
- Regeln in max. 20 s verstanden, Runde 2 bis 8 min
- 4 Gegnerstufen, Gewinnquote Anfänger gegen Stufe 1: 70 %
- Billard: Kugelbahn weicht nach 1 m max. 1 cm vom Vergleich ab
- Fähigkeit steigt je Runde um 0,5 bis 2 % einer Stufe, max. 3 Runden je Tag wirksam
- Einsätze nur mit Spielgeld, max. 500 Credits, kein Bezug zu echtem Geld
- Kosten max. 0,05 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLEconomy/Public und Private | Inhalte: Content/SL/Economy/084_Freizeit/
- USLActivitySubsystem: Zeiten, Ergebnisse, Bestenliste
- ASLActivityBase und 9 Ableitungen
- USLMinigameInput: eigener Eingabekontext je Angebot
- Data Assets und Inhalte: DA_Leisure_* (9), DA_Opponent_* (36), WBP_Leisure_*, IMC_Leisure
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Gemeinsamen Ablauf bauen: Anmelden, Erklären, Spielen, Ergebnis, Belohnung
2. Boxen auf Modul 069 mit Regeln und Runden von 60 s aufsetzen
3. Billard und Darts mit eigener genauer Physik bei 240 Hz rechnen
4. Basketball: Wurf aus Kraft und Zeitpunkt, Fenster 0,12 s
5. Angeln an echten Wasserstellen mit 18 Fischarten nach Ort, Zeit und Wetter
6. Rennen mit Kontrollpunkten und Verkehr, 12 Strecken
7. Begleitung einladen, Vertrauen +2 bis +6 je Treffen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[084] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_Activity_Billiard in die Bar setzen, 2 Queue-Plätze und Kamera ausrichten
2. IMC_Leisure anlegen und Aktionen aus Modul 003 zuweisen
3. DA_Opponent_*: Können 0,2 bis 0,9 und Charakter eintragen
4. PIE: sl.Leisure.Start Darts 2 ausführen

7. ASSETS UND QUELLEN
- Sportgeräte, Plakate, Filmausschnitte: eigene Erstellung
- Konzertmusik: eigene Stücke aus Modul 095
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 013 enthalten
- CPU: 0,05 ms (Gameplay)
- VRAM: in Modul 013 enthalten | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Economy.084.BilliardPath: 100 Stöße gegen Rechenmodell → max. 1 cm nach 1 m
2. SL.Economy.084.WinRate: 1.000 simulierte Runden Anfänger gegen Stufe 1 → 70 %, Abweichung max. 4 Punkte
3. SL.Economy.084.SkillCap: 5 Runden an 1 Tag → nur 3 zählen
4. SL.Economy.084.RoundTime: 9 Angebote je 10-mal → 2 bis 8 min
5. SL.Economy.084.BetLimit: 600 Credits setzen → abgelehnt
6. SL.Economy.084.AbortSafe: mitten im Spiel verlassen → Einsatz weg, Welt und Steuerung normal

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Regen auf dem Basketballplatz: Ball rutscht, Partie darf enden.
- Eingabe bleibt im Minispiel hängen: Kontext im Fehlerfall immer entfernen.
- Glücksspiel mit Automaten wird nicht gebaut.

11. ABNAHME-CHECKLISTE
[ ] 7 von 9 Angeboten erhalten von Testern mind. 3,5 von 5 Punkten
[ ] Jedes Angebot ist mit Gamepad und Tastatur spielbar
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 084

##### ANFANG MODUL 090
MODUL 090: NEBENMISSIONEN
Meilenstein M4 (Erste Metropole) | Bereich SLStory | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue 200 Nebenmissionen mit eigener kleiner Geschichte, zuerst 40 für Port Halden.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 085 Missionssystem, 086 Dialoge, 089 Hauptmissionen
- Nutzt: ISLMission (Modul 085): StartMission(FName), GetState(FName) ESLMissionState
- Nutzt: ISLDialogue (Modul 086): PlayLine(FName LineId, AActor* Speaker), StartConversation(FName)
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool

3. FUNKTIONEN MIT MESSWERTEN
- M4: 40 in Port Halden. Danach 40 je weitere Metropole, 60 in Kleinstädten, 20 in der Wildnis
- Dauer 5 bis 12 min, mind. 2 Ausgänge, 1 überraschende Wendung
- 12 Handlungsstränge mit je 4 bis 8 Folgen, Rest einzeln
- Entdeckung: 60 % durch Beobachten und Zuhören, 40 % über Handy oder Kontakte
- Max. 15 % reine Hol- und Bringaufträge
- Auswirkung: jede Mission verändert mind. 1 Person oder Ort für 7 Spieltage
- Lohn 1.500 bis 12.000 Credits oder eigener Gegenstand

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLStory/Public und Private | Inhalte: Content/SL/Story/090_Nebenmissionen/
- 40 USLMissionDef-Assets, USLStorylineDef (USLDefinition)
- USLSideMissionDirector: wählt Angebote nach Ort, Zeit, Figur
- Docs/Story/Nebenmissionen.csv mit 200 Zeilen
- Data Assets und Inhalte: DA_Mission_S_PH_01 bis _40, DA_Storyline_* (12), DL_Side_*
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. 200 Ideen als Tabelle: Ort, Person, Wunsch, Hindernis, Wendung, Ausgänge, Folge
2. Tabelle auf Wiederholung prüfen: gleicher Kern max. 3-mal
3. 5 Muster bauen und testen: Suche, Schutz, Täuschung, Rennen, Rätsel
4. Übrige 35 aus Mustern plus je 1 eigenem Element bauen
5. Regie: max. 3 Angebote zugleich im Umkreis von 500 m
6. Folgen in Gedächtnis, Ort und Zurufe eintragen
7. 10 Tester spielen je 8 Missionen, Note und Abbruch erfassen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[090] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_Mission_S_PH_01 anlegen, Schritte aus Modul 085 zusammensetzen
2. Auslöser als BP_MissionTrigger in 25 m Hörweite setzen
3. Data Layer DL_Side_PH_01 für Requisiten anlegen
4. PIE: sl.Mission.List Side zeigt Zustand aller Missionen

7. ASSETS UND QUELLEN
- Texte: eigene Bücher
- Requisiten: Bestand aus Modul 013 und 014, je Mission max. 5 neue Modelle
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: im Budget von Modul 085 enthalten
- VRAM: kein eigener Bedarf | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Story.090.AutoPlayAll: 40 Missionen je 10-mal → 100 % Abschluss
2. SL.Story.090.BothEndings: je Mission 2 Ausgänge → beide erreichbar
3. SL.Story.090.Duration: Automat und Tester → 5 bis 12 min
4. SL.Story.090.ConsequenceSeen: 40 Missionen beenden → 40 sichtbare Folgen nach 1 Spieltag
5. SL.Story.090.DirectorLimit: 2 h durch die Stadt → nie mehr als 3 Angebote in 500 m
6. SL.Story.090.TableValid: CSV prüfen → 200 Zeilen, max. 30 Hol- und Bringaufträge

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Auftraggeber stirbt vor der Mission: Angehörige oder Ersatz übernimmt.
- Mission am Ort einer Hauptmission: sperren, bis der Ort frei ist.
- Satire trifft Institutionen und Moden, keine geschützten Gruppen.

11. ABNAHME-CHECKLISTE
[ ] Mittlere Testernote mind. 3,8 von 5
[ ] Mind. 8 Missionen werden von Testern von sich aus weitererzählt
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 090

##### ANFANG MODUL 091
MODUL 091: ZUFALLSEREIGNISSE
Meilenstein M4 (Erste Metropole) | Bereich SLStory | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass unterwegs kleine Ereignisse entstehen, die glaubwürdig beginnen, auch ohne Spieler enden und Folgen haben.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 005 Ereignisse, 057 Reaktionen, 085 Missionssystem
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLDispatch (Modul 060): RequestUnit(FGameplayTag UnitType, FVector, int32 Priority) FGuid
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- 60 Ereignisse, z. B. Panne, Taschendieb, Streit, verlorenes Kind, Straßenmusik, Rohrbruch
- Häufigkeit: 1 je 4 bis 9 min, gleiches Ereignis frühestens nach 3 h
- Sichtbar oder hörbar ab 60 m, Start immer außer Sicht vorbereitet
- 3 Rollen für den Spieler: helfen, ausnutzen, ignorieren, je eigene Folge
- Ohne Eingriff löst sich das Ereignis in 60 bis 180 s selbst
- 30 % kehren als Folgeereignis nach 1 bis 7 Spieltagen zurück
- Kosten max. 0,05 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLStory/Public und Private | Inhalte: Content/SL/Story/091_Zufallsereignisse/
- USLRandomEventDirector (UWorldSubsystem)
- USLRandomEventDef (USLDefinition): Ort, Zeit, Wetter, Rollen, Ausgänge
- ASLEventStage: Personen, Requisiten, Ablauf (StateTree)
- Data Assets und Inhalte: DA_Event_* (60), ST_Event_*, DA_EventPacing
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Regie mit Spannungskurve schreiben: ruhig nach Mission, dichter nach 6 min Leerlauf
2. Orte über Tags und freie Fläche suchen, 80 bis 200 m vor dem Spieler
3. Vorhandene Bewohner als Darsteller nehmen, neue nur bei Bedarf
4. Ablauf mit StateTree: Aufbau, Höhepunkt, Lösung mit und ohne Spieler
5. Folgen in Gedächtnis und Beziehungen schreiben
6. Folgeereignisse mit denselben Personen planen
7. Notdienste über ISLDispatch einbinden
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[091] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_Event_Breakdown: Ort „Seitenstreifen“, Regen erlaubt, 1 Auto, 2 Personen
2. ST_Event_Breakdown: Zustände Warten, Ansprechen, Reparieren, Abschleppen
3. PIE: sl.Event.Spawn Breakdown und sl.Event.Pacing 1 ausführen
4. L_Test_091: Ablauf ohne Spieler im Zeitraffer prüfen

7. ASSETS UND QUELLEN
- Requisiten: Bestand, dazu 40 kleine Modelle
- Texte: je Ereignis 12 Zurufe, eigene Erstellung
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Story.091.Interval: 10 h Zufallsfahrt → Abstand 4 bis 9 min in 90 %
2. SL.Story.091.NoRepeat: 10 h → kein Ereignis doppelt in 3 h
3. SL.Story.091.SelfResolve: 60 Ereignisse ohne Spieler → alle beendet in max. 180 s
4. SL.Story.091.SpawnHidden: 200 Starts → 0 im Sichtfeld des Spielers
5. SL.Story.091.FollowUp: 100 Hilfen → 30 % Folgeereignis, Abweichung max. 9 Punkte
6. SL.Story.091.MissionQuiet: aktive Mission → 0 Ereignisse im Umkreis von 200 m

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Darsteller hat eigenen Tagesplan: Plan anhalten und danach fortsetzen.
- Ereignis mit verlorenem Kind: immer sicher und gewaltfrei gestalten.
- Spieler rast vorbei: Ereignis erst ab Tempo unter 80 km/h starten, sonst weiter vorn.

11. ABNAHME-CHECKLISTE
[ ] 3 Tester erleben in 2 h je mind. 12 verschiedene Ereignisse
[ ] Eine geholfene Person taucht später wieder auf
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 091

##### ANFANG MODUL 094
MODUL 094: RADIO
Meilenstein M4 (Erste Metropole) | Bereich SLAudio | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Radiosender mit eigener Musik, Moderation und Nachrichten, die auf Taten und Wetter reagieren.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 050 Ein- und Aussteigen, 092 Umgebung und Raumklang
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLWanted (Modul 063): GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- 8 Sender mit je 45 min Musik, zusammen 6 h, dazu 2 h Wortbeiträge
- Senderwechsel in max. 0,3 s, Wiedergabe läuft im Hintergrund zeitgleich weiter
- Wiederholung eines Titels frühestens nach 90 min
- Nachricht über Taten des Spielers 5 bis 20 min danach, 80 Vorlagen
- Werbung max. 4 min je Stunde, nur erfundene Produkte
- Autoklang: Band 120 Hz bis 9 kHz, außen gedämpft hörbar bis 12 m
- Kosten max. 0,05 ms, Speicher max. 150 MB durch Streaming

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAudio/Public und Private | Inhalte: Content/SL/Audio/094_Radio/
- USLRadioSubsystem (UGameInstanceSubsystem): Sendeplan, Zeit, Wechsel
- USLRadioStationDef (USLDefinition): Musik, Moderation, Plan
- USLNewsComposer: wählt Vorlage aus Ereignis, Ort, Zeit
- Data Assets und Inhalte: DA_Station_* (8), DA_NewsTemplate_* (80), MS_Radio, WBP_RadioWheel
- Empfängt SL.Event.Vehicle.Entered (Actor) von Modul 050
- Empfängt SL.Event.Vehicle.Exited (Actor) von Modul 050

5. ABLAUF
1. Sendeplan je Stunde aus Bausteinen: Titel, Moderation, Werbung, Nachrichten, Wetter
2. Zeitposition aus Weltzeit berechnen, damit alle Autos dasselbe hören
3. Nachrichten aus Ereignissen bauen: Unfall, Einbruch, Verfolgung, Wetter
4. Titel streamen, nächster Titel 10 s vorher bereit
5. Klang je Ort: Auto, Laden, Handy, Hafenradio
6. Eigene Musikdateien des Spielers als 9. Sender, nur lokal
7. Streaming-Schalter: alle Musikstücke mit unklaren Rechten sind verboten, Liste ausgeben
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[094] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_Station_Hafenwelle: Titel, Moderator, Plan 24 h eintragen
2. Sound Waves: Loading Behavior „Stream“, Kompression Bink Audio
3. MS_Radio: Eingang „Position“ und Filter je Ort anlegen
4. PIE: sl.Radio.Station 3 und sl.Radio.News Chase ausführen

7. ASSETS UND QUELLEN
- Musik: eigene Stücke oder Auftragswerke, Rechte für Spiel, Trailer und Streaming schriftlich
- Moderation und Werbung: eigene Texte, Sprecher mit Vertrag
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (UI und Audio)
- VRAM: kein eigener Bedarf | RAM: max. 150 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Audio.094.SwitchTime: 100 Wechsel → max. 0,3 s
2. SL.Audio.094.SyncTwoCars: 2 Autos mit gleichem Sender → Versatz max. 50 ms
3. SL.Audio.094.NoRepeat: 8 h Simulation → kein Titel doppelt in 90 min
4. SL.Audio.094.NewsDelay: 20 Taten → Nachricht nach 5 bis 20 min, Ort stimmt
5. SL.Audio.094.AdLimit: 24 h → max. 4 min Werbung je Stunde
6. SL.Audio.094.RightsList: alle Tondateien gegen LICENSES.csv → 100 % mit Nachweis

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zeitsprung durch Schlafen: Position neu berechnen, nicht abspielen.
- Nachrichten dürfen keinen Täter kennen, der nie erkannt wurde.
- Mission mit Gespräch im Auto: Radio um 14 dB senken.

11. ABNAHME-CHECKLISTE
[ ] 8 Sender sind nach 20 s Hören unterscheidbar
[ ] Spieler hört eine Nachricht über die eigene Tat
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 094

##### ANFANG MODUL 016
MODUL 016: WÜSTE UND GEBIRGE
Meilenstein M5 (Ganzer Staat) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Wüste und Gebirge mit eigenem Charakter, glaubwürdiger Geologie und Gefahren durch Hitze, Höhe und Steinschlag.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 009 Terrain, 010 World Partition, 015 Vegetation, 025 Materialien
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool

3. FUNKTIONEN MIT MESSWERTEN
- Wüste 24 km², Gebirge 22 km², Höhe 0 bis 2.100 m
- Raster Landschaft 1 m, Felsen als Nanite, 40 Felsmodelle in 5 Gesteinsarten
- Dünen 4 bis 22 m hoch, Windrippel bewegen sich im Sandsturm
- Hitze ab 38 Grad: Ausdauer-Erholung -35 %, Motor überhitzt 25 % schneller
- Schneegrenze 1.600 m, Schneedecke 0 bis 60 cm, Reibfaktor 0,30
- Steinschlag max. 1 je 20 min in 6 Zonen, Vorwarnung 2 s
- 8 Wanderwege, 40 km Schotterpisten, 25 Fundorte

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/016_Wueste-und-Gebirge/
- USLBiomeDef (USLDefinition): Boden, Pflanzen, Klima, Klang
- USLExposureComponent: Hitze, Kälte, Durst an der Figur
- ASLRockfallZone, USLSnowSubsystem
- Data Assets und Inhalte: DA_Biome_Desert, DA_Biome_Mountain, PCG_Desert, PCG_Mountain, SM_Rock_* (40), M_Snow
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Höhenkarte mit Erosion erzeugen, Täler und Straßentrassen glätten
2. Boden nach Hang, Höhe und Ausrichtung verteilen: Fels ab 38 Grad
3. Felsen, Geröll und Pflanzen mit PCG nach Biomregeln setzen
4. Reifen- und Fußspuren in Sand und Schnee mit Render Target, 40 x 40 m
5. Hitze, Kälte und Durst mit klarer Anzeige und Gegenmitteln bauen
6. Aussichtspunkte und Fundorte von Hand gestalten
7. Fernsicht bis 25 km mit HLOD und Höhennebel abstimmen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[016] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Landscape > Import: Höhenkarte 16 Bit je Region, Scale Z passend zu 2.100 m
2. PCG_Mountain auf Region ziehen, Zufallswert setzen, „Generate“ klicken
3. Straßen aus Modul 011 über Pässe legen, Neigung max. 12 % prüfen
4. PIE: sl.Teleport Pass_01, sl.Weather.Set Sandstorm 10

7. ASSETS UND QUELLEN
- Felsen und Böden: Megascans über Fab
- Höhendaten: eigene Erzeugung, keine Kopie realer Orte
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 009 und 015 enthalten
- CPU: im Budget von Modul 010 enthalten
- VRAM: in Modul 009 enthalten | RAM: in Modul 009 enthalten
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.016.RockSlope: 1.000 Punkte über 38 Grad → 95 % Felsmaterial
2. SL.World.016.SnowGrip: Auto auf Schnee bremsen aus 50 km/h → 32 m bei Reibwert 0,31, Abweichung max. 10 %
3. SL.World.016.HeatRegen: 40 Grad → Erholung 5,2 statt 8 je s, Abweichung max. 5 %
4. SL.World.016.RockfallRate: 10 h in 1 Zone → max. 30 Ereignisse, immer 2 s Vorwarnung
5. SL.World.016.ViewDistance: Gipfel, Blick 25 km → Messroute max. 16,6 ms
6. SL.World.016.PathWalkable: 8 Wege automatisch laufen → 8-mal Ziel erreicht

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Muster in Dünen sichtbar: 3 Rauschgrößen und Handformung mischen.
- Auto kippt an steilen Kanten: Trassen mit 1,5 m Bankett anlegen.
- Spieler ohne Wasser in der Wüste: Rettungspunkte alle 2,5 km setzen.

11. ABNAHME-CHECKLISTE
[ ] Fahrt vom Strand zum Gipfel in 12 bis 15 min ohne Bruch im Bild
[ ] Wüste und Gebirge haben je 3 Orte, die man fotografieren will
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 016

##### ANFANG MODUL 017
MODUL 017: SÜMPFE
Meilenstein M5 (Ganzer Staat) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Sümpfe mit Wasserläufen, Nebel, dichtem Bewuchs und einem Boden, der bremst und einsinken lässt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 009 Terrain, 015 Vegetation, 024 Wasser
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool

3. FUNKTIONEN MIT MESSWERTEN
- 14 km², 45 % Wasserfläche, Tiefe 0,2 bis 3 m
- 4 Bodenarten mit Einsinken: Damm 0, feucht 5, Schlamm 20, Moor 60 cm
- Tempo zu Fuß: 100, 85, 55 und 25 %, Autos bleiben im Moor nach 4 s stecken
- Befreien: Winde 20 s, Bretter 35 s, Hilfe rufen 120 s
- Nebel an 60 % der Morgen, Sicht 60 bis 150 m
- 30 km Kanäle für Flachboote, 12 Stege, 1 Kleinstadt auf Stelzen
- Dichte: 900 Pflanzen je Hektar, 35 Baumarten-Varianten mit Luftwurzeln

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/017_Suempfe/
- USLSoftGroundComponent: Einsinken für Figuren und Räder
- ASLSwampZone, USLVehicleRecovery: Winde, Bretter, Abschleppen
- USLSwampFogController
- Data Assets und Inhalte: DA_Biome_Swamp, PCG_Swamp, M_Swamp_Water, DA_SoftGround_* (4), BP_Winch
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Gelände mit Rinnen und Inseln formen, Wasserhöhe auf 0,3 m festlegen
2. Wasser aus Modul 024 mit trübem Material und langsamer Strömung nutzen
3. Einsinken aus Druck, Zeit und Bodenart rechnen, Räder graben sich bei Schlupf ein
4. Befreiung als 3 Wege mit Aufwand bauen
5. Bodennebel mit lokalen Volumen, abhängig von Uhrzeit und Temperatur
6. Stege und Dämme als sichere Wege klar lesbar machen
7. Klangbild: Insekten, Frösche, Vögel, 3 Tageszeiten
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[017] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Landscape-Layer Mud und Moor malen, Physical Materials zuweisen
2. PCG_Swamp zuweisen, Dichte je Layer prüfen
3. BP_SwampFog-Volumen über Senken setzen, Dichte 0,04 starten
4. PIE: sl.Ground.Debug 1 zeigt Einsinktiefe, Auto ins Moor fahren

7. ASSETS UND QUELLEN
- Pflanzen und Totholz: Megaplants und Megascans über Fab
- Stelzenhäuser: eigene Bauteile, 30 Stück
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 015 und 024 enthalten
- CPU: im Budget von Modul 010 enthalten
- VRAM: in Modul 015 enthalten | RAM: in Modul 015 enthalten
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.017.SinkSpeeds: 4 Böden je 20 m gehen → 100, 85, 55, 25 %, Abweichung max. 5 Punkte
2. SL.World.017.CarStuck: 10 Autos ins Moor → fest nach 4 s, Abweichung max. 1 s
3. SL.World.017.RecoverAll: 3 Wege testen → 20, 35 und 120 s, Abweichung max. 10 %
4. SL.World.017.FogMornings: 100 Morgen simulieren → 60 % Nebel, Abweichung max. 8 Punkte
5. SL.World.017.CanalDepth: 30 km Kanäle prüfen → überall mind. 0,6 m tief, 4 m breit
6. SL.World.017.Frame: Messroute mit Boot → max. 16,6 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Figur ertrinkt im Moor: Einsinken endet bei 60 cm, nie tödlich.
- Überdeckung durch Nebel und Blätter: Nebelauflösung vor Pflanzendichte senken.
- Bewohner meiden Moor: Kosten im NavMesh auf 20 setzen.

11. ABNAHME-CHECKLISTE
[ ] Verfolgung mit Boot und zu Fuß je 5 min gespielt
[ ] Orientierung gelingt ohne Karte über Türme und Stege
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 017

##### ANFANG MODUL 018
MODUL 018: KÜSTE UND INSELN
Meilenstein M5 (Ganzer Staat) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Küste und Inseln mit Stränden, Klippen, Häfen und Gezeiten, die zum Erkunden einladen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 009 Terrain, 010 World Partition, 015 Vegetation, 024 Wasser
- Nutzt: ISLWaterQuery (Modul 024): GetWaterHeight(FVector) float, GetFlow(FVector) FVector, SetTideOffset(float Cm)
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)

3. FUNKTIONEN MIT MESSWERTEN
- 48 km Küstenlinie, 7 Inseln mit zusammen 8 km²
- Gezeiten ±0,9 m, 2 Zyklen je Spieltag, max. 4 mm je s Änderung
- 5 Küstenarten: Sandstrand, Kies, Klippe, Mangrove, Hafenmauer
- Strand: Neigung 2 bis 6 %, nasser Streifen folgt der Wasserlinie
- Höhlen: 9 Stück, 4 nur bei Ebbe zugänglich
- Strandleben: bis 150 Badegäste ab 24 Grad und Sonne
- Brücken und Fähre: 2 Brücken, 1 Fähre alle 20 min

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/018_Kueste-und-Inseln/
- USLTideSubsystem (UWorldSubsystem): Wasserstand, Vorhersage
- ASLFerry: Fahrplan, Autodeck mit 12 Plätzen
- USLCoastRules: Verteilung der 5 Küstenarten
- Data Assets und Inhalte: DA_Biome_Coast, PCG_Beach, PCG_Cliff, DA_FerrySchedule, SM_Cliff_* (24)
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Küstenlinie formen, Tiefe in 300 m Entfernung mind. 8 m
2. Gezeiten über ISLWaterQuery.SetTideOffset an Modul 024 geben, Boote und Stege folgen
3. Klippen aus Nanite-Modulen mit 24 Teilen bauen, Kletterstellen vorsehen
4. Strandmöbel, Treibgut und Fußspuren verteilen
5. Badegäste als Tätigkeiten in Modul 052 eintragen
6. Fähre mit Fahrplan, Auto auffahren, Überfahrt 3 min
7. Leuchttürme mit 18 km Sichtweite und eigener Kennung
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[018] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Landscape: Strand mit Flatten und Slope formen, 3 % Neigung anlegen
2. BP_Ferry setzen, Anlegestellen als Pfeile, Fahrplan zuweisen
3. Höhlen: Landschaft mit Visibility-Pinsel öffnen, Felsmodule einsetzen
4. PIE: sl.Tide.Set 0.9 und sl.Tide.Set -0.9, Wasserlinie prüfen

7. ASSETS UND QUELLEN
- Klippen, Treibgut: Megascans über Fab
- Fähre, Strandhäuser, Schilder: eigene Entwürfe
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 009 und 024 enthalten
- CPU: im Budget von Modul 010 enthalten
- VRAM: in Modul 009 enthalten | RAM: in Modul 009 enthalten
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.018.TideRange: 1 Spieltag messen → ±0,9 m, 2 Hochwasser, Abweichung max. 3 cm
2. SL.World.018.CaveAccess: 4 Höhlen bei Ebbe und Flut → offen und geflutet
3. SL.World.018.FerrySchedule: 24 h → Abfahrt alle 20 min, Abweichung max. 15 s
4. SL.World.018.FerryCars: 12 Autos laden → keines rutscht mehr als 5 cm
5. SL.World.018.BeachCrowd: 26 Grad sonnig und Regen → bis 150 Gäste und max. 5
6. SL.World.018.ShoreWet: Wasser sinkt um 1 m → nasser Streifen trocknet in 6 min bei Sonne

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Parkende Boote stranden bei Ebbe: Mindesttiefe am Steg 1,8 m.
- Spieler in Höhle bei Flut: Luftraum von 60 cm und Ausgang nach oben sichern.
- Autos auf der Fähre brauchen lokale Physikbasis, sonst rutschen sie.

11. ABNAHME-CHECKLISTE
[ ] Alle 7 Inseln mit Boot, Fähre oder Brücke erreicht
[ ] Sonnenuntergang am Strand, an Klippe und im Hafen geprüft
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 018

##### ANFANG MODUL 019
MODUL 019: UNTERWASSERWELT
Meilenstein M5 (Ganzer Staat) | Bereich SLWorld | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine Unterwasserwelt mit Riffen, Wracks und Strömung, die Licht, Druck und Leben glaubwürdig zeigt.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 018 Küste und Inseln, 024 Wasser, 033 Schwimmen und Tauchen
- Nutzt: ISLWaterQuery (Modul 024): GetWaterHeight(FVector) float, GetFlow(FVector) FVector, SetTideOffset(float Cm)
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- 34 km² Meeresboden, Tiefe bis 180 m, davon 60 m betauchbar
- 5 Zonen: Seegras, Riff, Sandebene, Steilwand, Tiefe
- Licht: 45 % in 5 m, 12 % in 20 m, unter 1 % ab 60 m, Rot verschwindet ab 6 m
- Sicht 35 m klar, 8 m im Hafen, nach Sturm -50 % für 4 Spielstunden
- 14 Wracks und Fundorte, 40 bergbare Gegenstände
- 20 Fischarten, Schwärme bis 400 Tiere, zusammen max. 1.500
- Strömung 0 bis 1,2 m/s mit sichtbaren Schwebeteilchen

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLWorld/Public und Private | Inhalte: Content/SL/World/019_Unterwasserwelt/
- USLUnderwaterSubsystem: Sicht, Licht, Strömung, Zonen
- USLFishSchoolProcessor (UMassProcessor)
- ASLWreck, USLSalvageComponent
- Data Assets und Inhalte: DA_UnderwaterZone_* (5), PCG_Reef, PCG_Seagrass, DA_Fish_* (20), NS_MarineSnow, NS_Bubbles
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Meeresboden aus Tiefenkarte bauen, Raster 2 m, Riffe als Nanite
2. Absorption je Farbkanal und Tiefe im Nebel und Material rechnen
3. Lichtmuster vom Wellengang bis 12 m Tiefe projizieren
4. Schwärme als Mass-Einheiten mit Abstand, Ausrichtung und Flucht
5. Wracks mit Innenräumen, Lufttaschen und Orientierungslicht bauen
6. Bergen: anbinden, Hebesack, Auftauchen, Verkauf
7. Ton: Atmung, Ferne, Boote mit Richtung bis 200 m
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[019] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. PCG_Reef auf Riffzone ziehen, Hang- und Tiefenfilter setzen
2. BP_Wreck_Trawler platzieren, Räume mit BP_RoomVolume verbinden
3. Post-Process-Werte über DA_UnderwaterZone prüfen, Belichtung nicht fest setzen
4. PIE: sl.Teleport Reef_02, sl.Swim.Air 9999 für lange Prüfung

7. ASSETS UND QUELLEN
- Korallen, Muscheln, Fische: Fab oder eigene Modelle
- Wracks: eigene Entwürfe, keine realen Unglücke
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 015 und 023 enthalten
- CPU: im Budget von Modul 010 enthalten
- VRAM: in Modul 015 enthalten | RAM: in Modul 015 enthalten
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.World.019.LightDepth: 5, 20 und 60 m messen → 45, 12 und max. 1 %, Abweichung max. 3 Punkte
2. SL.World.019.RedLoss: rote Karte in 6 m → Rotanteil max. 10 %
3. SL.World.019.FishCount: Riff mit 1.500 Fischen → KI und Geometrie bleiben im Budget
4. SL.World.019.SalvageFlow: 5 Gegenstände bergen → alle in max. 4 min an der Oberfläche
5. SL.World.019.WreckExit: 14 Wracks → jeder Raum hat Ausgang in max. 25 s Schwimmzeit
6. SL.World.019.StormVisibility: nach Sturm → Sicht 17,5 m, nach 4 h wieder 35 m

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Leere Weite langweilt: alle 200 m ein sichtbares Ziel setzen.
- Taucher verliert Oben und Unten: Blasen steigen immer senkrecht.
- Zellen unter Wasser beim Flug mitgeladen: eigenes Raster mit 200 m Reichweite.

11. ABNAHME-CHECKLISTE
[ ] 30 min Tauchen ohne Wiederholung im Bild
[ ] Rückweg zur Oberfläche ist immer erkennbar
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 019

##### ANFANG MODUL 044
MODUL 044: LKW
Meilenstein M5 (Ganzer Staat) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Lkw, Busse und Anhänger mit Masse, Luftdruckbremse und Rangierverhalten.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 041 Fahrphysik, 042 Autos, 048 Schaden
- Nutzt: ISLVehicleSim (Modul 041): SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLDamageable (Modul 048): ApplyHit(const FSLHitInfo&)
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool

3. FUNKTIONEN MIT MESSWERTEN
- 7 Modelle: Transporter 3,5 t, Kasten 7,5 t, Tankwagen 18 t, Müllwagen, Stadtbus, Sattelzug bis 40 t, Abschlepper
- Sattelzug 40 t: 0-80 km/h in 45 s, Bremsweg aus 80 km/h 52 m trocken
- Tankwagen: Schwappen verschiebt Schwerpunkt bis 35 cm, Kippgrenze voll 0,45 g
- Kuppeln in 6 s bei max. 30 cm und 10 Grad Abweichung
- Wendekreis Bus 21 m, Sattelzug 17 m Kurvenradius außen
- 12 Gänge automatisch oder von Hand, Motorbremse bis 280 kW
- Kosten im Budget von Modul 041

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/044_Lkw/
- ASLTruck (ASLVehicle), ASLTrailer
- USLTrailerCoupling: Gelenk, Winkel, Zustand
- USLLiquidLoad: Pendelmodell für Tank
- USLCargoComponent: Gewicht, Sicherung, Schaden
- Data Assets und Inhalte: DA_Vehicle_Truck_* (7), DA_Trailer_* (5), DA_VehiclePhys_Truck_*
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. 6 bis 18 Räder mit Achsgruppen und Lastverteilung einrichten
2. Gelenk mit Winkelgrenze 85 Grad und Dämpfung bauen
3. Bremse mit 0,35 s Ansprechzeit und Fading ab 6 starken Bremsungen
4. Flüssigkeit als 2 Pendel längs und quer rechnen
5. Ladung mit Gewicht und Sicherung, Verlust ab 0,6 g ungesichert
6. Rückfahrhilfe: Lenkung umkehren und Hilfslinien, abschaltbar
7. Verkehr und Jobs um Lkw und Bus ergänzen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[044] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Trailer-Mesh mit Knochen Kingpin und Rädern importieren
2. BP_Truck_Semi: Socket FifthWheel, BP_Trailer: Socket Kingpin ausrichten
3. Physics Constraint: Swing 1 auf 85 Grad, Twist auf 8 Grad begrenzen
4. L_Test_044: Rampe 8 %, Kreis, Rangierhof mit 4 Laderampen

7. ASSETS UND QUELLEN
- Modelle: eigene Entwürfe, erfundene Speditionen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: im Budget von Modul 041 enthalten
- VRAM: in Modul 042 enthalten | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.044.SemiAccel: 40 t, 5 Läufe → 0-80 in 45 s, Abweichung unter 5 %
2. SL.Vehicle.044.SemiBrake: 10 Läufe aus 80 km/h → 52 m, Abweichung unter 5 %
3. SL.Vehicle.044.TankRollover: Kreis 40 m steigern → kippt bei 0,45 g voll, 0,60 g leer, Abweichung max. 5 %
4. SL.Vehicle.044.CoupleLimits: 25 und 35 cm Abweichung → kuppelt und kuppelt nicht
5. SL.Vehicle.044.HillStart: 40 t auf 8 % → rollt max. 20 cm zurück
6. SL.Vehicle.044.BrakeFade: 8 Vollbremsungen → 8. Bremsweg 15 bis 25 % länger

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Anhänger explodiert physikalisch bei Durchdringung: Gelenk weich starten, in 0,5 s fest.
- Zelle entlädt nur den Anhänger: Gespann als Einheit laden.
- Enge Altstadt: Wegsuche braucht Fahrzeugklasse mit Breite und Radius.

11. ABNAHME-CHECKLISTE
[ ] Rückwärts an die Rampe gelingt Testern nach max. 10 min
[ ] Tankwagenmission aus Akt 1 mit echter Physik gespielt
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 044

##### ANFANG MODUL 045
MODUL 045: BOOTE
Meilenstein M5 (Ganzer Staat) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Boote, die auf Wellen reagieren, gleiten, kentern und angelegt werden können.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 024 Wasser, 041 Fahrphysik, 050 Ein- und Aussteigen
- Stellt bereit: ISLVehicleSim mit SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLWaterQuery (Modul 024): GetWaterHeight(FVector) float, GetFlow(FVector) FVector, SetTideOffset(float Cm)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText

3. FUNKTIONEN MIT MESSWERTEN
- 7 Modelle: Schlauchboot, Flachboot, Jetski, Sportboot, Kutter, Segelboot, Yacht
- Sportboot 1.900 kg: 0-60 km/h in 6,5 s, Spitze 92 km/h, Gleiten ab 28 km/h
- Wellen: Auftrieb an 12 bis 24 Punkten, Neigung weicht max. 3 Grad vom Vergleich ab
- Kentern: Jetski ab 70 Grad, Sportboot ab 85, Aufrichten in 5 s
- Anlegen: Leinen in 3 s, hält bis 10 m/s Wind
- Segelboot: Kurs bis 45 Grad am Wind, 11 km/h bei 7 m/s
- Kielwasser stört andere Boote bis 40 m

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/045_Boote/
- ASLBoat (ASLVehicle), USLBoatMovement, implementiert ISLVehicleSim
- USLHullDrag: Verdrängen und Gleiten (reine Funktionen)
- USLSailComponent, USLMooringComponent
- Data Assets und Inhalte: DA_Vehicle_Boat_* (7), DA_BoatPhys_* (7), NS_Wake, NS_BowSpray
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Auftrieb aus Modul 024 mit Rumpfpunkten nutzen
2. Widerstand in 2 Bereichen: Verdrängung und Gleiten, Übergang bei 28 km/h
3. Schub am Heck mit Trimmung, Luftziehen über Wellen
4. Segel: Kraft aus scheinbarem Wind und Winkel
5. Leinen, Anker und Steg-Interaktion bauen
6. Leck: Wasser im Rumpf senkt Freibord, Sinken in 60 bis 180 s
7. Bootsverkehr auf Wasserwegen mit Vorfahrt rechts vor links
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[045] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. SK_Boat importieren, Sockets Prop, Rudder, Helm, Cleat_L, Cleat_R anlegen
2. BP_Boat_Sport: Auftriebspunkte im Viewport auf den Rumpf ziehen
3. DA_BoatPhys_Sport: Masse, Schwerpunkt, Schub 7.200 N eintragen
4. PIE: sl.Boat.Debug 1 zeigt Kräfte, sl.Weather.Set Thunderstorm 10

7. ASSETS UND QUELLEN
- Bootsmodelle: eigene Entwürfe
- Motorklänge: eigene Aufnahme, Definitionen für Modul 093
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: im Budget von Modul 041 enthalten
- VRAM: in Modul 042 enthalten | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.045.SportAccel: 10 Läufe → 6,5 s und 92 km/h, Abweichung unter 5 %
2. SL.Vehicle.045.PlaneSpeed: Tempo steigern → Bug senkt sich bei 28 km/h, Abweichung max. 2 km/h
3. SL.Vehicle.045.Capsize: Jetski 69 und 71 Grad → richtet sich auf und kentert
4. SL.Vehicle.045.SailAngle: 40 und 50 Grad am Wind → keine Fahrt und Fahrt
5. SL.Vehicle.045.MooringWind: 10 m/s, 5 min → Boot bewegt sich max. 40 cm
6. SL.Vehicle.045.SinkTime: 5 Lecks → Sinken in 60 bis 180 s

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Boot fährt an Land: Rumpf bremst mit Reibwert 0,6, Schieben ins Wasser möglich.
- Figur läuft auf schwankendem Deck: lokale Bewegungsbasis verwenden.
- Wellen bei Zeitfaktor 60: Physik auf Echtzeit begrenzen.

11. ABNAHME-CHECKLISTE
[ ] Fahrt im Sturm ist schwierig, aber beherrschbar
[ ] Anlegen gelingt Neulingen im dritten Versuch
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 045

##### ANFANG MODUL 046
MODUL 046: FLUGZEUGE
Meilenstein M5 (Ganzer Staat) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Flugzeuge mit Auftrieb, Strömungsabriss und echten Landungen, zugänglich mit Hilfe und fordernd ohne.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 003 Eingabe, 023 Wetter, 041 Fahrphysik, 050 Ein- und Aussteigen
- Stellt bereit: ISLVehicleSim mit SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText

3. FUNKTIONEN MIT MESSWERTEN
- 5 Modelle: Schulflugzeug, Wasserflugzeug, Transporter, Geschäftsjet, Kunstflugzeug
- Schulflugzeug 1.100 kg: Abheben bei 100 km/h nach 420 m, Reise 215 km/h
- Strömungsabriss ab 15 Grad Anstellwinkel oder unter 88 km/h, Abfangen in 120 m Höhe möglich
- Landung sanft unter 1,5 m/s Sinken, Schaden ab 3,5 m/s
- Wind und Böen aus dem Wetter wirken zu 100 %, Turbulenz im Gewitter ±1,2 g
- 3 Hilfestufen: voll, teilweise, aus
- Flughöhe bis 6.000 m, 4 Flugplätze, 6 Behelfspisten

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/046_Flugzeuge/
- ASLAircraft (ASLVehicle), USLFixedWingMovement, implementiert ISLVehicleSim
- USLAeroSurface: Auftrieb und Widerstand je Fläche (reine Funktionen)
- USLFlightAssist, USLRunwayComponent
- Data Assets und Inhalte: DA_Vehicle_Plane_* (5), DA_AeroPhys_* (5), CF_Lift_*, CF_Drag_*
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. 7 Flächen rechnen: 2 Flügel innen und außen, Höhenruder, Seitenruder, Rumpf
2. Auftriebsformel nutzen: 0,5 x Dichte x Tempo² x Fläche x Beiwert
3. Bodeneffekt unter 8 m Höhe mit +10 % Auftrieb
4. Triebwerk mit Schub nach Tempo und Höhe
5. Hilfen: Lage halten, Abrisswarnung 10 km/h vorher, Landelinie
6. Vorladen in Flugrichtung mit 1.200 m Radius, HLOD bis 12 km
7. Luftraum: Sperrzonen, Funk, Folgen bei Verstoß
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[046] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. SK_Plane mit Knochen für Ruder, Klappen, Fahrwerk importieren
2. BP_Plane_Trainer: 7 Aero Surfaces mit Größe und Lage eintragen
3. Curve Float CF_Lift_Trainer: Spitze 1,5 bei 15 Grad, danach Abfall auf 0,8
4. BP_Runway auf Flugplatz setzen, Länge 900 m, Befeuerung zuweisen
5. PIE: sl.Teleport Airfield_01, sl.Aero.Debug 1

7. ASSETS UND QUELLEN
- Modelle und Cockpits: eigene Entwürfe
- Funktexte: eigene Zeilen für Modul 095
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: im Budget von Modul 041 enthalten
- VRAM: in Modul 042 enthalten | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.046.Takeoff: 10 Starts → 100 km/h und 420 m, Abweichung unter 5 %
2. SL.Vehicle.046.StallSpeed: langsamer werden → Abriss bei 88 km/h, Abweichung max. 3 km/h
3. SL.Vehicle.046.StallRecover: Abriss in 300 m, richtig steuern → Höhenverlust max. 120 m
4. SL.Vehicle.046.LandingDamage: 1,4 und 3,6 m/s Sinken → 0 und sichtbarer Schaden
5. SL.Vehicle.046.GlideRatio: Motor aus in 1.000 m → Strecke 9 km, Abweichung max. 5 %
6. SL.Vehicle.046.StreamFast: Jet mit 500 km/h über die Stadt → kein Loch im Bild

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Physikschritt bei hohem Tempo: 120 Hz für das Spielerflugzeug.
- Unendlicher Steigflug: Schub sinkt mit Luftdichte bis 6.000 m auf 45 %.
- Absturz auf Menschenmenge: Folgen für Fahndung und Notdienste, keine Belohnung.

11. ABNAHME-CHECKLISTE
[ ] Neuling landet mit voller Hilfe nach max. 15 min
[ ] Rundflug über alle 3 Metropolen ohne Ladepause
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 046

##### ANFANG MODUL 047
MODUL 047: HUBSCHRAUBER
Meilenstein M5 (Ganzer Staat) | Bereich SLVehicle | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue Hubschrauber mit Schwebeflug, Bodeneffekt und Autorotation, auch als Einheit der Polizei.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 046 Flugzeuge
- Stellt bereit: ISLVehicleSim mit SetInput(FSLVehicleInput), GetState() FSLVehicleState
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLWanted (Modul 063): GetLevel() int32 (0-5), AddHeat(float, FGameplayTag Reason)
- Nutzt: ISLInteractable (Modul 050): CanInteract(AActor*) bool, BeginInteract(AActor*), GetPrompt() FText

3. FUNKTIONEN MIT MESSWERTEN
- 4 Modelle: leicht 1.050 kg, Rettung, Polizei, Transport 6 t
- Leicht: Spitze 200 km/h, Steigen 8 m/s, Schweben bis 3.000 m
- Hilfe an: Position halten auf 1 m genau bei 7 m/s Wind
- Bodeneffekt unter 10 m Höhe: +15 % Auftrieb
- Autorotation: Motorausfall ab 120 m Höhe überlebbar, Sinken 9 m/s
- Rotorwind bewegt Gras, Staub und Personen bis 18 m
- Anlassen 12 s, Abschalten 20 s

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLVehicle/Public und Private | Inhalte: Content/SL/Vehicle/047_Hubschrauber/
- ASLHelicopter (ASLVehicle), USLRotorMovement, implementiert ISLVehicleSim
- USLRotorMath: Schub, Drehmoment, Bodeneffekt (reine Funktionen)
- USLHelicopterPilot (KI) für Polizei und Rettung
- USLSearchlightComponent
- Data Assets und Inhalte: DA_Vehicle_Heli_* (4), DA_RotorPhys_* (4), ST_PoliceHeli, NS_RotorDust
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Hauptrotor mit kollektiver und zyklischer Steuerung, Heckrotor gegen Drehmoment
2. Wirbelring: Sinken über 6 m/s bei unter 25 km/h verliert 40 % Schub
3. 3 Hilfestufen: Schweben halten, Lage dämpfen, aus
4. Autorotation mit Drehzahlspeicher von 4 s Reserve zum Abfangen
5. Polizei-KI: Abstand 120 m, Höhe 60 bis 90 m, Suchlicht mit 25 m Kegel
6. Platzhalter in Modul 064 ersetzen
7. Landeplätze prüfen: Fläche 15 x 15 m, Neigung max. 7 Grad
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[047] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. SK_Heli mit Knochen MainRotor, TailRotor, Kufen importieren
2. BP_Heli_Light: Rotor Movement hinzufügen, DA_RotorPhys_Light zuweisen
3. Rotor: ab 60 % Drehzahl unscharfes Scheiben-Material einblenden
4. PIE: sl.Heli.Debug 1, sl.Wanted.Set 4 für Polizei-Einsatz

7. ASSETS UND QUELLEN
- Modelle: eigene Entwürfe und Wappen
- Rotorklang: eigene Aufnahme oder Synthese
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 042 enthalten
- CPU: im Budget von Modul 041 enthalten
- VRAM: in Modul 042 enthalten | RAM: max. 50 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Vehicle.047.HoverHold: 7 m/s Wind, Hilfe an, 60 s → max. 1 m Bewegung
2. SL.Vehicle.047.TopSpeed: 10 Läufe → 200 km/h, Abweichung unter 5 %
3. SL.Vehicle.047.GroundEffect: Schub in 5 und 50 m Höhe messen → 15 % Unterschied, Abweichung max. 2 Punkte
4. SL.Vehicle.047.Autorotation: Ausfall in 120 m, richtig steuern → Aufsetzen unter 3 m/s
5. SL.Vehicle.047.VortexRing: senkrecht mit 7 m/s sinken → 40 % Schubverlust
6. SL.Vehicle.047.PoliceFollow: Verfolgung 5 min → Abstand 90 bis 150 m, 0 Kollisionen

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Zwischen Hochhäusern: KI plant Weg mit 25 m Abstand zu Wänden.
- Rotor trifft Hindernis: Schaden, dann Absturz, keine sofortige Explosion.
- Aussteigen im Schweben: nur unter 2 m Höhe, sonst Sturz.

11. ABNAHME-CHECKLISTE
[ ] Landung auf 3 Dächern mit voller Hilfe geschafft
[ ] Entkommen vor dem Polizeihubschrauber gelingt durch Tunnel und Dach
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 047

##### ANFANG MODUL 058
MODUL 058: TIERE
Meilenstein M5 (Ganzer Staat) | Bereich SLAI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Belebe Stadt, Land und Himmel mit Tieren, die Tagesrhythmus, Scheu und Beziehungen zur Umgebung zeigen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 015 Vegetation, 051 Massensimulation, 057 Reaktionen
- Nutzt: ISLCrowdQuery (Modul 051): GetNpcsInRadius(FVector, float RadiusCm) TArray<FGuid>, PromoteToActor(FGuid) AActor*
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)
- Nutzt: ISLSurfaceQuery (Modul 009): QuerySurface(FVector) FSLSurfaceState

3. FUNKTIONEN MIT MESSWERTEN
- 26 Arten: 8 Vögel, 6 Haus- und Stadttiere, 9 Wildtiere, 3 Nutztiere
- Max. 40 volle Tiere und 600 Vögel als Mass-Einheiten
- Fluchtabstand: Taube 1,5 m, Hirsch 45 m, streunende Katze 4 m
- Tagesrhythmus: 9 Arten nachtaktiv, Dämmerung +60 % Wildwechsel
- Hunde begleiten 12 % der Bewohner, Leine 1,8 m
- 1 eigener Hund für den Spieler: 8 Befehle, Vertrauen 0 bis 100
- Kosten max. 0,10 ms KI

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLAI/Public und Private | Inhalte: Content/SL/AI/058_Tiere/
- ASLAnimal, USLAnimalBrain (StateTree)
- USLFlockProcessor (UMassProcessor)
- USLAnimalDef (USLDefinition): Scheu, Rhythmus, Lebensraum, Nahrung
- USLPetComponent
- Data Assets und Inhalte: DA_Animal_* (26), ST_Animal_Wild, ST_Animal_Pet, ABP_Quadruped, ABP_Bird
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Lebensräume aus Biomen und Vegetation ableiten, Dichte je km²
2. StateTree: Fressen, Ruhen, Wandern, Wittern, Fliehen
3. Vierbeiner mit Motion Matching und Fuß-IK auf 4 Beinen
4. Schwärme mit Abstand, Ausrichtung, Landeplätzen auf Dächern
5. Wildwechsel an Straßen mit Warnschild und Bremsreaktion der Autos
6. Eigener Hund: folgen, sitzen, suchen, bellen, im Auto mitfahren
7. Reaktion der Bewohner: füttern, ausweichen, filmen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[058] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Skelett je Tierart importieren, Physics Asset anlegen
2. ABP_Quadruped: IK Rig mit 4 Pfoten, Bodenanpassung bis 20 cm
3. BP_AnimalSpawner mit Lebensraum und Dichte in den Wald setzen
4. PIE: sl.Animal.Spawn Deer, sl.Animal.Debug 1

7. ASSETS UND QUELLEN
- Tiermodelle und Animationen: Fab mit Spiel-Lizenz oder eigene
- Tierstimmen: eigene Feldaufnahmen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 051 enthalten
- CPU: 0,10 ms (KI)
- VRAM: in Modul 051 enthalten | RAM: max. 100 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.AI.058.FleeDistance: 3 Arten je 50-mal annähern → 1,5, 45 und 4 m, Abweichung max. 10 %
2. SL.AI.058.NightShare: 24 h zählen → 9 Arten nur zwischen 20 und 6 Uhr
3. SL.AI.058.RoadCrossing: 100 Wildwechsel → Autos bremsen in 90 % der Fälle rechtzeitig
4. SL.AI.058.PetCommands: 8 Befehle je 20-mal → 95 % richtig bei Vertrauen über 60
5. SL.AI.058.FlockLanding: 200 Vögel landen → 0 in der Luft stehend
6. SL.AI.058.Cost: 40 Tiere und 600 Vögel → max. 0,10 ms

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Tiere auf der Autobahn: Zäune und Grünbrücken einplanen.
- Hund verliert den Spieler beim Schnellreisen: am Ziel wieder erscheinen lassen.
- Tierkampf und Quälerei werden nicht als Spielinhalt gebaut.

11. ABNAHME-CHECKLISTE
[ ] Park am Morgen und Wald in der Nacht wirken belebt
[ ] Eigener Hund folgt 30 min ohne Hänger
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 058

##### ANFANG MODUL 081
MODUL 081: FIRMEN
Meilenstein M5 (Ganzer Staat) | Bereich SLEconomy | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass den Spieler Firmen besitzen und führen, mit Personal, Entscheidungen und echten Orten.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 077 Geld, 079 Läden, 080 Immobilien, 083 Dynamische Preise
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Nutzt: ISLPricing (Modul 083): GetPriceCents(FName Item, FName Shop) int64
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLMission (Modul 085): StartMission(FName), GetState(FName) ESLMissionState

3. FUNKTIONEN MIT MESSWERTEN
- 12 Firmen, z. B. Werkstatt, Taxibetrieb, Bar, Spedition, Fischerei, Wasseraufbereitung
- Kaufpreis 60.000 bis 6 Mio. Credits, Rückfluss nach 12 bis 20 Spieltagen
- Abrechnung 1-mal je Spieltag um 22 Uhr, max. 2 ms verteilt auf 20 Frames
- Personal 2 bis 24 Personen mit Können, Lohn und Zufriedenheit 0 bis 100
- 5 Stellgrößen: Preis, Lohn, Qualität, Werbung, Öffnungszeit
- Ereignis je Firma alle 2 bis 5 Spieltage, 60 Vorlagen
- Passiver Ertrag max. 35 % des Einkommens aktiver Spieler

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLEconomy/Public und Private | Inhalte: Content/SL/Economy/081_Firmen/
- USLCompanySubsystem (UGameInstanceSubsystem), implementiert ISLSaveable
- FSLCompanyState: Kasse, Personal, Lager, Ruf
- USLCompanyDef (USLDefinition), USLCompanyMath (reine Funktionen)
- USLCompanyEventDef
- Data Assets und Inhalte: DA_Company_* (12), DA_CompanyEvent_* (60), WBP_Company
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Tagesrechnung schreiben: Nachfrage x Preis minus Lohn, Einkauf, Miete, Schaden
2. Nachfrage aus Lage, Ruf, Wochentag, Wetter und Preisniveau ableiten
3. Personal aus Bewohnern einstellen, die dann wirklich dort arbeiten
4. Ereignisse mit 2 bis 3 Entscheidungen und Folgen bauen
5. Je Firma 4 bis 6 eigene Aufträge über Modul 085 anbieten
6. Verkauf, Insolvenz nach 5 Verlusttagen, Sanierung
7. Ertragskurven 100 Tage simulieren und abstimmen
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[081] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. BP_CompanyDesk ins Büro setzen, DA_Company_Workshop zuweisen
2. WBP_Company: 5 Regler, Tagesbericht und Verlauf prüfen
3. DA_CompanyEvent_*: Text, Bedingung und Folgen eintragen
4. PIE: sl.Company.Give Workshop, sl.Company.SkipDays 10

7. ASSETS UND QUELLEN
- Firmenlogos, Möbel, Arbeitskleidung: eigene Gestaltung
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,05 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 30 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Economy.081.DailyMath: 20 Beispieltage → Ergebnis wie Rechentabelle auf 0 Cent
2. SL.Economy.081.Payback: 12 Firmen mit guter Führung → 12 bis 20 Spieltage
3. SL.Economy.081.PassiveShare: 40 h Simulation → passiver Anteil max. 35 %
4. SL.Economy.081.StaffReal: 10 Angestellte → alle zur Arbeitszeit am Ort
5. SL.Economy.081.Insolvency: 5 Verlusttage → Insolvenz, davor 3 Warnungen
6. SL.Economy.081.SkipDays: 7 Tage überspringen → 7 Abrechnungen in richtiger Reihenfolge

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Preis auf Maximum bringt immer Gewinn: Nachfrage muss überproportional fallen.
- Firma gehört 1 Figur, alle 4 dürfen arbeiten.
- Angestellter stirbt: Ersatzsuche, Kosten und Ruf -5.

11. ABNAHME-CHECKLISTE
[ ] 2 Tester führen 3 Firmen über 20 Spieltage ohne Langeweile
[ ] Handlung um Klarwerk beeinflusst die Wasserfirma sichtbar
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 081

##### ANFANG MODUL 082
MODUL 082: BÖRSE
Meilenstein M5 (Ganzer Staat) | Bereich SLEconomy | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Baue eine Börse als Satire auf Märkte, die auf Weltereignisse reagiert und nicht ausgenutzt werden kann.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 077 Geld, 083 Dynamische Preise, 096 Handy
- Nutzt: ISLWallet (Modul 077): GetBalanceCents() int64, AddCents(int64, FGameplayTag Reason), TryPay(int64, FGameplayTag Reason) bool
- Nutzt: ISLPricing (Modul 083): GetPriceCents(FName Item, FName Shop) int64
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- 24 erfundene Firmen in 6 Branchen, Kurse 1-mal je Spielstunde von 8 bis 20 Uhr
- Schwankung je Tag 1 bis 6 %, Ereignisse bis 25 %
- Gebühr 0,5 % plus 5 Credits je Auftrag, max. 5 % einer Firma im Besitz
- Taten und Missionen wirken nach 1 bis 4 Spielstunden
- Erwarteter Ertrag ohne Wissen: -1 bis +1 % je Spielwoche
- Insiderwissen aus Missionen: max. 1-mal je Akt nutzbar, Gewinn max. 40 %
- Anzeige: Kurve über 30 Spieltage, öffnet in 0,3 s, Kosten max. 0,02 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLEconomy/Public und Private | Inhalte: Content/SL/Economy/082_Boerse/
- USLStockSubsystem (UGameInstanceSubsystem), implementiert ISLSaveable
- USLStockMath: Kursmodell (reine Funktionen)
- USLStockDef (USLDefinition)
- Source/SLUI: USLPhoneApp_Stocks als 10. App für Modul 096
- FSLPosition: Anteil, Kaufkurs, Zeit
- Data Assets und Inhalte: DA_Stock_* (24), DA_StockEvent_* (50), WBP_Phone_Stocks
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Kursmodell: Rückkehr zum fairen Wert plus Zufall mit festem Startwert
2. Fairen Wert aus Branche, Ereignissen und Preisgruppen ableiten
3. Aufträge zum nächsten Stundenkurs ausführen, nicht zum angezeigten
4. Schlagzeilen im satirischen Ton zu jedem großen Ausschlag erzeugen
5. App über Data Asset im Handy anmelden
6. Nutzung von Speichern und Laden erschweren: Startwert der Kurse im Stand
7. 1.000 Spielwochen mit 5 Strategien simulieren
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[082] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_Stock_Klarwerk: Branche Wasser, Startkurs 84, Schwankung 3 %
2. WBP_Phone_Stocks: Liste, Kurve, Kaufen, Verkaufen mit Stick prüfen
3. DA_StockEvent_*: Auslöser-Tag, Wirkung, Schlagzeile eintragen
4. PIE: sl.Stock.Event Klarwerk -20 und sl.Stock.Simulate 1000

7. ASSETS UND QUELLEN
- Firmennamen, Kürzel und Logos: eigene Erfindung, auf reale Namen prüfen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,02 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Economy.082.DailyMove: 1.000 Tage → 1 bis 6 % ohne Ereignis in 95 %
2. SL.Economy.082.NoEdge: 5 Strategien, 1.000 Wochen → Ertrag -1 bis +1 % je Woche
3. SL.Economy.082.EventDelay: 20 Taten → Wirkung nach 1 bis 4 Spielstunden
4. SL.Economy.082.OwnershipCap: 6 % kaufen → bei 5 % begrenzt
5. SL.Economy.082.ReloadSame: speichern, 1 Tag spielen, laden, 1 Tag spielen → gleiche Kurse ohne Eingriff
6. SL.Economy.082.OrderPrice: Auftrag bei Kurssprung → Ausführung zum nächsten Kurs

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Kurs fällt auf 0: Untergrenze 1 Credit, danach Neuordnung der Firma.
- Zeitsprung: Stunden einzeln nachrechnen, max. 24 je Frame.
- Keine echten Firmen, Kurse oder Anlagetipps verwenden.

11. ABNAHME-CHECKLISTE
[ ] Schlagzeilen bringen Tester zum Schmunzeln (mind. 6 von 10)
[ ] Börse ist nie der schnellste Weg zu Geld
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 082

##### ANFANG MODUL 088
MODUL 088: ENTSCHEIDUNGEN
Meilenstein M5 (Ganzer Staat) | Bereich SLStory | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Lass Entscheidungen des Spielers Figuren, Orte und das Ende prägen, sichtbar und ohne Widersprüche.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 004 Speichern, 054 Beziehungen, 085 Missionssystem, 086 Dialoge
- Nutzt: ISLMission (Modul 085): StartMission(FName), GetState(FName) ESLMissionState
- Nutzt: ISLDialogue (Modul 086): PlayLine(FName LineId, AActor* Speaker), StartConversation(FName)
- Nutzt: ISLNpcMemory (Modul 053): Remember(FSLMemoryEntry), Recall(FGuid Npc, FGameplayTag) TArray<FSLMemoryEntry>
- Implementiert für eigenen Zustand: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)

3. FUNKTIONEN MIT MESSWERTEN
- 24 große und 90 kleine Entscheidungen über 5 Akte
- 4 Enden: Enthüllung, Übernahme, Flucht, Bruch, jedes mit mind. 2 Varianten
- Jede große Entscheidung zeigt Folge 1 sofort, Folge 2 nach max. 3 Missionen
- Zustand als 128 Merker und 12 Zähler, max. 2 KB
- Prüfung aller Pfade: 0 unerreichbare Missionen, 0 Widersprüche in max. 30 s
- Ende frühestens in Akt 5 festgelegt, letzte Weiche 2 Missionen vor Schluss
- Kosten max. 0,02 ms

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLStory/Public und Private | Inhalte: Content/SL/Story/088_Entscheidungen/
- USLStoryStateSubsystem (UGameInstanceSubsystem), implementiert ISLSaveable
- USLChoiceDef (USLDefinition): Frage, Optionen, Wirkungen
- USLEndingResolver (reine Funktionen)
- SLEditor: USLStoryPathChecker
- Data Assets und Inhalte: DA_Choice_* (114), DA_Ending_* (4), DA_StoryFlags
- Empfängt SL.Event.Mission.StateChanged (FName, ESLMissionState) von Modul 085

5. ABLAUF
1. Merker und Zähler zentral benennen, nie frei im Text verwenden
2. Entscheidungen aus Dialog, Handlung oder Untätigkeit erfassen
3. Wirkungen verteilen: Person lebt oder geht, Ort ändert sich, Preis, Radio, Beziehung
4. Regel für Enden schreiben: Vertrauen der 4 Figuren, Beweise, Geldspur, Opfer
5. Prüfer schreiben: alle Pfade durchlaufen, Bedingungen auf Lücken testen
6. Rückblick am Ende: 6 Szenen aus eigenen Entscheidungen
7. Schlussmissionen aus Modul 089 an die 4 Enden anbinden
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[088] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. DA_StoryFlags: 128 Merker mit Beschreibung und Akt eintragen
2. DA_Choice_A1_03: Optionen „Melden“, „Schweigen“, „Verkaufen“ und Wirkungen
3. SLEditor-Menü > Story Paths > Check All starten, Bericht lesen
4. PIE: sl.Story.Set Evidence 80 und sl.Story.Ending ausführen

7. ASSETS UND QUELLEN
- Keine neuen Modelle. Texte und Szenenbücher: eigene Arbeit.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: 0,02 ms (Gameplay)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Story.088.AllEndings: Prüfer und 4 Durchläufe → jedes Ende erreichbar
2. SL.Story.088.NoDeadEnd: 100.000 Zufallspfade → 0 ohne Fortsetzung
3. SL.Story.088.FlagUnique: alle Assets prüfen → 0 unbekannte oder doppelte Merker
4. SL.Story.088.DelayedEffect: 24 große Entscheidungen → 2. Folge in max. 3 Missionen
5. SL.Story.088.SilenceCounts: nicht antworten → Wirkung „Schweigen“ gebucht
6. SL.Story.088.OldSave: Stand aus Akt 3 vor Änderung laden → Migration ohne Verlust

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Person ist tot und soll sprechen: Ersatzszene je wichtiger Rolle.
- Moral als Punktestand anzeigen verführt zum Rechnen: nie Zahlen zeigen.
- Freies Spiel nach dem Ende: Welt übernimmt den Zustand des gewählten Endes.

11. ABNAHME-CHECKLISTE
[ ] 4 Tester mit verschiedenem Stil erhalten mind. 3 verschiedene Enden
[ ] Jeder Tester nennt 3 Folgen eigener Entscheidungen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 088

##### ANFANG MODUL 098
MODUL 098: BARRIEREFREIHEIT
Meilenstein M6 (Release) | Bereich SLUI | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Mache das ganze Spiel für Menschen mit Seh-, Hör-, Bewegungs- und Denkeinschränkungen spielbar.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: 003 Eingabe, 030 Grafikeinstellungen, 086 Dialoge, 097 Karte und HUD
- Nutzt: ISLCameraDirector (Modul 029): PushMode(FGameplayTag Mode, float BlendSec), PopMode(FGameplayTag Mode)
- Nutzt: ISLDialogue (Modul 086): PlayLine(FName LineId, AActor* Speaker), StartConversation(FName)

3. FUNKTIONEN MIT MESSWERTEN
- Mind. 45 Optionen in 5 Gruppen, erreichbar vor dem ersten Bild und in max. 3 Schritten
- Text 100 bis 200 %, Untertitel bis 46 px bei 1440p, Kontrast mind. 7:1 wählbar
- 3 Farbfehlsichtigkeiten, dazu Symbole: keine Information nur über Farbe
- Vorlesen aller Menüs mit max. 200 ms Verzögerung
- Einhändig spielbar: 2 Belegungen (links, rechts), Halten durch Tippen ersetzbar
- Spieltempo 50 bis 100 %, Zielhilfe und Fahrhilfe je 4 Stufen
- Blitzfilter: max. 3 Blitze je s, Kamerawackeln 0 bis 100 %

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLUI/Public und Private | Inhalte: Content/SL/UI/098_Barrierefreiheit/
- USLAccessibilitySettings (UObject, über USLGraphicsSettings gespeichert)
- USLScreenReaderBridge, USLSoundVisualizer: Töne als Richtungssymbole
- USLAssistSubsystem: Zielhilfe, Fahrhilfe, Tempo, Überspringen
- USLMenuRoot: alle Einstellungen aus Modul 003, 030 und 092
- Data Assets und Inhalte: WBP_Settings_*, WBP_FirstStart, DA_AccessPreset_* (5), DA_ColorScheme_* (4)
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Vorgaben bauen: Sehen, Hören, Bewegung, Denken, Alles aus
2. Schriftgröße über ein zentrales Stilsystem steuern, Überlauf automatisch prüfen
3. Vorlesen über die Plattform-Schnittstelle anbinden [PRÜFEN: UMG Screen Reader in 5.9]
4. Geräusche sichtbar machen: Richtung, Art, Stärke für 12 wichtige Klänge
5. Schnelle Tastenfolgen und Zeitdruck abschaltbar machen
6. Aufgabenanzeige: letzter Stand, nächster Schritt, Zusammenfassung der Handlung
7. Mit mind. 8 betroffenen Testern prüfen und Ergebnisse einarbeiten
8. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[098] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. WBP_FirstStart als erstes Widget im Spielstart setzen
2. Project Settings > User Interface > DPI Scaling: Kurve für 720p bis 2160p prüfen
3. Je Bedienelement Accessible Text im Details-Panel eintragen
4. Farbfilter unter Widget Reflector und Color Deficiency Preview kontrollieren
5. PIE: sl.Access.Preset Vision, danach 10 min nur mit einer Hand spielen

7. ASSETS UND QUELLEN
- Symbole für Klänge: eigene Zeichnungen
- Schrift mit klarer Unterscheidung von I, l und 1, offene Lizenz
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: im Budget von Modul 097 enthalten
- CPU: 0,05 ms (UI und Audio)
- VRAM: kein eigener Bedarf | RAM: max. 20 MB
- Messung wie in Master 5: Test-Build, 1440p, TSR Quality, Route 60 s, 3 Läufe

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.UI.098.TextOverflow: alle Fenster bei 200 % in 2 Sprachen → 0 abgeschnittene Texte
2. SL.UI.098.ContrastAll: alle Stile messen → mind. 4,5:1, Hochkontrast 7:1
3. SL.UI.098.FlashLimit: Gewitter und Kampf mit Filter → max. 3 Blitze je s
4. SL.UI.098.OneHand: Mission A1_01 mit linker Belegung → abschließbar
5. SL.UI.098.ColorOnly: Bildschirmfotos in Graustufen → alle Hinweise unterscheidbar
6. SL.UI.098.ScreenReader: 100 zufällige Bedienelemente → 100 mit sinnvollem Text

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Hilfen sperren nie Erfolge oder Inhalte.
- Größere Schrift verdeckt das Ziel: Untertitelhintergrund und Lage einstellbar.
- Spieltempo 50 % verändert Musik und Physik: Ton ausgleichen, Fahrwerte prüfen.

11. ABNAHME-CHECKLISTE
[ ] 8 Tester mit Einschränkung beenden Akt 1
[ ] Jede Option hat Vorschau und verständlichen Text
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Budget eingehalten oder Abweichung begründet
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 098

##### ANFANG MODUL 099
MODUL 099: OPTIMIERUNG
Meilenstein M6 (Release) | Bereich SLTests | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Bringe das gesamte Spiel auf dem Zielsystem dauerhaft unter 16,6 ms und unter die Speichergrenzen.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: alle Module 001 bis 098
- Nutzt: ISLStreaming (Modul 010): RequestPreload(FVector, float RadiusCm), IsReady(FVector) bool
- Nutzt: ISLWorldClock (Modul 002): GetGameHour() float, GetGameDay() int32, SetTimeScale(float)
- Nutzt: ISLWeather (Modul 023): GetWeather() FSLWeatherState, RequestWeather(ESLWeather, float TransitionSec)

3. FUNKTIONEN MIT MESSWERTEN
- Mittel max. 16,6 ms, 99. Perzentil max. 20 ms, kein Stopp über 50 ms in 2 h
- GPU max. 16,0 ms verteilt nach Master 5, CPU max. 13,0 ms
- VRAM max. 9.500 MB, RAM max. 14.980 MB, Zuwachs max. 150 MB in 4 h
- 12 Messrouten: 3 Metropolen, Wüste, Sumpf, Gebirge, Küste, Unterwasser, Flug, Kampf, Verfolgung, Nachtregen
- Shader-Stopps: 0 über 20 ms nach dem Vorwärmen, Vorwärmen max. 4 min
- Installationsgröße max. 120 GB, Start bis Menü max. 25 s
- Kleinste Ausstattung: RTX 3060, 16 GB RAM, 1080p mit 60 FPS auf Niedrig

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLTests/Public und Private | Inhalte: Content/SL/Tests/099_Optimierung/
- Tools/Perf/RunAll.ps1, Tools/Perf/Compare.py
- SLTests: USLPerfRoute erweitern, FSLMemoryWatch
- USLSignificancePolicy: Wichtigkeit je Objekt aus Größe, Nähe, Rolle
- Docs/Perf/Bericht_<Datum>.md
- Data Assets und Inhalte: DA_PerfRoute_* (12), DA_SignificanceRules, PSO-Dateien für das Vorwärmen
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Alle 12 Routen messen und Tabelle je Modul gegen Master 3 ausgeben
2. Die 10 größten Überschreitungen nach Gewinn durch Aufwand ordnen
3. GPU: Überdeckung, Schattenrauschen, Lumen-Szene, teure Materialien, Haare prüfen
4. CPU: Ticks zählen, Arbeit auf Worker legen, Aktualisierung nach Wichtigkeit senken
5. Speicher: Size Map, doppelte Texturen, harte Referenzen, ungenutzte Data Layer
6. PSO-Vorwärmen einrichten und Lücken aus Testläufen sammeln
7. Nach jeder Änderung Vergleich fahren, Verschlechterung über 2 % ablehnen
8. 4-h-Dauertest mit Zufallsspieler laufen lassen
9. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[099] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Unreal Insights starten: Tools > Run Unreal Insights, Aufnahme mit -trace=default,gpu,memory
2. Konsole: csvprofile start, Route fahren, csvprofile stop
3. Tools > Audit > Statistics und Size Map für die 5 größten Zellen öffnen
4. ProfileGPU auslösen (Strg+Umschalt+Komma) an den 3 teuersten Stellen
5. Project Settings > Packaging: PSO-Precaching und IoStore-Kompression prüfen

7. ASSETS UND QUELLEN
- Keine neuen Assets. Ersatz für zu große Assets dokumentieren.
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: kein eigenes Laufzeitbudget
- VRAM: kein eigener Bedarf | RAM: kein eigener Bedarf

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Tests.099.AllRoutes: 12 Routen je 3 Läufe → Mittel und 99. Perzentil im Ziel
2. SL.Tests.099.MemoryLeak: 4 h Dauertest → Zuwachs max. 150 MB
3. SL.Tests.099.HitchCount: 2 h freies Spiel → 0 Stopps über 50 ms
4. SL.Tests.099.MinSpec: RTX 3060, 1080p, Niedrig → Mittel max. 16,6 ms
5. SL.Tests.099.VisualDiff: 200 Vergleichsbilder vor und nach Optimierung → sichtbare Abweichung max. 2 %
6. SL.Tests.099.LoadTimes: 20 Starts und 20 Schnellreisen → max. 25 s und max. 8 s

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Messen im Editor täuscht. Nur Test-Builds zählen.
- Mittelwert gut, Stopps schlecht: immer das 99. Perzentil mit ansehen.
- Optimierung bricht Verhalten: nach jeder Änderung den Volltest aus Modul 008 starten.
- Reserve von 0,6 ms GPU und 3,6 ms CPU nicht als Budget verplanen.

11. ABNAHME-CHECKLISTE
[ ] Bericht zeigt alle 98 Module mit Soll und Ist
[ ] Kein Modul liegt ohne Begründung über Budget
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 6 Tests grün, Messwerte in STATUS.md
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 099

##### ANFANG MODUL 100
MODUL 100: GESAMTTEST UND RELEASE
Meilenstein M6 (Release) | Bereich SLTests | gilt zusammen mit Teil 2 (Master)
Lies zuerst Docs/STATUS.md. Fehlt ein Vorgänger, melde das und stoppe.

1. ZIEL
Prüfe das ganze Spiel, behebe die letzten Fehler und bereite eine rechtlich und technisch saubere Veröffentlichung vor.

2. VORGÄNGER UND SCHNITTSTELLEN
- Vorgänger: alle Module 001 bis 099
- Nutzt: ISLSaveable (Modul 004): GetSaveId() FName, WriteSave(FArchive&), ReadSave(FArchive&, int32 Version)
- Nutzt: ISLMission (Modul 085): StartMission(FName), GetState(FName) ESLMissionState

3. FUNKTIONEN MIT MESSWERTEN
- 0 Fehler der Klasse A (Absturz, Verlust), max. 10 der Klasse B, max. 100 der Klasse C
- Absturzrate max. 0,1 % der Sitzungen, mind. 500 h Testspiel
- 280 Missionen je 20-mal automatisch, 100 % Abschluss
- 4 komplette Durchläufe von Hand, jedes Ende 1-mal, Hauptgeschichte 35 bis 45 h
- 12 PC-Kombinationen aus 3 Grafikherstellern, Windows 11
- LICENSES.csv deckt 100 % aller Fremddateien ab
- Update am ersten Tag max. 5 GB, spätere Updates max. 2 GB

4. KLASSEN, DATEIEN, DATA ASSETS, EREIGNISSE
- Code: Source/SLTests/Public und Private | Inhalte: Content/SL/Tests/100_Gesamttest-und-Release/
- Tools/Release/Build.ps1, Tools/Release/Verify.py
- SLTests: USLSoakPlayer (Zufallsspieler), FSLSaveCompatibilitySuite
- Docs/Release/Checkliste.md, Bekannte_Fehler.md, Rechtsnachweis.md
- USLCrashReporter-Einstellungen mit Einwilligung
- Data Assets und Inhalte: Shipping-Konfiguration, Store-Bilder, Trailer-Szenen, Altersfreigabe-Unterlagen
- Ereignisse: keine aus Master 4.3

5. ABLAUF
1. Inhaltsstopp setzen: danach nur Fehlerbehebung mit Test
2. Volltest aller 99 Module starten, Ergebnisse in eine Liste mit Klasse A, B, C führen
3. Fehler nach Schwere und Häufigkeit abarbeiten, täglich neuer Kandidat
4. Speicherstände aus M3, M4 und M5 im Kandidaten laden
5. Rechte prüfen: Fremddateien, Musik, Stimmen, Namen, Marken, Ähnlichkeit zu anderen Spielen
6. Altersfreigabe beantragen (USK und IARC), Inhalte vollständig angeben
7. Datenschutz: Berichte nur nach Zustimmung, Löschweg, Datenschutztext von Fachleuten prüfen lassen
8. Engine-Lizenz und Abgaben prüfen [PRÜFEN: aktuelle Epic-EULA]
9. Freigabe durch 3 Rollen: Technik, Inhalt, Recht. Danach Tag M6 und Paket signieren
10. Tests ausführen, Budget messen, Abnahme ausfüllen, Docs/STATUS.md aktualisieren, Commit „[100] …“ vorschlagen

6. HANDARBEIT IM EDITOR, KLICK FÜR KLICK
1. Platforms > Windows > Shipping wählen > Package Project
2. Project Settings > Packaging: For Distribution an, Debug-Dateien ausschließen
3. Project Settings > Description: Name, Version 1.0.0, Copyright eintragen
4. Paket auf einem PC ohne Entwicklungswerkzeuge installieren und starten
5. Store-Seite im Entwicklerportal anlegen, Bilder nur aus dem echten Spiel

7. ASSETS UND QUELLEN
- Trailer und Bilder: ausschließlich Aufnahmen aus dem Release-Kandidaten
- Musik im Trailer: Rechte für Werbung gesondert nachweisen
- Jede Fremddatei mit Quelle, Lizenz und Datum in Docs/LICENSES.csv eintragen

8. BUDGET
- GPU: kein eigenes Laufzeitbudget
- CPU: kein eigenes Laufzeitbudget
- VRAM: kein eigener Bedarf | RAM: kein eigener Bedarf

9. TESTS (Name, Aktion, erwartetes Ergebnis)
1. SL.Tests.100.SoakTest: 20 PCs, 24 h Zufallsspieler → Absturzrate max. 0,1 %
2. SL.Tests.100.MissionSweep: 280 Missionen, 20 Läufe → 5.600 von 5.600 abgeschlossen
3. SL.Tests.100.SaveCompat: 60 alte Stände laden → 60 spielbar
4. SL.Tests.100.CleanInstall: Installation auf leerem Windows → Start ohne Zusatzsoftware
5. SL.Tests.100.LicenseAudit: Paketinhalt gegen LICENSES.csv → 0 Dateien ohne Nachweis
6. SL.Tests.100.NoDebug: Shipping-Paket durchsuchen → 0 Befehle mit sl. und 0 Testkarten
7. SL.Tests.100.UpdatePath: Version 1.0.0 auf 1.0.1 → Spielstand erhalten, max. 2 GB

10. SONDERFÄLLE UND TYPISCHE FEHLER
- Letzte Änderung vor Freigabe ohne Volltest: verboten, auch bei einer Zeile.
- Virenscanner meldet unsignierte Datei: Zertifikat rechtzeitig beantragen, 2 bis 4 Wochen.
- Echte Personen, Marken oder Orte versehentlich im Spiel: Sichtprüfung aller Schilder und Texte.
- Kein Release bei offenem Rechtsnachweis, auch wenn die Technik fertig ist.

11. ABNAHME-CHECKLISTE
[ ] Checkliste vollständig unterschrieben
[ ] Rückfallplan: vorherige Version in max. 30 min wieder verfügbar
[ ] Docs/STATUS.md zeigt 100 von 100 Modulen als abgenommen
[ ] Build ohne Fehler und Warnungen, Protokoll liegt vor
[ ] Alle 7 Tests grün, Messwerte in STATUS.md
[ ] Alle Punkte mit [PRÜFEN] geklärt

12. PFLICHT: VOLLSTÄNDIGER, KOMPILIERBARER CODE
Gib jede Datei aus Abschnitt 4 vollständig aus: .h, .cpp, Ergänzungen in Build.cs, Tests in Source/SLTests. Keine Auslassungen, kein Pseudocode, kein TODO. Nutze nur Engine-Funktionen, die du im Header der installierten Version findest, und markiere Unsicheres mit [PRÜFEN]. Behaupte ohne Protokoll nie, dass etwas kompiliert oder besteht. Nenne am Ende den Build- und den Testbefehl.
##### ENDE MODUL 100
