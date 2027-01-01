# Salzlinie auf deinem PC: Klick für Klick

Für Windows 11 mit RTX 5070 und 32 GB RAM. Mach die Schritte von oben nach unten. Du musst nichts programmieren.

Die meiste Zeit lädt der PC nur. Rechne mit einem halben Tag, bei dem du ab und zu klickst.
Zeiten und Größen sind Schätzungen, bei dir kann es abweichen.

## Schritt 1: Platz prüfen (1 Minute)

1. **Windows-Explorer** öffnen (gelber Ordner unten in der Leiste).
2. Links auf **Dieser PC** klicken.
3. Unter jeder Festplatte steht „… GB frei von …“.

Gebraucht werden etwa **150 GB frei**, am besten auf einer SSD:

Was | Etwa
--- | ---
Unreal Engine | 60 bis 80 GB
Visual Studio | 20 GB
Salzlinie mit allen Pflanzen und Zwischenspeicher | 40 GB

Ist weniger frei: Schreib mir die Zahl, bevor du anfängst.

## Schritt 2: Grafiktreiber (10 Minuten)

1. **NVIDIA App** öffnen. Fehlt sie: auf nvidia.com nach „NVIDIA App“ suchen, laden, installieren.
2. Links auf **Treiber**. Gibt es ein Update, auf **Herunterladen**, dann **Installieren**.
3. PC neu starten.

## Schritt 3: Visual Studio (30 bis 60 Minuten)

Das Programm übersetzt meinen Code in ein laufendes Spiel. Du musst es später nie öffnen. Es ist kostenlos.

1. Auf visualstudio.microsoft.com die **Community**-Version **Visual Studio 2026** laden und starten.
2. Es öffnet sich eine Seite mit vielen Kästen („Workloads“). Diese drei anhaken:
   - **.NET-Desktopentwicklung**
   - **Desktopentwicklung mit C++**
   - **Spieleentwicklung mit C++**
3. Oben auf den Reiter **Einzelne Komponenten** klicken. Ins Suchfeld nacheinander eintippen und anhaken:
   - `22621` → **Windows 11 SDK (10.0.22621.0)**
   - `14.50` → **MSVC v14.50 … x64/x86-Buildtools**. Gibt es mehrere, die ohne „ARM64“ und ohne „Spectre“.
4. Unten rechts auf **Installieren**.
5. Danach den PC neu starten.

Hast du schon Visual Studio 2022? Dann geht das auch: **Visual Studio Installer** öffnen, **Aktualisieren**
(mindestens Version 17.14), dann **Ändern** und dasselbe anhaken, statt `14.50` aber `14.44`.

## Schritt 4: Unreal Engine 5.9 (1 bis 3 Stunden, je nach Internet)

1. **Epic Games Launcher** öffnen. Fehlt er: auf epicgames.com oben rechts **Herunterladen**. Mit deinem Epic-Konto anmelden.
2. Links auf **Unreal Engine**, dann oben auf **Bibliothek**.
3. Neben **Engine-Versionen** auf das **+**. An der neuen Kachel auf die kleine Zahl klicken und **5.9.x** wählen.
4. Auf **Installieren**, den Ordner lassen, wie er ist, oder eine Festplatte mit mehr Platz wählen.
5. **Wichtig, noch vor dem Start:** auf **Optionen** klicken.
   - **Engine Source** (Engine-Quellcode): **Haken an**. Ohne ihn geht nichts.
   - **MetaHuman Creator Core Data**: **Haken an**. Das brauchst du für die Menschen.
   - Starter Content, Templates, Android, iOS, Linux und die anderen Plattformen: Haken aus, das spart viel Platz.
6. **Übernehmen**, dann **Installieren**.

Haken vergessen? Bei der Kachel auf den kleinen Pfeil neben **Starten**, dann **Optionen**, dort nachholen.

## Schritt 5: Salzlinie laden (10 Minuten)

Nimm GitHub Desktop, **nicht** den Knopf „Download ZIP“ auf der Webseite. In dem ZIP fehlen Bilder.

