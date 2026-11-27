# Regal: 3D-Box-Launcher für usagi (Kurzdesign)

Stand 27.11.2026, Größe: kleines Projekt.

## Wozu

Gimmick für usagi (XP SP3, P4 3,2 GHz HT, GeForce 7800 GTX 256 MB, 1920x1080): Michael startet eine Exe am Schreibtisch, sieht seine installierten Spiele als 3D-Boxen in einer Coverflow-Reihe wie im USB Loader GX der Wii, scrollt mit der Maus durch, und ein Klick startet das Spiel. Nichts Besonderes, aber es soll sofort da sein und flüssig laufen.

## Ziele, Nicht-Ziele, Anti-Ziele

- Ziele: Start in unter einer Sekunde, flüssiges Scrollen mit 60 FPS, alle Spiele vom Desktop ohne eigene Pflege der Liste.
- Nicht-Ziele: Gamepad, Spielbeschreibungen/Metadaten, Bearbeiten in der App, Autostart oder Desktop-Ersatz, Spielzeiterfassung.
- Anti-Ziele: Regal läuft im Hintergrund weiter, während ein Spiel läuft (siehe MOHAA-Ruckeln am 27.11.2026). Langsamer Start. Eigene Hilfsskripte auf usagi.

## Ansätze

- **A) C99 + Win32 + OpenGL 1.x, eine Exe (gewählt).** Kompiliert mit MinGW-w64 (i686) in einem Wegwerf-Docker-Container auf dem Mac, Bilder per `stb_image.h`. Wenige hundert KB, keine Abhängigkeiten, sofortiger Start.
- B) C# .NET 3.5 wie der xpserver, OpenGL per P/Invoke. Toolchain und Lnk-Code vorhanden, aber 1 bis 2 s Startzeit auf dem P4 und mehr RAM. Verworfen, weil "super performant" für Michael zählt.
- Fertiger Launcher: verworfen, Michael will es selbst bauen. Direct3D statt OpenGL: kein Vorteil auf der 7800 GTX.

## Entscheidungen von Michael

- Bedienung am Desktop mit Maus, Exe starten, durchscrollen, Klick startet das Spiel.
- Optik wie USB Loader GX (Coverflow-Bogen, mittlere Box frontal, Nachbarn gedreht).
- Umsetzung Ansatz A.

## Meine Vorschläge (korrigierbar)

- **Name/Ort:** eigenes Repo `~/development/projects/games/regal` (Remote vault `maluramichael/regal.git`, Kanboard #59), Default-Branch `master`. Auf usagi nach `C:\Games\Launcher\regal\` (Exe + `boxes\`), eine Desktop-Verknüpfung "Regal".
- **Spieleliste:** alle `.lnk` auf dem All-Users-Desktop inklusive der Gruppenordner, ohne den Ordner `Tools`. Anzeigename = Name der Verknüpfung, Gruppe = Ordnername.
- **Start eines Spiels:** `ShellExecute` direkt auf die `.lnk`. Damit gelten Exe, Argumente, Arbeitsordner und der Image-Starter `launch.vbs` ohne eigene Logik. Danach beendet sich Regal sofort.
- **Boxbilder:** werden auf dem Mac vorbereitet, nicht von der Exe geladen. Ein Python-Skript (uv), der **Indexer**, gleicht die Verknüpfungsnamen mit der LaunchBox-Datenbank (`Metadata.zip`) ab, nimmt "Box - 3D" (Region Deutschland vor Europa vor beliebig), sonst "Box - Front", skaliert auf ca. 256x360 (in 256x512 gepolstert) und kopiert sie per xpctl nach `boxes\`. Ohne Bild: neutrale Platzhalter-Box mit dem Namen als Text.
- **Indexer findet die Spiele selbst (Michael):** Das Matching muss ohne Handarbeit funktionieren. Normalisierung per Regex auf beiden Seiten: Markenzeichen (™ ®), Klammerzusätze wie `(German)`/`(TnL)`, Editionswörter (GOTY, Gold, Deluxe, Complete/Special/Black/Platinum Edition, Anthology, Collection), Trennzeichen (` - `, `:`), römische Zahlen gegen arabische (II = 2), führende Artikel, Umlaute/Akzente. Abgleich auch gegen die Alternativnamen der Datenbank (`GameAlternateName`, dort stehen die deutschen Titel wie "Die Siedler"), Plattform nur Windows/MS-DOS, bei mehreren Treffern das Erscheinungsjahr. Unsichere Treffer (nur unscharf gefunden) landen in einem Bericht, nicht stillschweigend im Regal. Erst was danach übrig bleibt, kommt in `boxes.txt` (Verknüpfung = LaunchBox-Id oder Bilddatei) zur Handkorrektur. Messlatte: über 90 % der Spiele auf usagi ohne Eintrag in `boxes.txt`.
- **Darstellung:** Vollbild ohne Rahmen in Desktop-Auflösung (kein Moduswechsel), heller Hintergrund wie im Vorbild, Boxen im Bogen mit Spiegelung auf dem Boden, Name der mittleren Box darunter, weiches Nachziehen beim Scrollen, VSync.
- **Bedienung:** Mausrad und Pfeiltasten scrollen, Klick auf die mittlere Box startet, Klick auf eine Nachbarbox scrollt dorthin, Buchstabe springt zum ersten passenden Spiel, Leiste oben mit den Gruppen (Alle, Shooter, Aufbau, ...) zum Filtern, Esc beendet.
- **Speicher:** Texturen nur für die sichtbaren Boxen plus Puffer laden, in einem Worker-Thread dekodieren, im Haupt-Thread hochladen, ältere freigeben. Die 256 MB VRAM bleiben so frei.
- **XP-Tauglichkeit:** `_WIN32_WINNT=0x0501`, nur XP-APIs, statisch gegen libgcc gelinkt, Test auf usagi.

## Für den Bauenden offen

Exakte Kurve/Winkel des Bogens, Animationskurve, Schrift (Bitmap-Font per `wglUseFontBitmaps` oder eigene Textur), Aussehen der Platzhalter-Box.
