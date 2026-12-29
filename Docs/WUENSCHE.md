# Wünsche und Entscheidungen

Was nach dem Plan in `Docs/SALZLINIE.md` dazugekommen ist. Der Plan selbst bleibt unverändert.
Widerspricht er dieser Datei, gilt diese Datei. Stand: 29.12.2026

## Entschieden

- Die Karte wird 200 km² groß statt 150 km², also 20 x 10 km statt 15 x 10 km.
- Vorbild ist eine Mischung aus Kalifornien und Florida: Küstenmetropolen, Wüste, rote Schluchten, hohe Berge, Sümpfe, tropische Inseln.
  Städte und Landschaften heißen wie die echten, Straßen und Gebäude sind selbst entworfen, siehe „Namen“.
- Jede Pflanze ist ein eigenes, einzeln gewachsenes 3D-Modell oder sieht an ihrem Platz einmalig aus.
- Fertige Modelle kommen nur in bester Qualität ins Spiel. Low Poly, Comic-Stil und Ähnliches sind ausgeschlossen, siehe `Docs/FAB_LISTE.md`.
- Gebaut wird zuerst das Strandviertel von Los Angeles mit voller Tiefe, danach der Rest der Stadt. San Francisco und Las Vegas folgen erst, wenn das steht.
  Das ist ein Vorschlag, dem noch niemand widersprochen hat.
- Menschen kommen von MetaHuman, Autos aus fertigen Paketen von Epic und Fab. Dafür entstehen keine eigenen Modelle im Code. Die Menschen entstehen am PC im MetaHuman Creator, sobald das Projekt dort läuft.
  Der Code liefert alles, was sie zum Leben bringt, und nimmt ein Modell über eine Zuordnungstabelle auf.
  Auch Türen, Lampen, Anzeigen, Lack, Schmutz und Innenraum stecken in den Auto-Modellen. Der Code baut sie nicht nach, er bewegt und schaltet sie nur.
- Straßen sollen besonders echt aussehen: Asphalt mit Rissen, Flicken und Spuren, dazu Sonne, Nässe und Hitze.

## Regionen (Vorschlag)

Region | Fläche im Plan | Fläche neu | Charakter
--- | --- | --- | ---
Port Halden | 36 zusammen | 16 | Küstenmetropole: Strand, Palmen, Boulevards, Villen am Hang
Nordkai | | 12 | Bucht mit Hafen, steile Straßen, Nebel, große Brücke
Monte Brasa | | 12 | Metropole mitten in der Wüste
12 Kleinstädte | 12 | 14 | Strandorte, Raststätten, Bergdörfer, Fischerorte
Wüste | 24 | 32 | Salzpfanne unter dem Meeresspiegel, Dünen, Kakteen, Joshua Trees
Canyon | 0 | 20 | Rote Schluchten und Tafelberge mit Fluss und Delta
Gebirge | 22 | 30 | Nadelwald, Mammutbäume, Schnee auf den Gipfeln
Sümpfe | 14 | 18 | Mangroven, Sumpfzypressen, Sägegras
Inseln | 8 | 10 | Tropische Inselkette mit Brücken
Meer | 34 | 36 | Korallenriffe, Algenwald, Steilwand
**Summe** | **150** | **200** |

## Namen

Die Metropolen und Landschaften bekommen echte Ortsnamen statt der erfundenen aus dem Plan. Im Code bleiben die alten IDs, geändert wird nur, was der Spieler liest.

Bisher | Neu
--- | ---
Port Halden | Los Angeles
Nordkai | San Francisco
Monte Brasa | Las Vegas
Wüste | Mojave
Canyon | Grand Canyon
Gebirge | Sierra Nevada
Sümpfe | Everglades
Inseln | Florida Keys

- Frei erfunden bleiben Firmen, Marken, Vereine, Behörden, Wappen und Personen. Geschützte Wahrzeichen und Logos werden nicht nachgebaut.
- Namen und Karten aus anderen Spielen werden nicht benutzt.
- Miami kommt nicht dazu. Es bleibt bei drei Metropolen.
- Vor einem Verkauf prüft ein Anwalt die Namen.

## Leitsatz

Salzlinie ist ein Actionspiel in einer offenen Welt: Missionen, Autos, Verfolgungen, Überfälle und volle Freiheit kommen zuerst.
Darunter liegt ein Lebenssimulator, den man nutzen kann, aber nie nutzen muss. Die Hauptfigur ist kriminell und führt später ein eigenes Geschäft.