1. Auf desktop.github.com **GitHub Desktop** laden und installieren.
2. Beim ersten Start mit deinem GitHub-Konto anmelden.
3. **File** > **Clone repository…** > Reiter **URL**.
4. Oben eintragen: `https://github.com/conterfly/salzlinie-open-world-spiel`
5. Unten bei **Local path** einen kurzen Ordner **ohne Leerzeichen und ohne Umlaute**, zum Beispiel `D:\Dev\Salzlinie`
   (oder `C:\Dev\Salzlinie`, wenn du nur eine Festplatte hast).
   Nicht den Desktop, nicht „Dokumente“ und nicht OneDrive.
6. **Clone**. Fragt es nach „Git LFS“, auf **Initialize** klicken.
7. Oben in der Mitte auf **Current branch**. In der Liste **`modul/042-autos`** wählen.
   Nenne ich dir im Chat einen neueren Zweig, nimm den.

## Schritt 6: Alles bauen lassen (1 bis 2 Stunden, ohne dich)

1. Unreal muss **geschlossen** sein.
2. In GitHub Desktop: **Repository** > **Show in Explorer**.
3. Doppelklick auf **`Pruefen.bat`**. Ein schwarzes Fenster geht auf. Lass es einfach laufen.
   Es baut den Code, lässt die Pflanzen wachsen, legt die Karten an und testet alles.
4. Am Ende steht je Zeile **GRÜN** oder **ROT**, darunter „Diese Datei bitte schicken“ mit einem Pfad.

**Rot ist beim ersten Mal normal.** Ich konnte bisher nichts in echtem Unreal testen.

5. Den Ordner `Saved\Protokolle` öffnen und die neueste Datei **`Protokoll_….zip`** hier in den Chat ziehen.
   Ich lese sie, behebe die Fehler und sage dir Bescheid.

## Schritt 7: Eine neue Fassung holen (1 Minute, immer wieder)

1. GitHub Desktop öffnen. Oben auf **Fetch origin**, danach auf **Pull origin**.
2. Doppelklick auf `Pruefen.bat`. Ab jetzt geht es viel schneller, weil nur Neues gebaut wird.
3. ZIP schicken.

So machen wir das, bis alles grün ist.

GitHub Desktop zeigt links viele geänderte Dateien an. Das sind Bäume, Karten und Ähnliches, die dein PC selbst erzeugt hat.
Dort bitte **nichts** anklicken, vor allem nicht **Commit** oder **Discard**.

## Schritt 8: Reinschauen (wenn „Bauen“, „Assets anlegen“ und „Karten anlegen“ grün sind)

1. Doppelklick auf **`Salzlinie.uproject`** im Salzlinie-Ordner. Beim ersten Mal dauert es bis zu 30 Minuten, unten rechts zählt
   „Compiling Shaders“ herunter. Der PC wird dabei warm und laut, das ist richtig so.
2. Die Karte **L_Veyara** geht von selbst auf. Falls nicht: unten auf **Content Drawer**, dann **Content > SL > World**,
   Doppelklick auf **L_Veyara**.
3. Oben auf den grünen **Pfeil** (Play).

Taste | Was passiert
--- | ---
W A S D | laufen, im Auto fahren
Umschalt | sprinten
Leertaste | springen, im Auto Handbremse
E | ein- und aussteigen
F1 | Menü zum Ausprobieren: Wetter, Uhrzeit, Orte
Esc | beenden

Willst du ein Auto: Taste **Ö** drücken, `sl.Vehicle.Spawn 1` eintippen, Eingabetaste.

## Wenn etwas klemmt

Was du siehst | Was du tust
--- | ---
„Unreal Engine 5.9 nicht gefunden“ | Schritt 4 zu Ende bringen, danach den PC neu starten
„Der Engine fehlt der Quellcode“ | Schritt 4, Punkt 5: Haken bei **Engine Source** nachholen
„Der Unreal-Editor läuft noch“ | Unreal schließen, `Pruefen.bat` noch einmal
„Symbol nicht lesbar … Git LFS“ | GitHub Desktop: **Repository** > **Open in Command Prompt**, `git lfs pull` eintippen, Eingabetaste
Windows warnt vor `Pruefen.bat` | **Weitere Informationen** > **Trotzdem ausführen**
Fehler mit „MSVC“, „Visual C++“ oder „toolchain“ | Schritt 3 noch einmal vergleichen, dann ZIP schicken
Irgendetwas anderes | ein Foto vom Bildschirm und das ZIP schicken

Lösche nichts selbst, auch wenn es doppelt aussieht. Frag mich vorher.
