# Eingabe: 42 Aktionen

Standardbelegung aus Modul 003. Quelle ist die Tabelle in `Source/SLCore/Private/Input/SLInputDefaults.cpp`,
daraus erzeugt `Tools/CreateAssets.ps1` die Assets. Danach gelten die Assets in `/Game/SL/Core/003_Eingabe`.

Tasten meinen die Position auf einer US-Tastatur. Das Spiel rechnet sie auf das aktive Layout um.
In eckigen Klammern steht der Kontext, wenn sich die Taste je Kontext unterscheidet.
Im Editor beendet Esc das Spiel. Pause dort mit einem Gamepad oder als „Standalone Game“ prüfen.

Nr | Tag | Aktion | Werttyp | Kontexte | Tastatur und Maus | Gamepad
--- | --- | --- | --- | --- | --- | ---
1 | SL.Input.Move | Bewegen | Axis2D | Zu Fuß, Wasser | W, S, A, D | Stick links
2 | SL.Input.Look | Umsehen | Axis2D | Zu Fuß, Fahrzeug, Luft, Wasser | Maus bewegen | Stick rechts
3 | SL.Input.Jump | Springen | Digital | Zu Fuß | Leertaste | Taste unten
4 | SL.Input.Sprint | Sprinten | Digital | Zu Fuß, Wasser | Umschalt links | Stick links drücken
5 | SL.Input.Crouch | Ducken | Digital | Zu Fuß | Strg links | Taste rechts (halten)
6 | SL.Input.Interact | Interagieren | Digital | Zu Fuß, Fahrzeug, Luft, Wasser | E | Taste oben
7 | SL.Input.Cover | Deckung | Digital | Zu Fuß | Q | Schulter rechts
8 | SL.Input.Attack | Angreifen | Digital | Zu Fuß, Fahrzeug, Luft, Wasser | Maus links | Trigger rechts [Zu Fuß, Wasser]; Taste rechts [Fahrzeug]; Taste unten [Luft]
9 | SL.Input.Aim | Zielen | Digital | Zu Fuß, Fahrzeug | Maus rechts | Trigger links [Zu Fuß]; Schulter links [Fahrzeug]
10 | SL.Input.Reload | Nachladen | Digital | Zu Fuß | R | Taste links (tippen)
11 | SL.Input.Dodge | Ausweichen | Digital | Zu Fuß | Alt links | Taste rechts (tippen)
12 | SL.Input.WeaponWheel | Waffenrad | Digital | Zu Fuß | Tab | Schulter links (halten)
13 | SL.Input.NextWeapon | Nächste Waffe | Digital | Zu Fuß, Fahrzeug | Mausrad runter | Schulter links (tippen) [Zu Fuß]; Steuerkreuz runter (tippen) [Fahrzeug]
14 | SL.Input.PrevWeapon | Vorherige Waffe | Digital | Zu Fuß | Mausrad hoch | Steuerkreuz runter (tippen)
15 | SL.Input.Special | Spezialfähigkeit | Digital | Zu Fuß, Fahrzeug, Luft, Wasser | X | Stick rechts drücken
16 | SL.Input.Phone | Handy | Digital | Zu Fuß, Fahrzeug, Luft | T | Steuerkreuz hoch
17 | SL.Input.CharacterWheel | Figur wechseln | Digital | Zu Fuß, Fahrzeug, Wasser | G | Steuerkreuz runter (halten)
18 | SL.Input.CameraMode | Kamera wechseln | Digital | Zu Fuß, Fahrzeug, Luft, Wasser | C | Menütaste links (tippen)
19 | SL.Input.LookBehind | Nach hinten sehen | Digital | Zu Fuß, Fahrzeug, Luft, Wasser | Maus Mitte | Steuerkreuz links
20 | SL.Input.Map | Karte | Digital | Zu Fuß, Fahrzeug, Luft, Wasser | M | Menütaste links (halten)
21 | SL.Input.Pause | Pause | Digital | Zu Fuß, Fahrzeug, Luft, Wasser | Esc | Menütaste rechts
22 | SL.Input.Flashlight | Taschenlampe | Digital | Zu Fuß, Wasser | F | Steuerkreuz rechts (tippen)
23 | SL.Input.Holster | Waffe wegstecken | Digital | Zu Fuß | H | Taste links (halten)
24 | SL.Input.SwapShoulder | Schulter wechseln | Digital | Zielen | V | Steuerkreuz rechts (halten)
25 | SL.Input.Throttle | Gas geben | Axis1D | Fahrzeug, Luft | W | Trigger rechts
26 | SL.Input.Brake | Bremsen | Axis1D | Fahrzeug, Luft | S | Trigger links
27 | SL.Input.Steer | Lenken | Axis1D | Fahrzeug | A, D | Stick links waagerecht
28 | SL.Input.Handbrake | Handbremse | Digital | Fahrzeug | Leertaste | Schulter rechts
29 | SL.Input.Horn | Hupen | Digital | Fahrzeug | H | Stick links drücken
30 | SL.Input.Headlights | Scheinwerfer | Digital | Fahrzeug, Luft | F | Steuerkreuz rechts (tippen)
31 | SL.Input.RadioNext | Nächster Sender | Digital | Fahrzeug, Luft | R | Taste links
32 | SL.Input.Lean | Gewicht verlagern | Axis1D | Fahrzeug | Umschalt links, Strg links | Stick links senkrecht
33 | SL.Input.Pitch | Nase heben und senken | Axis1D | Luft | Pfeil hoch, Pfeil runter | Stick links senkrecht
34 | SL.Input.Roll | Rollen | Axis1D | Luft | Pfeil links, Pfeil rechts | Stick links waagerecht
35 | SL.Input.Yaw | Gieren | Axis1D | Luft | A, D | Schulter links, Schulter rechts
36 | SL.Input.LandingGear | Fahrwerk | Digital | Luft | G | Stick links drücken
37 | SL.Input.SwimVertical | Auf- und abtauchen | Axis1D | Wasser | Leertaste, Strg links | Taste unten, Taste rechts
38 | SL.Input.Navigate | Auswahl bewegen | Axis2D | Menü | Pfeil hoch, Pfeil runter, Pfeil links, Pfeil rechts | Steuerkreuz hoch, Steuerkreuz runter, Steuerkreuz links, Steuerkreuz rechts, Stick links
39 | SL.Input.Confirm | Bestätigen | Digital | Menü | Eingabe | Taste unten
40 | SL.Input.Back | Zurück | Digital | Menü | Esc | Taste rechts
41 | SL.Input.TabPrev | Vorheriger Reiter | Digital | Menü | Q | Schulter links
42 | SL.Input.TabNext | Nächster Reiter | Digital | Menü | E | Schulter rechts