- **Balance:** Nichts Alltägliches ist Pflicht. Wer nie putzt, kocht oder einkauft, verpasst nur kleine Vorteile und wird nicht bestraft.
  Das Spiel erinnert höchstens leise daran. Bedürfnisse geben einen Bonus, wenn man sich kümmert, und bremsen nie eine Mission.
- Im Zweifel gewinnt der Spaß gegen den Realismus: kurze Wege, schneller Neustart, keine langen Animationen, die man nicht abbrechen kann.

- Zwei Dinge gehen vor: größtmöglicher Realismus und eine riesige Auswahl an Möglichkeiten. Der Spieler entscheidet, was er mit seinem Tag macht.
- Alltag, Geschäft und Verbrechen greifen ineinander: Das Geschäft bringt Geld und Tarnung, Taten haben Folgen für Ruf, Kunden, Bekannte und Polizei.
- Fast jedes Ziel lässt sich auf mehreren Wegen erreichen: kaufen, verdienen, überreden, stehlen.
- Die Story kommt vom Auftraggeber. Bis dahin entstehen nur die Systeme dafür, keine eigene Handlung.

## Der Maßstab: ein Morgen im Spiel

So kann ein ruhiger Morgen aussehen, wenn der Spieler Lust darauf hat. Er zeigt, wie genau die Welt sein soll, nicht was man tun muss.

1. Die Figur wacht müde auf, reckt sich, knackt mit den Fingern und schlurft los. Müdigkeit sieht man an Haltung, Blick und Tempo.
2. Sie zieht sich an, wenn der Spieler will: Kleidungsstücke einzeln aus dem Schrank.
3. Sie macht Kaffee und kocht: echte Zutaten, Geräte und Handgriffe, das Ergebnis hängt davon ab, wie gut man es macht.
4. Der Kühlschrank wird leer. Morgen haben die Läden zu, also muss man heute einkaufen. Läden haben Öffnungszeiten, Ruhetage und Bestände.
5. Vorher eine Runde durch den Park. Dort lebt alles sein eigenes Leben.
6. Die Figur muss mal und verschwindet im Gebüsch, von hinten gezeigt und ohne Nacktheit. Wer es sieht, reagiert.
7. Büsche und Äste biegen sich zur Seite, federn zurück, bremsen und kosten Kraft. Niemand läuft durch einen Busch hindurch, und niemand rutscht an ihm entlang. Wer gegen einen Baum rennt, prallt ab, und die Krone wackelt.

Daraus folgt für alles:

- Körper berühren die Welt wirklich: Hände greifen, Schultern streifen, Äste geben nach. Gewicht, Schwung und Anstrengung sind zu sehen. Keine Animation läuft einfach ab, ohne auf die Umgebung zu achten.
- Hunger, Müdigkeit und Laune gibt es nur als kleine Boni. Wer sie nicht beachtet, spielt ganz normal weiter. Sie lassen sich abschalten.
- Alltägliches geht immer, muss aber nie. Jede Handlung lässt sich abbrechen oder überspringen.
- Überall gibt es Minispiele und Kleinigkeiten zu entdecken, passend zum Ort.

## Freizeit und Beziehungen

- Freunde und eine feste Beziehung, die sich durch gemeinsame Zeit verbessert: Kino, Angeln, Jetski, Yacht, Essen gehen, Ausflüge.
- Die eigene Bleibe lässt sich Stück für Stück renovieren. Man sieht den Fortschritt.
- Illegale Straßenrennen, Banküberfälle zu zweit, Untertauchen, wenn es zu heiß wird.
- Viele Aktivitäten, alle freiwillig. Familie erst ganz spät im Spiel.

## Boden und Physik

- Anspruch: eine Stufe über dem Besten, was es heute gibt. Das gilt für die ganze Welt, nicht nur für einzelne Orte oder Sportarten.
- Der Boden ist überall anders. Was er aushält, hängt ab von Bodenart, Wasser, Sonne, Schatten, Hang, Wärme und Wind.
- Trocken, feucht und durchnässt verhalten sich verschieden: trockener Sand ist weich, feuchter Sand trägt, nasse Erde wird Matsch, ausgetrocknete Erde hart und staubig.
- Schattige Stellen und Nordhänge bleiben länger nass, sonnige Stellen trocknen zuerst.
- Menschen, Tiere und Fahrzeuge spüren es: Einsinken nach Gewicht und Auflagefläche, Haftung, Tempo, Spuren, Geräusche, Staub und Spritzer.
- Schnee, Eis und Kies benutzen dieselbe Rechnung.

