# Regal: 3D-Box-Launcher für Retro-XP-Rechner (Kurzdesign)

Stand 28.11.2026, Größe: kleines Projekt. Mockup: `docs/mockup/index.html` (Bilder holt `tools/mockup_boxes.py`, gitignored).

## Wozu

Gimmick für Retro-XP-Rechner. Referenzrechner ist usagi (XP SP3, P4 3,2 GHz HT, GeForce 7800 GTX 256 MB, 1920x1080), an ihm wird gemessen und getestet. Michael startet eine Exe am Schreibtisch, sieht seine installierten Spiele als echte 3D-Boxen in einer Coverflow-Reihe wie im USB Loader GX der Wii, scrollt mit der Maus durch, nimmt eine Box heraus, dreht sie und startet das Spiel. Nichts Besonderes, aber es soll sofort da sein und flüssig laufen.

## Ziele, Nicht-Ziele, Anti-Ziele

- Ziele: Start in unter einer Sekunde, flüssiges Scrollen mit 60 FPS, alle Spiele vom Desktop ohne eigene Pflege der Liste.
- Nicht-Ziele: Gamepad, Spielbeschreibungen/Metadaten, Bearbeiten in der App, Autostart oder Desktop-Ersatz, Spielzeiterfassung. Regal-Ansicht mit Buchrücken (Mockup-Schalter "Regal"). Spielsuche auf anderen Rechnern als usagi (siehe unten, kommt später).
- Anti-Ziele: Regal läuft im Hintergrund weiter, während ein Spiel läuft (siehe MOHAA-Ruckeln am 27.11.2026). Langsamer Start. Eigene Hilfsskripte auf usagi.

## Ansätze

- **A) C99 + Win32 + OpenGL 1.x, eine Exe (gewählt).** Kompiliert mit MinGW-w64 (i686, msvcrt), Bilder per `stb_image.h`. Wenige hundert KB, keine Abhängigkeiten, sofortiger Start.
- B) C# .NET 3.5 wie der xpserver, OpenGL per P/Invoke. Toolchain und Lnk-Code vorhanden, aber 1 bis 2 s Startzeit auf dem P4 und mehr RAM. Verworfen, weil "super performant" für Michael zählt.
- Fertiger Launcher: verworfen, Michael will es selbst bauen. Direct3D statt OpenGL: kein Vorteil auf der 7800 GTX.

## Entscheidungen von Michael

- Bedienung am Desktop mit Maus, Exe starten, durchscrollen, Klick startet das Spiel.
- Optik wie USB Loader GX (Coverflow-Bogen, mittlere Box frontal, Nachbarn gedreht).
- Umsetzung Ansatz A.
- 27.11.: Coverflow aus dem Mockup gefällt, das ist die Ansicht. Die Regal-Ansicht entfällt.
- 28.11.: Spielsuche zuerst nur auf usagi (Desktop-Verknüpfungen plus Korrekturdatei). Regal ist für Retro-XP-Rechner gedacht, usagi ist der Referenzrechner.
- Die Box ist ein echtes 3D-Modell aus Front, Rücken und Rückseite, kein fertiges "Box - 3D"-Bild.
- 28.11.: Design in dieser Fassung freigegeben (inklusive Box herausnehmen per Klick). Umsetzungsplan: `docs/superpowers/plans/2026-11-28-regal.md`.

## Spielsuche (v1: usagi)

- Alle `.lnk` auf dem All-Users-Desktop inklusive der Gruppenordner, ohne den Ordner `Tools`. Anzeigename = Name der Verknüpfung, Gruppe = Ordnername.
- Die Exe liest die Verknüpfungen bei jedem Start selbst. Neue Spiele erscheinen sofort, zunächst als Platzhalter-Box, bis der Indexer gelaufen ist.
- Korrekturdatei `korrektur.txt` im Repo (Verknüpfungsname = LaunchBox-Id oder Bilddatei), nur für das, was der Indexer nicht sicher findet.
- Später, nicht in v1: andere Retro-PCs mit Suchordnern und der Registry (Uninstall-Schlüssel) als Namenshilfe. Die Exe bleibt dafür gleich, nur der Indexer bekommt einen Zielrechner als Parameter.

## Boxbilder: Indexer

