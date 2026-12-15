# ScriptHookVI

[English](../README.md) · [Türkçe](README.tr.md) · **Deutsch** · [Español](README.es.md) · [Русский](README.ru.md)

[![build](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml/badge.svg)](https://github.com/nanoeray/ScriptHookVI/actions/workflows/build.yml)
[![release](https://img.shields.io/github/v/release/nanoeray/ScriptHookVI?include_prereleases)](https://github.com/nanoeray/ScriptHookVI/releases)
[![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](../LICENSE)

*Dies ist eine Übersetzung der englischen README. Bei Abweichungen gilt die englische Fassung.*

ScriptHookVI ist ein Script-Hook für **GTA VI** (Xbox-Title-Build **930.048.020**), der unter Windows mit der
**darner**-, **larp**- oder **VIctory Bogdy**-Runtime läuft. Er funktioniert wie ScriptHookV bei GTA V: Er findet die Script-Natives des Spiels zur
Laufzeit, führt deine Mods auf dem spieleigenen Script-Thread aus und stellt ihnen eine C++-API im Stil von
ScriptHookV bereit (`scriptRegister`, `WAIT`, `nativeInit` / `nativePush64` / `nativeCall`, `invoke<>` ...).

Mit dabei ist eine erste Mod, **NativeTrainerVI**, ein Trainer-Menü im Spiel (F4), verfügbar auf Englisch,
Türkisch, Deutsch, Spanisch und Russisch, die auch **Lua-Mods** ausführt.

Seit 0.10 bringt der Hook die Funktionen von [ViceHook](https://github.com/0x000NULL/vicehook) (MIT) mit:
Zeichnen auf dem Bildschirm, eine Native-Konsole (F11), Spawnen, Fahrzeugteile, Kartenmarkierungen, den
Story-Ablauf, Gamepad-Eingaben und die Namen aller 6.829 Natives in `sdk/natives.h`. Mods, die für das SDK von
ViceHook geschrieben wurden, lassen sich unverändert gegen ScriptHookVI bauen, und ScriptHookVI läuft neben
ViceHook, wenn beide installiert sind.

> 👩‍💻 **Du schreibst eine Mod?** Lies den **[Leitfaden für Mod-Entwickler (docs/DEVELOPING.md)](DEVELOPING.md)**.

---

## Inhalt

- [Status und Einschränkungen](#status-und-einschränkungen)
- [Installation](#installation)
- [Deinstallation](#deinstallation)
- [Weitere Mods installieren: die Regel `mods\<ModName>\`](#weitere-mods-installieren-die-regel-modsmodname)
- [Der Trainer (NativeTrainerVI)](#der-trainer-nativetrainervi)
- [Konfiguration](#konfiguration)
- [Fehlerbehebung](#fehlerbehebung)
- [Aus dem Quellcode bauen](#aus-dem-quellcode-bauen)
- [So funktioniert es](#so-funktioniert-es)
- [Credits und Haftungsausschluss](#credits-und-haftungsausschluss)

## Status und Einschränkungen

Dies ist ein frühes Projekt aus der Community. Bitte lies diesen Abschnitt, bevor du es installierst.

| Bereich | Stand |
| --- | --- |
| Natives finden, Script-Tick, Fibers, Laden von Mods | Funktioniert. Die Native-Tabelle wird zur Laufzeit aus dem Code des Spiels gelesen; auf der Festplatte wird nichts verändert. |
| Spieler: Gesundheit, Position, Teleport | Funktioniert. *Zu einem Ort teleportieren* bietet 7 feste Punkte und 32 benannte Orte, deren Position das Spiel selbst zur Laufzeit liefert (kennt es für einen Ort keine Position, wird das gemeldet und nichts passiert). |
| Fahndungslevel: lesen, löschen, „nie gesucht“ | Funktioniert. Das Erhöhen des Levels (+1 Stern, 5 Sterne) ist **experimentell**. |
| Spieluhr | Funktioniert: Uhrzeit lesen und auf 00:00 / 06:00 / 12:00 / 18:00 stellen. |
| Fahrzeug spawnen | Funktioniert (im Spiel bestätigt). Die Seite *Fahrzeug rufen* listet alle 319 Fahrzeugvarianten von Title-Build 930.048.020 und setzt das gewählte 6 m vor dich. Sie nutzt die interne Erstellungsanfrage des Spiels an festen Adressen, die nur für diesen Build gelten: Sie werden zuerst geprüft, bei jedem anderen Build wird nichts angefordert. |
| Unverwundbarkeit, unendliche Ausdauer und Atem, unendlicher Fokus, unendliche Panzerung, unendliche Munition | Funktioniert. Panzerung kann nur voll gehalten werden, solange eine Schutzweste getragen wird. Unendliche Munition füllt die mitgeführte Munition auf (nicht das Magazin); sie gehört zum Inventar und landet daher im Spielstand. |
| Freie Bewegung (Flugmodus), Teleport-Waffe, Fahrzeug-Waffe | Funktioniert. Die Waffen reagieren auf die Maus (rechte Taste halten, links klicken); ein Gamepad löst sie nicht aus. |
| Spielermodell | **Experimentell, im Spiel noch nicht bestätigt.** Die Liste wird aus den Ped-Definitionen des Spiels gelesen; nur einige haben einen Namen, der Rest wird mit Tags und Kennung angezeigt. Solange ein anderes Modell gespielt wird, weiß das Spiel nicht, welche Story-Figur aktiv ist: wechsle vor dem Speichern oder einer Mission zurück zu deiner Figur. |
| Waffen geben | **Funktioniert bis zum Tragelimit des Spiels** (im Spiel bestätigt). Die Seite *Waffe geben* listet 95 Waffen. Die Trageregeln des Spiels gelten weiterhin (zum Beispiel nur zwei Langwaffen): eine Waffe für einen belegten Platz wird abgelehnt, ein Weg daran vorbei ist noch nicht bekannt. Wie das Fahrzeug-Spawnen nutzt es interne Spielfunktionen an festen Adressen, die zuerst geprüft werden und nur mit Title-Build 930.048.020 funktionieren. |
| Script-Globals (`getGlobalPtr`) | Nicht verfügbar; gibt `nullptr` zurück. |

Wichtig zu wissen:

- **Native-Namen sind vorläufig.** Die Native-Hashes von GTA VI passen zu keiner öffentlichen Datenbank. Die hier
  verwendeten Namen (`PLAYER_PED_ID`, `GET_PED_WANTED_LEVEL`, `GET_VEHICLE_MODEL_FROM_SPEC` ...) hat dieses
  Projekt vergeben, nachdem es nachverfolgt hat, was das Spiel aufruft; manche davon können falsch sein und später
  umbenannt werden.
- **An Title-Build 930.048.020 gebunden.** Die Hashes und die wenigen festen Adressen stammen aus diesem Build. Ein
  anderer Build kann einige oder alle Funktionen kaputtmachen.
- Nur für den Einzelspieler. Nutze es nirgends, wo es andere Spieler beeinflussen könnte.

## Unterstützte Runtimes

| Runtime | Status | Loader |
| --- | --- | --- |
| **darner** | ✅ getestet, funktioniert | `xinput1_4.dll` im Spielordner |
| **[larp](https://github.com/larpcity/larp)** (getestet mit v1.2.3) | ✅ getestet, funktioniert | `winmm.dll` neben `larp.exe` |
| **VIctory Bogdy** (getestet mit Launcher v2.4.0) | ✅ der Hook lädt und Mods laufen (auch neben dem mitgelieferten ViceHook) | `winmm.dll` neben `victory-amd.exe` |

Der Script-Hook selbst (`ScriptHookVI.dll`), die Mods und die Einstellungen sind für alle gleich; nur der
kleine Loader unterscheidet sich. Alle Loader können gleichzeitig installiert sein.

## Installation

1. Lade `ScriptHookVI-<version>.zip` von der Seite [Releases](https://github.com/nanoeray/ScriptHookVI/releases) herunter.
2. Entpacke **alles** in den Spielordner – den Ordner, in dem die `.exe` des Spiels liegt (bei darner liegt
   dort auch `darner.exe`). Danach solltest du Folgendes haben:

   ```
   <game>\xinput1_4.dll                              loader for darner (passes XInput through to Windows)
   <game>\ScriptHookVI.dll                           the script hook
   <game>\mods\ScriptHookVI\ScriptHookVI.ini         settings
   <game>\mods\NativeTrainerVI\NativeTrainerVI.asi   the trainer mod
   <game>\mods\NativeTrainerVI\scripts\hello\       an example Lua mod
   <game>\winmm\winmm.dll                            loader for larp and VIctory Bogdy (see step 3)
   <game>\licenses\                                  licences of the code ScriptHookVI includes
   ```

3. **larp:** Verschiebe `<game>\winmm\winmm.dll` neben `larp.exe` (in den `bin`-Ordner von larp).
   **VIctory Bogdy:** Kopiere `<game>\winmm\winmm.dll` neben `victory-amd.exe`, das in
   `%LOCALAPPDATA%\VIctoryBogdy\launcher\versions\<version>\` liegt (zum Beispiel `v2.4.0`). Jedes
   Launcher-Update bringt einen neuen Versionsordner mit: Kopiere `winmm.dll` erneut hinein. `ScriptHookVI.dll`
   und der Ordner `mods` bleiben im Spielordner (dem Ordner, aus dem VIctory das Spiel startet); der Loader
   findet ihn über die Kommandozeile von VIctory.
   Mit darner kannst du diesen Schritt überspringen.
4. Starte das Spiel wie gewohnt. Nach ein paar Sekunden erscheint oben links die Zeile
   *„ScriptHookVI geladen · Trainer-Menü: F4“*. Der Trainer funktioniert, sobald du in der Spielwelt bist.

`xinput1_4.dll` ist ein kleiner Platzhalter, den `darner.exe` beim Start ohnehin lädt; er leitet jeden
XInput-Aufruf an die Windows-eigene `xinput1_4.dll` weiter und lädt `ScriptHookVI.dll`. `winmm.dll` erledigt
dasselbe für larp und VIctory Bogdy, die eine neben ihrer `.exe` liegende `winmm.dll` laden: Sie leitet jeden Aufruf an die
Windows-eigene `winmm.dll` weiter und lädt `ScriptHookVI.dll` aus dem Spielordner. Keine Spieldatei wird
ersetzt oder verändert.

## Deinstallation

Lösche `<game>\xinput1_4.dll` (darner) bzw. die `winmm.dll` neben `larp.exe` (larp) oder `victory-amd.exe`
(VIctory Bogdy). Das allein schaltet alles ab. Um alles vollständig zu entfernen, lösche außerdem
`<game>\ScriptHookVI.dll` und den Ordner `<game>\mods`.

## Weitere Mods installieren: die Regel `mods\<ModName>\`

Jede Mod liegt in **ihrem eigenen Ordner** unter `mods`:

```
<game>\mods\<ModName>\<ModName>.asi
<game>\mods\<ModName>\(the mod's own settings, logs, data)
```

- Jede `.asi` direkt im Ordner einer Mod wird geladen.
- **Lose `.asi`-Dateien werden absichtlich abgelehnt** – im Spielordner oder direkt in `mods\`. Im Log steht dann
  `NOT loaded: X.asi lies loose ...`. So bleiben die Dateien jeder Mod beisammen, und eine Mod zu entfernen ist
  so einfach, wie ihren Ordner zu löschen.
- Um eine Mod abzuschalten, ohne sie zu löschen, benenne ihren Ordner so um, dass er mit `_` beginnt (zum Beispiel
  `mods\_NativeTrainerVI`).
- `mods\ScriptHookVI\` gehört dem Hook selbst (Einstellungen, Log, Trace-Dateien, `natives.ini`).

## Der Trainer (NativeTrainerVI)

<p align="center">
  <img src="images/menu-main.png" width="250" alt="NativeTrainerVI: main menu">
  <img src="images/menu-player.png" width="250" alt="NativeTrainerVI: player page">
  <img src="images/menu-vehicles.png" width="250" alt="NativeTrainerVI: vehicle list">
</p>
<p align="center">
  <img src="images/menu-movement.png" width="250" alt="NativeTrainerVI: movement page">
  <img src="images/menu-weapons.png" width="250" alt="NativeTrainerVI: weapon list">
</p>

| Taste | Aktion |
| --- | --- |
| `F4` | Menü öffnen / schließen |
| `Num8` / `Num2` oder `↑` / `↓` | bewegen |
| `Num5` oder `Enter` | auswählen |
| `Num-`, `Num0` oder `Backspace` | zurück |
| `Num4` / `Num6` oder `←` / `→` | Wert ändern (Fluggeschwindigkeit) |
| `Num*` | Flugmodus an / aus |
| `PgUp` / `PgDn` | in langen Listen seitenweise blättern (`↑` / `↓` halten zum Scrollen) |

Seiten: **Spieler** (Gesundheit anzeigen, Gesundheit auffüllen, Gesundheit immer voll, Unverwundbarkeit),
**Fahndungslevel** (anzeigen, löschen, nie gesucht, +1 Stern, 5 Sterne), **Teleport** (Position anzeigen /
speichern / zur gespeicherten Position, 5 Meter vorwärts, 3 Meter nach oben), **Zu einem Ort teleportieren** (7 feste Punkte, 32 benannte Orte), **Welt** (Spielzeit anzeigen, auf 00/06/12/18 Uhr stellen), **Fahrzeug rufen** (319 Fahrzeuge, scrollbare Liste), **Waffe geben** (95 Waffen), **Aufzeichnung** (nummerierte Markierungen 1–10 zum Finden von Natives, siehe den
[Entwickler-Leitfaden](DEVELOPING.md#discovering-new-natives)) und **Diagnose** (Status des Kerns,
Native-Zuordnungen neu laden).

Neu in 0.9: **Bewegung** (freie Bewegung / Flugmodus: `W` `A` `S` `D` in Kamerarichtung, `Space` hoch, `Ctrl`
runter, `Shift` schnell, `Alt` langsam; fliegt auch das Fahrzeug, in dem du sitzt), **Spieler** mit unendlicher
Ausdauer und Atem, unendlicher Panzerung und unendlicher Munition, **Waffe geben** beginnt mit der
*Teleport-Waffe* (zielen, klicken: du landest am anvisierten Punkt) und der *Fahrzeug-Waffe* (verschießt das
zuletzt gerufene Fahrzeug), **Fahrzeug rufen** kann dich in das neue Fahrzeug setzen, und **Spielermodell**
(experimentell) lässt dich als anderer Ped spielen.

Neu in 0.10, übernommen aus ViceMenu (dem Trainer von ViceHook) – alle Seiten in den fünf Sprachen:

- **Spieler:** Polizei oder alle ignorieren dich, kein Ragdoll, unsichtbar, einfrieren, schnell rennen,
  Supersprung, auf Wasser laufen, nach oben schleudern, Geld anzeigen und hinzufügen, gewählten
  Fahndungslevel setzen, als beliebiger Ped über seinen Modellnamen spielen.
- **Waffen:** explosive Kugeln, Ein-Schuss-Kill, nie nachladen, alle Waffen geben, Waffen nach Art.
- **Mein Fahrzeug:** reparieren, kein Schaden, repariert halten, Motorleistung, Höchstgeschwindigkeit,
  springen, umdrehen, Reifen, Türen, Schlösser, Lichter, Motor, auf dem Motorrad bleiben, unsichtbar,
  sprengen, ins nächste einsteigen; Lackierung, Räder und Aussehen, Leistungsteile und eine **Garage**, die
  ein Fahrzeug mit allen Teilen aufbewahrt.
- **Spawnen:** rund 15.000 Fahrzeuge, Peds und Objekte, mit Suche, Favoriten (`Num /`) und zuletzt
  benutzten; ein Objekt-Editor (verschieben, drehen, ausrichten, löschen) und in Dateien gespeicherte
  Objekt-Sets.
- **Teleport:** zum Wegpunkt (mit Landung auf dem Boden), gespeicherte Orte, 149 Missionsstarts, zur oder
  von der anderen Figur, 5 m nach unten.
- **Welt:** Uhrzeit, Zeit einfrieren, PC-Zeit, Spielgeschwindigkeit, Schwerkraft, Wetter, Regen, Wind,
  Verkehrs- und Fußgängerdichte, keine Polizei / Züge / Boote, alle fliehen, Gegend räumen.
- **Story:** die offene Mission bestehen, eine Mission zurückhalten, die von selbst startet.
- **Tasten:** Jede Zeile kann einen Hotkey bekommen (`Num +` auf der Zeile), die Menütaste lässt sich
  ändern, und das Gamepad öffnet das Menü mit `RB` + Steuerkreuz rechts. Die Tasten werden in
  `mods\NativeTrainerVI\NativeTrainerVI.ini` gespeichert.
- **Bilder:** Mit einem Bilderpaket in `mods\NativeTrainerVI\previews\` (`vehicles\<model>`,
  `props\<model>`, `weapons\<key>` als `.webp`, `.png` oder `.jpg`, im Aufbau des Pakets von ViceMenu)
  wird das markierte Fahrzeug, Objekt oder die Waffe neben dem Menü gezeigt. Mit dem Trainer werden keine
  Bilder ausgeliefert.

### Lua-Mods

Der Trainer führt Lua-5.4-Mods so aus wie ViceMenu: Jede ist ein Ordner
`mods\NativeTrainerVI\scripts\<name>\` mit einer `main.lua`. Sie werden auf der Trainer-Seite **Lua-Mods**
aufgelistet, die sie auch neu laden kann, ohne das Spiel neu zu starten. Eine Mod kann Seiten, Schalter,
Auswahlen und Hotkeys hinzufügen, jede der 6.829 Natives über ihren Namen aufrufen, spawnen sowie Dateien in
ihrem eigenen Ordner lesen und schreiben. Jede Mod läuft in ihrer eigenen Sandbox; eine Endlosschleife oder ein
Fehler schaltet nur diese Mod ab. Die vollständige API steht in **[docs/LUA-API.md](LUA-API.md)**, und
`scripts\hello\` ist ein kleines Beispiel.

Die Bilder oben entstehen ohne das Spiel mit `tools\preview` (ein Ersatzfenster und eine Ersatz-`ScriptHookVI.dll`).

Ein Eintrag, dessen Natives noch nicht bekannt sind, wird als *nicht zugeordnet* angezeigt und tut nichts. Das
Menü wird in einem kleinen, für Klicks durchlässigen Fenster über dem Spiel gezeichnet; es ist nur sichtbar,
solange das Spielfenster den Fokus hat.

## Konfiguration

`<game>\mods\ScriptHookVI\ScriptHookVI.ini` (wird mit Standardwerten erstellt, falls sie fehlt, und beim
Spielstart gelesen):

| Schlüssel (`[core]`) | Standard | Bedeutung |
| --- | --- | --- |
| `language` | `auto` | Sprache des Trainers und von Mods, die `shviLanguage()` nutzen: `auto` (Anzeigesprache von Windows), `en`, `tr`, `de`, `es`, `ru`. Alles andere fällt auf Englisch zurück. |
| `trace` | `0` | `ScriptHookVI_trace.tsv` und `ScriptHookVI_events.tsv` schreiben (welche Natives die Scripts des Spiels aufrufen, mit Argumenten). |
| `trace_returns` | `1` | Zusätzlich aufzeichnen, was jede getracte Native zurückgegeben hat. |
| `trace_minutes` | `60` | Wie lange die Erfassung weiterläuft, nachdem der Script-Tick installiert ist. |
| `tick_native` | `0` | Hash (hex) der Native, die für den Script-Tick gehookt wird; `0` = automatisch wählen. |
| `min_tick_ms` | `4` | Kleinster Abstand zwischen zwei Script-Ticks, in ms. |
| `load_asi` | `1` | `0` = überhaupt keine Mods laden. |

| Schlüssel (`[keys]`) | Standard | Bedeutung |
| --- | --- | --- |
| `console_key` | `F11` | Öffnet die Native-Konsole (Namen einer Native und ihre Argumente eintippen, um sie aufzurufen). `none` = aus. |
| `reload_key` | `none` | Lädt die Mods neu, die es erlauben (sie exportieren `ShviHotReload`). |

`<game>\mods\ScriptHookVI\natives.ini` enthält die gemeinsame Tabelle Name → Hash (`[natives]`, `NAME=HASH` in hex).
Sie wird automatisch mit jedem Namen gefüllt, den eine Mod anfragt (`0` = noch nicht bekannt). Du kannst dort
Einträge hinzufügen oder korrigieren; *Diagnose → Native-Zuordnungen neu laden* im Trainer liest sie neu ein.

## Fehlerbehebung

Alles, was der Hook tut, wird in **`<game>\mods\ScriptHookVI\ScriptHookVI.log`** geschrieben (wird geleert, wenn
sie größer als 1 MB wird). Fang dort an.

| Symptom | Was du prüfen solltest |
| --- | --- |
| Überhaupt keine Log-Datei (darner) | `xinput1_4.dll` und `ScriptHookVI.dll` müssen im selben Ordner wie `darner.exe` liegen. |
| Überhaupt keine Log-Datei (VIctory Bogdy) | `winmm.dll` muss neben `victory-amd.exe` im aktuellen Versionsordner des Launchers liegen; nach einem Launcher-Update kopiere sie in den neuen Ordner. |
| VIctory: Das Spiel scheint nach dem Menü festzuhängen | Beim ersten Start werden Shader kompiliert, das kann viele Minuten dauern; das liegt nicht am Hook. |
| Überhaupt keine Log-Datei (larp) | `winmm.dll` muss neben `larp.exe` liegen, `ScriptHookVI.dll` im Spielordner. `logs\play.log` von larp beginnt mit einer Zeile `mods  winmm.dll: ...`, wenn der Loader erkannt wurde. |
| `no game code after 10 minutes` | Der Prozess führt nicht das Spiel aus (oder einen Build, den diese Version nicht lesen kann). |
| Das Menü sagt *„Der Script-Tick läuft noch nicht“* | Warte, bis du in der Spielwelt bist. Im Log sollte `tick hook installed on native ...` stehen. Wenn dort weiterhin `no tick for 15 s` steht, setze `tick_native` auf eine Native aus `ScriptHookVI_trace.tsv`, die in jeder Runde aufgerufen wird. |
| Einträge zeigen *nicht zugeordnet* | Ihre Natives sind für diesen Build nicht bekannt. Prüfe `natives.ini`. |
| Eine Mod wird nicht geladen | Suche im Log nach `NOT loaded` oder `FAILED to load`. Mods müssen in `mods\<ModName>\` liegen. |
| Eine Mod wurde gestoppt | Zeilen mit `crash: ...` und `script ... crashed` im Log: Dieses Script wurde gestoppt, das Spiel läuft weiter. Schick die Zeilen an den Autor der Mod. |
| Das Menü erscheint nicht | Das Overlay wird nur angezeigt, solange das Spielfenster im Vordergrund ist. |

Wenn du ein Problem meldest, häng `ScriptHookVI.log` an und gib an, welchen Spiel-Build du nutzt.

## Aus dem Quellcode bauen

Voraussetzungen: Windows 10/11 x64 und **Visual Studio 2022** oder **Build Tools for Visual Studio 2022** mit
dem Workload *Desktop development with C++*.

```bat
git clone https://github.com/nanoeray/ScriptHookVI.git
cd ScriptHookVI
build.bat test
test\run_selftest.bat
```

`build.bat` findet Visual Studio über `vswhere` oder nutzt den Compiler des aktuellen Developer Prompt. Die
Ausgabe landet in `out\`: `ScriptHookVI.dll`, `ScriptHookVI.lib`, `xinput1_4.dll`, `winmm\winmm.dll`, `NativeTrainerVI.asi`,
`HelloVI.asi` und mit `test` zusätzlich `fake_game.exe` und `scan_test.exe`.

`test\run_selftest.bat` lädt den Kern in `fake_game.exe`, ein Ersatz-„Spiel“ mit 2000 Handlern, die genau wie die
des Titels aufgebaut sind, und prüft den Scan, die Erfassung, den Tick-Hook, die Fibers und `nativeCall`
(Exit-Code 0 = bestanden). Spieldateien werden nicht benötigt. Um die Release-Zips zu erstellen:
`tools\package.ps1 -Version vX.Y.Z`.

Alles wird mit der statischen C-Runtime (`/MT`) gebaut – warum, steht im
[Entwickler-Leitfaden](DEVELOPING.md#why-mt-is-required).

Die Continuous Integration baut und testet jeden Push und jeden Pull Request selbst; das Pushen eines `v*`-Tags
baut die Release-Zips und veröffentlicht ein GitHub-Release.

Aufbau des Repositorys:

```
src/          core (ScriptHookVI.dll) and the two loaders (xinput1_4.dll for darner, winmm.dll for larp)
sdk/          the mod SDK: main.h, natives.h (6,829 named natives), nativecaller.h
trainer/      NativeTrainerVI (lang.h and extra.h hold its texts; lua/ is the Lua host)
third_party/  ViceHook (MIT), MinHook (BSD-2), Lua 5.4.7 (MIT), see THIRD-PARTY-NOTICES.md
examples/     HelloVI, a minimal example mod; lua/hello, an example Lua mod
test/         stand-in game and offline scanner test
tools/        packaging script
docs/         translated READMEs, developer guide, release notes
```

## So funktioniert es

1. `darner.exe` lädt `xinput1_4.dll` (unsere) bzw. `larp.exe` / `victory-amd.exe` lädt `winmm.dll` (unsere);
   beide laden `ScriptHookVI.dll`.
2. Der Kern wartet, bis der Code des Titels (ein `*-image-*.dll`-Modul, etwa `darner-image-*.dll`) gemappt ist, und durchsucht ihn nach
   Native-Handlern. Jeder Handler trägt seinen eigenen 64-Bit-Hash, daher wird die Tabelle Hash → Handler direkt
   aus dem Code gelesen.
3. Eine Zeit lang zeichnet er auf, welche Natives die Scripts des Spiels aufrufen (einmalige Breakpoints an den
   Einstiegspunkten der Handler) – so werden Natives identifiziert – und wählt eine aus, die in jedem Frame
   aufgerufen wird.
4. Diese Native bekommt einen kleinen Detour: den **Script-Tick**. Bei jedem Tick laufen die registrierten
   Mod-Scripts, jedes in seiner eigenen Fiber, auf dem Script-Thread des Spiels – dasselbe Modell wie bei
   ScriptHookV. Hat ein anderer Hook (etwa ViceHook) diese Native bereits umgeleitet, setzt sich ScriptHookVI
   davor und ruft ihn anschließend weiter auf. Mods laufen einmal pro Frame, auf dem Script-Thread, der in den
   meisten Frames hereinruft.
5. Mods werden aus `mods\<ModName>\` geladen und rufen Natives über die exportierte API auf.

## Credits und Haftungsausschluss

- Inspiriert von Alexander Blades ScriptHookV und von
  [ScriptHookVDotNet](https://github.com/scripthookvdotnet/scripthookvdotnet). Von keinem der beiden wird Code
  verwendet.
- Seit 0.10 enthält ScriptHookVI Code aus [ViceHook](https://github.com/0x000NULL/vicehook) von Ethan Aldrich
  (MIT), dessen GTA-VI-Native-Datenbank (CC BY 4.0, aus der ScriptHook VI NativeDB),
  [MinHook](https://github.com/TsudaKageyu/minhook) (BSD-2) und [Lua](https://www.lua.org) 5.4.7 (MIT). Siehe
  [THIRD-PARTY-NOTICES.md](../THIRD-PARTY-NOTICES.md).
- Lizenziert unter der [MIT-Lizenz](../LICENSE).

**ScriptHookVI ist ein inoffizielles Fanprojekt.** Es steht in keiner Verbindung zu Rockstar Games, Take-Two
Interactive oder Microsoft und wird von diesen weder unterstützt noch gebilligt. *Grand Theft Auto* und *GTA* sind
Marken ihrer jeweiligen Inhaber. Dieses Repository enthält **keinen Spielcode, keine Spieldaten und keine
Spiel-Assets**: Der Hook liest, was er braucht, zur Laufzeit aus dem Speicher des laufenden Spiels. Du brauchst
eine eigene, rechtmäßig erworbene Kopie des Spiels. Nutzung auf eigene Gefahr; die Autoren übernehmen keinerlei
Verantwortung für Schäden, Sperren (Bans) oder verlorene Spielstände.