## Berge, Schnee und Bergsport

Der Schnee gehört zum Boden. Ski und Bergsport kommen ganz zum Schluss, wenn alles andere steht.

- Die Berge sollen richtig schön sein: hohe Gipfel, Grate, Felswände, Bergseen, Wald bis zur Baumgrenze, darüber Fels und Schnee.
- Schnee ist tief und echt. Wer geht, sinkt je nach Schnee und Gewicht ein und wird langsamer. Die Spur bleibt, bis neuer Schnee oder Wind sie füllt.
- Arten von Schnee: Pulver, fester Schnee, Matsch, Eis und gewalzte Piste. Sonne und Wärme tauen ihn, nachts friert er wieder.
- Schnee liegt auf Ästen, Dächern und Autos, rutscht ab und stiebt auf. An steilen Hängen können Lawinen abgehen.
- Ski und Snowboard: Schwünge, Kanten, Tempo, Sprünge, Stürze, Spuren im Schnee. Dazu ein Skigebiet mit Pisten, Lift, Verleih und Hütte, und freies Gelände.
- Bergsport: Wandern, Klettern mit Seil und Haken, Eisklettern, Abseilen, Schneeschuhe, Schlitten. Kälte und dünne Luft kosten Ausdauer.

## Pflanzen und Spuren

- Büsche weichen aus, wenn jemand hineinläuft, und bremsen ihn. Gras bewegt sich mit.
- Keine Wiese sieht aus wie die andere: Arten, Dichte, Größe, Neigung und Farbe wechseln von Ort zu Ort.
- Ein Feuer trocknet das Gras in seiner Umgebung aus. Es wird gelb, dann braun, dann schwarz.
- Bei langer Dürre trocknet die Landschaft langsam aus, nach Regen wird sie wieder grün. Bäume und Kakteen halten länger durch als Gras.
- Nasse Wiese, Matsch und Sand behalten Fußspuren. Matschige Schuhe hinterlassen Abdrücke auf Asphalt und in der Wohnung.
- An heißen Tagen setzt sich Staub an Fenster. Man kann sie putzen, und wer das Glas anfasst, hinterlässt Fingerabdrücke.
- Driften gibt Rauch und Reifenspuren.

## Dinge haben ein Innenleben

- Was man aufschneidet, anbohrt oder kaputt macht, zeigt, was drin ist. Schneidet jemand mit einer Machete in eine Agave, läuft der Saft heraus.
- Das gilt überall, nicht nur bei Pflanzen: Kiefern harzen, Feigen und Gummibäume geben Milchsaft, Kokosnüsse Wasser. Autos verlieren Öl, Kühlwasser und Benzin.
  Rohre, Flaschen, Fässer und Hydranten laufen aus.
- Der Saft ist echt nutzbar. Im Frühling kann man eine Birke anzapfen, ein Gefäß darunterstellen und bekommt Birkensaft. Im Sommer kommt nichts.
- Jede Flüssigkeit hat Farbe, Dicke und Menge, läuft nach unten, tropft, macht Flecken und trocknet. Eine Wunde im Baum bleibt sichtbar und heilt langsam.

## Menschen

- Jeder Bewohner hat Namen, Wohnung, Beruf, Tagesablauf und Gedächtnis. Wer ihm folgt, sieht ihn wirklich zur Arbeit gehen.
- Es sollen sehr viele sein. Sie reagieren auf den Spieler und sprechen ihn an.

## Häuser und Dinge

- Rund 70 % der Häuser sind begehbar, keine Wohnung ist kopiert. Die Einrichtung passt zu den Bewohnern: Beruf, Geld, Hobbys, viele Kleinigkeiten.
- Fernseher, Handys, rund 100 Getränke.
- Überall Läden, die man betreten kann: Friseur, Kleidung, Tankstelle, Waffenladen, Supermarkt, Imbiss, Restaurant, Bar, Autowerkstatt, Autohaus, Elektronik, Kino.
- Essen und Trinken geht im Laden, unterwegs und zu Hause.
- Abend auf der Couch: fernsehen oder an der Konsole zocken, auch zu zweit mit der Freundin. Die Spiele auf der Konsole sind eigene kleine Spiele.
- Kein Haus gleicht dem anderen.

## Fahrzeuge