- Python (uv) im Repo, läuft auf Beast oder dem Mac, nicht auf usagi. Holt die Liste der Verknüpfungen per xpctl von usagi, gleicht sie mit der LaunchBox-Datenbank (`Metadata.zip`) ab und schiebt das Ergebnis per xpctl nach `C:\Games\Launcher\regal\boxes\`.
- **Matching ohne Handarbeit (Michael):** Normalisierung per Regex auf beiden Seiten: Markenzeichen (™ ®), Klammerzusätze wie `(German)`/`(TnL)`, Editionswörter (GOTY, Gold, Deluxe, Complete/Special/Black/Platinum Edition, Anthology, Collection), Trennzeichen (` - `, `:`), römische Zahlen gegen arabische (II = 2), führende Artikel, Umlaute/Akzente. Abgleich auch gegen die Alternativnamen der Datenbank (`GameAlternateName`, dort stehen die deutschen Titel wie "Die Siedler"), Plattform nur Windows/MS-DOS, bei mehreren Treffern das Erscheinungsjahr. Unsichere Treffer (nur unscharf gefunden) landen in einem Bericht, nicht stillschweigend im Regal. Messlatte: über 90 % der Spiele auf usagi ohne Eintrag in `korrektur.txt`.
- **Bilder:** "Box - Front", "Box - Back", "Box - Spine". Front und Rückseite möglichst aus derselben Region (Deutschland vor Europa vor ohne Region vor beliebig), damit Vorder- und Rückseite zusammenpassen. Rücken aus beliebiger Region.
- **Ein Atlas pro Spiel:** eine JPG mit 1024x512, links die Front (448x512), daneben die Rückseite (448x512), rechts der Rücken (128x512), jeweils auf das Feld gestreckt. Die echten Seitenverhältnisse stehen in `boxes\index.txt` (Name, Gruppe, Front-Verhältnis, Rücken-Verhältnis), die Exe baut daraus die Geometrie und hebt die Streckung wieder auf.
- **Fehlende Teile backt der Indexer ein** (Pillow), damit die Exe keinen Text auf Boxen zeichnen muss: kein Rücken = Gruppenfarbe mit dem Namen senkrecht, keine Rückseite = dunkle Fläche mit dem Namen, gar kein Bild = Platzhalter-Box in Gruppenfarbe mit Namen auf allen Seiten.

## Die 3D-Box

- Quader: Höhe fest, Breite = Höhe x Front-Verhältnis (begrenzt auf 0,6 bis 0,95), Tiefe = Höhe x Rücken-Verhältnis (begrenzt auf 0,06 bis 0,3, ohne Rücken 0,16). So wird eine DVD-Hülle flach und eine Big Box dick, wie im Mockup.
- Front vorne, Rückseite hinten, Rücken links. Rechte Seite dunkel, Ober- und Unterseite hell, beide ohne Textur.
- Spiegelung auf dem Boden: die Box noch einmal gespiegelt gezeichnet, nach unten ausgeblendet (ca. 28 % Deckkraft).
- Mipmaps per `GL_GENERATE_MIPMAP` (OpenGL 1.4), damit ferne Boxen nicht flimmern.

## Darstellung und Bedienung

- Vollbild ohne Rahmen in Desktop-Auflösung (kein Moduswechsel), heller Hintergrund wie im Vorbild, Name der mittleren Box darunter, Gruppe und Position klein darunter, VSync.
- **Coverflow nach Mockup:** Werte aus `docs/mockup/index.html` (`layoutFlow`) sind die Vorlage: Versatz `x = o*118 + c*150`, Tiefe `z = -min(|o|,1)*230 - |o|*18`, Drehung `-c*62°`, leichte Absenkung `|o|²*1,6`, nach außen dunkler, sichtbar bis 9 Boxen je Seite, Nachziehen mit Faktor 0,16 pro Bild (o = Abstand zur Mitte, c = o begrenzt auf -1..1, Einheiten bei Boxhöhe 300).
- Mausrad und Pfeiltasten scrollen, Klick auf eine Nachbarbox scrollt dorthin, Buchstabe springt zum ersten passenden Spiel, Leiste oben mit den Gruppen (Alle, Shooter, Aufbau, ...) zum Filtern, Esc beendet.
- **Box herausnehmen (28.11., Michael: ohne Knöpfe):** Klick auf die mittlere Box (oder Enter) holt sie groß nach vorn, leicht gedreht, sodass der Rücken zu sehen ist. Ein weiterer Klick legt sie zurück, gedrückt halten und ziehen dreht sie (auch ganz herum), Leertaste dreht sie um. Doppelklick oder Enter startet, Esc legt sie zurück.
- **Icon:** drei Boxen im Coverflow mit "R" (`res/regal.ico`, erzeugt von `tools/make_icon.py`), 16 bis 48 px als BMP, weil XP keine PNG-Icons liest.
- **Start eines Spiels:** `ShellExecute` direkt auf die `.lnk`. Damit gelten Exe, Argumente, Arbeitsordner und der Image-Starter `launch.vbs` ohne eigene Logik. Danach beendet sich Regal sofort.

## Technik

- **Speicher:** Atlanten nur für die sichtbaren Boxen plus Puffer laden, in einem Worker-Thread (`CreateThread`) dekodieren, im Haupt-Thread hochladen, ältere freigeben. Rechnung: 1024x512 als RGBA mit Mipmaps ca. 2,8 MB, 30 geladene Boxen ca. 85 MB von 256 MB. Reicht das nicht, DXT1 beim Hochladen.
- **XP-Tauglichkeit:** `_WIN32_WINNT=0x0501`, nur XP-APIs, msvcrt statt UCRT, statisch gegen libgcc gelinkt, keine winpthreads. Importtabelle der Exe nach dem Bau prüfen (`objdump -p`), Test auf usagi.
- **Bauen:** auf Beast in WSL (Ubuntu 24.04, `gcc-mingw-w64-i686`), ein Make-Ziel. Alternativ Wegwerf-Docker-Container auf dem Mac. Nicht verifiziert, Annahme: Ubuntus i686-Paket linkt standardmäßig gegen msvcrt; das prüft der erste Bau.
- **Ausliefern:** per xpctl nach `C:\Games\Launcher\regal\` (Exe + `boxes\`), eine Desktop-Verknüpfung "Regal".

## Für den Bauenden offen

Animationskurve beim Herausnehmen, Schrift (Bitmap-Font per `wglUseFontBitmaps` oder eigene Textur), genaue Farben der Platzhalter.
