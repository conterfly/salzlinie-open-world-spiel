# Übergabe an den nächsten Entwickler (Codex oder ein anderer KI-Agent)

Projekt: SALZLINIE (Arbeitstitel), ein Open-World-Spiel in Unreal Engine 5.9 mit C++. Es entsteht Modul für Modul, 100 Module insgesamt.
Der Auftraggeber programmiert nicht. Antworte auf Deutsch, kurz und in einfachen Worten. Editor-Schritte immer als Klickliste.

## Zuerst lesen

1. `Docs/WUENSCHE.md`: Wünsche und Entscheidungen. Geht bei Widerspruch vor.
2. `Docs/STATUS.md`: Stand je Modul, Schnittstellen, Handarbeit, offene Punkte.
3. `Docs/SALZLINIE.md`: Regelwerk und alle Modulbeschreibungen. Nur Teil 1, Teil 2 und den Abschnitt des aktuellen Moduls lesen (`ANFANG MODUL 0xx`). **Diese Datei nie ändern.**

`Docs/MASTER.md` ist veraltet. Nicht danach arbeiten, aber auch nicht löschen.

## Stand vom 29.12.2026

- Der neueste Stand liegt auf dem Zweig `modul/042-autos`, **nicht** auf `main`. Jeder Modulzweig baut auf dem vorigen auf.
- Geschrieben sind 26 Module: 001–011, 013, 015, 021–023, 025–031, 034, 041, 050.
- **Noch nichts davon lief je in echtem Unreal.** Geprüft wurde nur mit einem selbst gebauten Ersatz für die Engine, der nicht im Repo liegt. Alle Module gelten deshalb als „ungeprüft“.
- 042 (Autos) ist geschrieben, aber nicht abgeschlossen. Was fehlt, steht in `Docs/STATUS.md` bei den offenen Punkten zu 042.

## Reihenfolge der Arbeit

1. Gibt es ein Protokoll von `Pruefen.bat` (ZIP oder Ordner `Saved/Protokolle`), kommen dessen Fehler zuerst. Kein neues Modul, solange der Build rot ist.
2. Modul 042 abschließen.
3. Danach 051 Massensimulation, 055 Verkehr, 056 Fußgängerwege, 057 Reaktionen, 092 Umgebung und Raumklang, 093 Fahrzeugklang, 097 Karte und HUD.
4. Dann der Reihe nach laut Tabelle in `Docs/STATUS.md`. Ski und Bergsport ganz zum Schluss.

Ohne Rückfrage von Modul zu Modul weiterarbeiten, bis der Auftraggeber „Stopp“ schreibt. Annahmen treffen und als offenen Punkt eintragen.
Nur fragen, wenn etwas gelöscht, bezahlt oder veröffentlicht würde.

## Ablauf je Modul

1. Eigener Zweig `modul/0xx-kurzer-name`, abgezweigt vom vorigen Modulzweig.
2. Modulbeschreibung und Schnittstellen der Vorgänger lesen.
3. Vollständiger Code samt Tests in `Source/SLTests`. Keine Auslassungen, kein TODO, kein Pseudocode.
4. Bauen und testen, wenn Unreal da ist: `Tools/Build.ps1`, dann `Tools/Test.ps1 -Filter SL.<Bereich>.0xx`. Alles zusammen: `Pruefen.bat`.
5. `Docs/STATUS.md` ergänzen: Tabelle, Schnittstellen, Handarbeit, offene Punkte. Neue Fremddateien in `Docs/LICENSES.csv`.
6. Commit `[0xx] Titel: …` und Push auf den Modulzweig. Kein Push und kein Merge nach `main`, kein Pull Request ohne Auftrag.

Nie behaupten, dass etwas kompiliert oder ein Test besteht, wenn kein echtes Protokoll vorliegt. Unsichere Engine-Funktionen mit `[PRÜFEN]` markieren.

## Was der Auftraggeber will

- Autos kommen fertig von Fab (zuerst „City Sample Vehicles“ von Epic), Menschen aus MetaHuman. **Karosserie, Türen, Lampen, Anzeigen, Lack, Schmutz und Innenraum stecken in den Modellen und werden nicht nachgebaut.** Der Code verbindet sie nur mit dem Spiel.
- Nur beste Qualität. Kein Low Poly, kein Comic-Stil.
- Zuerst Action: Missionen, Autos, Verfolgungen, Überfälle, Freiheit. Der Lebenssimulator darunter ist immer freiwillig. Spaß geht vor Realismus.
- Zuerst ein Strandviertel in Los Angeles mit voller Tiefe. Rund 70 % der Häuser sollen betretbar sein. Kein Miami.
- Echte Städtenamen sind gewollt, die alten IDs im Code bleiben. Firmen, Marken und Personen sind erfunden, nichts aus anderen Spielen.
- Die Story schreibt der Auftraggeber selbst. Hier entstehen nur die Systeme dafür.

## Feste Grenzen

- Fab-Pakete mit dem Vermerk „NoAI“ (KI nein) nie an eine KI geben, weder als Datei noch als Bild. Liste: `Docs/FAB_LISTE.md`.
- Nichts kaufen und nichts herunterladen, was eine Lizenz annimmt. Das macht der Auftraggeber.
- Das Repo ist öffentlich: keine Schlüssel, Passwörter, persönlichen Daten, gekauften Pakete oder Story-Notizen hochladen.
- Keinen Engine-Quelltext ins Repo kopieren.

## Regeln für den Code

- 14 C++-Module mit Vorsilbe `SL`. `SLCore` kennt kein anderes SL-Modul. Die übrigen Spielmodule kennen nur `SLCore` und Engine-Module, nie einander. Nur `SLTests` und `SLEditor` dürfen alle kennen, `SLEditor` aber nicht `SLTests`.
- Verbindung zwischen Bereichen nur über `USLServices::Find<ISLName>(this)` (nie null) und `USLEventBus`. Schnittstellen nur erweitern, nicht umbauen, und in `Docs/STATUS.md` eintragen.
- Bezeichner englisch, Kommentare deutsch. Log- und Testtexte in ASCII ohne Umlaute. Texte im Spiel über `NSLOCTEXT`.
- Eine Klasse je Datei, `UPROPERTY` mit `TObjectPtr`, keine Gestaltungswerte im Code, sondern in Data Assets oder CSV unter `SourceData`.
- Zahlenfelder tragen ihre Einheit im Namen (`MassKg`, `WidthM`) und haben `ClampMin` und `ClampMax`. Der eigene Validator prüft das.
- CSV: Semikolon, Dezimalkomma, UTF-8 mit BOM.
- Assets legt `USLCreateAssetsCommandlet` an. Neue Ordner brauchen eine Zeile `+DirectoriesToAlwaysCook` in `Config/DefaultGame.ini`.
- Konsolenbefehle heißen `sl.<Kategorie>.<Aktion>` und stehen in `#if WITH_SL_DEBUG`.
- Kein Tick ohne Kommentar, warum er nötig ist. Messung mit `SL_TIMING_SCOPE`.
- Unity-Build: Namen in anonymen Namensräumen müssen je Modul eindeutig sein.