- Alles von Kleinwagen bis Sportwagen, dazu Flugzeuge, Boote und ein großer Verkehrsflughafen mit Terminal.
- Kein Fahrzeug gleicht dem anderen: Farbe, Ausstattung, Kratzer, Schmutz und Kennzeichen sind verschieden.

- Für den Anfang reichen kostenlose Modelle von Fab, siehe `Docs/FAB_LISTE.md`. Später werden sie gegen eigene getauscht.

## Physik

- Dinge verhalten sich wie echt: Ein Basketball springt, rollt den Hang hinunter und platzt, wenn ein Auto darüberfährt.
- Tote Tiere verwesen über ein Jahr Spielzeit bis zum Skelett.

## Wasser

- Boote machen Wellen, Algen und Wasserpflanzen bewegen sich in der Strömung.
- Korallenriffe und Leben unter Wasser.
- Benzin oder zu viel Dünger verseuchen ein Gewässer, die Tiere im Umkreis sterben.

## Himmel

- Wolken sind echte Körper, durch die man fliegen kann. Licht bricht sich darin. (022 und 023 geschrieben)

## Wo das hingehört

Wunsch | Modul
--- | ---
Kartengröße, Regionen | 009, 010, 012, 016, 017, 018, 097
Einzeln gewachsene Pflanzen, ausweichende Büsche | 015
Fußspuren, Dreck an Schuhen, nasse Wiese | 026, 036, 062
Staub, Fingerabdrücke, Putzen | 026, 062
Reifenrauch und Reifenspuren | 026, 028
Eigenes Leben der Bewohner | 051, 052, 053, 054, 057
Begehbare, eigene Wohnungen | 014, 052, 080
Getränke, Läden, Handy | 079, 096
Eigenes Geschäft, Tarnung, Folgen von Taten | 060 bis 069 (Polizei und Recht), 078 bis 083, 088
Aufstehen, Recken, Müdigkeit, Bedürfnisse | 034, 039 (Bedürfnisse neu dazu), 052
Anziehen, Kochen, Kaffee, Wohnung benutzen | 014, 037, 079, 080, 084
Öffnungszeiten, Ruhetage, Bestände | 079
Körper und Pflanzen berühren sich | 015, 026, 034, 038
Konsole auf der Couch, Kino | 084, 014
Friseur, Kleidung, Tanke, Waffen, Essen | 079, 037, 076
Minispiele, Ausflüge, Rennen | 084
Beziehung, Freunde, Familie | 053 (Gedächtnis), 054, 084, 088
Bleibe renovieren | 080
Überfälle zu zweit, Untertauchen | 066, 074, 085
Bodenzustand je Stelle, Einsinken, Haftung | 026 (Rechnung), 009, 031, 041, 043, 044, 058
Schnee, Einsinken, Berge, Lawinen | 016 (Schneedecke statt höchstens 60 cm auch tiefer, Verwehungen), 023, 026
Ski, Snowboard, Skigebiet | ganz zum Schluss: 084, Bewegung aus 031 und 034
Klettern, Eis, Seil | 032
Echte Ortsnamen | 006, 012, 097
Einmalige Fahrzeuge | 042, 048, 049
Verkehrsflughafen | 012, 046
Ball, Dinge mit echter Physik | 020, 084
Verwesung | 058
Dürre und Austrocknen durch Feuer | 015 (trockene Farbe je Art), 026 (Wasser im Boden, Hitze), 020 (Feuer)
Saft, Harz, Anzapfen | 015 (Werte je Art), 020 (Schneiden), 076 und 079 (Saft als Getränk)
Auslaufende Autos, Rohre, Flaschen | 020, 049, 084
Bootswellen, Strömung, Algen, Riffe | 019, 024, 045
Verseuchtes Wasser | 019, 024, 058

## Bilder

- Von allem, was neu entsteht, gibt es ein Bild: jede Pflanze einzeln, jedes Haus, jedes Fahrzeug, jeder Ort.
- 2K (2560 x 1440) reicht, 4K ist nicht nötig.
- Solange kein Unreal läuft, sind es Vorschaubilder aus dem eigenen Rechner. Das steht immer dabei.

## PC für Tests

- RTX 5070, 32 GB DDR5, rund 200 GB freier Platz. Der erste echte Test ist frühestens am 30.12.2026 möglich.

## Noch offen

- Die Geschichte kommt noch als eigener Text. Bis dahin gilt die aus dem Plan.
- Unreal 5.9 und Visual Studio auf dem PC, danach der erste echte Test.
