# GtaNativeSub (native Untertitel für GTA VI)

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Français](README.fr.md) · **Deutsch** · [Italiano](README.it.md) · [Polski](README.pl.md)

> Aktuelle Version **v0.5.3** · [Release herunterladen](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods-Seite](https://gta6-mods.fr/en/gtavi-nativesubtitles/) · [Untertitelsprachen und Vollständigkeit](docs/LANGUAGES.md)

Eine Untertitel-Mod für den inoffiziellen GTA-VI-PC-Port (Scarlett): **Sie ersetzt die nativen Dialog-Untertitel des Spiels durch die gewählte Sprache und ergänzt Untertitel für Radio, Songtexte, Passantengespräche und Polizeifunk, die ursprünglich keine hatten.**

Seit 0.5.3 enthält sie einen mehrsprachigen **Untertitel-Manager**, der die Mod installiert/aktualisiert/repariert/deinstalliert und die Auswahl, den Download und den Wechsel zwischen fünf veröffentlichten Untertitelsprachen ermöglicht.

## Neu in 0.5.3

- **VISE-Installation entfernt**: Der Installer erkennt `plugins\` von VISE nicht mehr und schreibt nicht mehr dorthin. Installiert wird nur noch in `mods\` (ViceHook / OpenSix / 6Mods / LARP) sowie an ScriptHook-VI-/Proxy-Loader-Orte. Ein VODKA-Runner, der noch `vise_core.dll` und `plugins\` enthält, bekommt `plugins\` nicht mehr angeboten – die Mod kann also nicht mehr in einem nie geladenen Ordner landen.
- **Fehlende Untertitel bei 6Mods-/OpenSix-Installationen behoben**: 6Mods kopiert nur Datendateien und überspringt alle `.py`. Das Release enthält jetzt `worker_assets\worker_bundle.txt`; der Audio-Untertitel-Worker fällt darauf zurück, sodass F8-Panel und Audio-Untertitel funktionieren.
- **Mehrsprachige Untertitel**: fünf veröffentlichte LocalizationPlus-Sprachpakete (vereinfachtes Chinesisch, traditionelles Chinesisch, Русский, 한국어, Português (Brasil)); die Vollständigkeit steht unten.
- **Neuer Untertitel-Manager** (`Manager.bat` / `管理.bat`, 12 Oberflächensprachen): erkennt Spiel und Mod, installiert/aktualisiert/repariert/deinstalliert, wählt und wechselt Untertitelsprachen und importiert lokale Sprachpakete.
- **In-Game-Panel auf vier Reiter reduziert** (Allgemein / Kategorien / Platzierung / Panel): **der Reiter „Aktualisierung“ entfällt**; Updates laufen jetzt über den Manager oder `Update.bat`.
- **Quellenlabels für Audio-Untertitel**: Jede Audio-Untertitelzeile trägt jetzt ein lokalisiertes Quellenlabel im nativen Format `Sprecher: Text` (Sendername / „Songtext“ / „Passant“ / „Beamter“ / „Disponent“ / „Flugkontrolle“). Jede Kategorie kann ihr „Quellenlabel“ auf ihrer Stilseite ein- oder ausschalten.
- **Standardeinstellungen des Panels**: Radio standardmäßig oben; Songtexte, NPC-Dialoge und Polizeifunk standardmäßig unten über den nativen Dialogen; alle sechs Kategorien werden mit aktivierten Quellenlabels angezeigt; Overlay-Modus, `F8`, Oberflächensprache folgt der Untertitelsprache, Skalierung 100 %, Sprecher-/Text-/Konturfarbe Lavendel / Weiß / Schwarz.
- **Alle READMEs neu geschrieben**, in 12 Sprachen; siehe die Links oben.

## Untertitelsprachen und Vollständigkeit

Quelle: LocalizationPlus-Upstream-**v1.5.0**-Releaseindex (erzeugt am 2026-12-29, Commit `6388ba88`). Der vollständige Referenzsatz umfasst **1.266.723** Cues.

| Sprache | Code | Gesamt | Radio/Podcasts | Musik/Songtexte | NPC-Dialog | Polizeifunk | Hinweise |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| Vereinfachtes Chinesisch | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | Im Paket enthalten |
| Traditionelles Chinesisch | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | Im Manager herunterladen/importieren |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | Es fehlen 503 NPC- und 58 Polizei-Cues |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | Noch keine Songtexte |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | Noch keine Songtexte; es fehlen 2 NPC- und 38 Radio-Cues |

- Die Gesamtvollständigkeit ist `approved / 1.266.723` aus dem Upstream-Index. Die `data\*.nsr`-Dateien enthalten nur Cues mit nicht leerer Quelle und Übersetzung, daher weicht die Datensatzanzahl leicht ab (vereinfachtes Chinesisch: 1.266.671; 52 Musik-Cues haben im Upstream keinen Quelltext, werden also im NSR übersprungen, sind aber im Audio-Untertitelpaket dennoch enthalten).
- Die Upstream-Pakete `ko` / `pt-BR` enthalten noch keine Songtexte, daher hat die Kategorie „Musik und Songtexte“ keine Untertitel; die übrigen Kategorien funktionieren.
- Die Upstream-Sprachregistrierung öffnet außerdem `es`, `es-419`, `ja`, `fr`, `de`, `ar` und `fa`, aber es sind noch **keine Pakete veröffentlicht** (0 % Vollständigkeit). Beiträge gehen an den Upstream.
- Der Reiter „Untertitelsprachen“ des Managers liest dieselben Daten und zeigt Vollständigkeit, fehlende Kategorien und ob Songtexte enthalten sind. Details: [docs/LANGUAGES.md](docs/LANGUAGES.md).

## Voraussetzungen

1. **Windows 10/11 x64** mit installiertem und spielbarem inoffiziellen GTA-VI-PC-Port (diese Version zielt auf Scarlett: `game\game_scarlett_master.exe`, PE-Zeitstempel `0x6AF783D4`).
2. **Ein unterstützter ASI-Loader** (wird automatisch erkannt; **die VISE-Installation in `plugins\` ist entfernt**):
   - **ViceHook 3.x**: `<runner>\mods\ViceHook.dll` (VODKA und ähnliche Runner laden sie und danach die `.asi`-Dateien daneben; 6Mods installiert ebenfalls hierhin);
   - **OpenSix**: Proxy `xinput1_4.dll` + `mods\`;
   - **ScriptHook VI**: `mods\GtaNativeSub\`;
   - oder ein allgemeiner ASI-Loader mit Proxy-DLL (benötigt `-AllowUnknownLoader` oder eine vorhandene Proxy-DLL).
3. **Spielversion**: Das Profil zielt auf den PE-Zeitstempel `0x6AF783D4` bzw. denselben 16-Byte-Prolog von `subtitle_add`; der Installer prüft das.
4. **Glyphen der Zielsprache**: Die Spielschrift muss sie darstellen können (Chinesisch braucht CJK-Glyphen; Russisch, Koreanisch und Portugiesisch brauchen ebenfalls ihre Glyphen), sonst erscheinen Kästchen.
5. Vor der Installation **Spiel und Launcher schließen**; etwa 600 MB oder mehr reservieren. Jede weitere Untertitelsprache benötigt zusätzlich rund 280 MB (`data\<locale>.nsr`) und 235 MB (Audiopaket) plus temporären Build-Speicher.
6. Audio-Untertitel benötigen die mitgelieferte `GtaSub.asi`, die portable Python-Laufzeit und `worker_assets\`; ohne sie wirkt nur die Ersetzung nativer Dialoge.

## Installation

### Empfohlen: der Untertitel-Manager

1. Lade `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` von [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) herunter und entpacke es (Prüfsummen stehen in den Release-Anhängen / `SHA256SUMS.txt` im Paket).
2. Doppelklicke im entpackten Ordner auf **`Manager.bat`** oder **`管理.bat`**, um den GtaNativeSub-Untertitel-Manager zu öffnen.
3. Reiter **Mod**: Der Manager findet Spielordner, Runner und `mods\GtaNativeSub` und zeigt den Installationszustand. Klicke auf „Mod installieren“; nach der Installation wird daraus „Mod aktualisieren“ oder „Mod reparieren“, außerdem steht „Mod deinstallieren“ bereit. Jede Aktion erstellt zuerst eine geprüfte Sicherung.
4. Reiter **Untertitelsprachen**: Wähle eine Sprache und klicke auf „Sprache installieren / aktualisieren“. Der Manager lädt `pack.<locale>.zip` von LocalizationPlus (rund 130 MB; nutzt den Systemproxy oder `[update] proxy` aus `config.ini`), prüft SHA-256, erstellt `data\<locale>.nsr` und das passende Audio-Untertitelpaket und aktiviert die Sprache.
   - Bei langsamem oder blockiertem GitHub lade `pack.<locale>.zip` per Proxy/Browser herunter und nutze „Aus lokalem Paket installieren...“.
   - Installierte Sprachen lassen sich jederzeit mit „Als aktuelle Sprache setzen“ wechseln, ohne erneut herunterzuladen.
   - `.nsr` und Audiopaket für vereinfachtes Chinesisch liegen bei; die erste Installation braucht kein Netzwerk.
5. Starte das Spiel und drücke **F8**; Vollständigkeit, Log und aktuelle Sprache zeigt auch der Manager an.

> **6Mods-Nutzer**: Du kannst das neue Release direkt mit 6Mods installieren (es kopiert auch `worker_assets\worker_bundle.txt`) oder es mit Manager/Installer nach `mods\` installieren. Beide laden die einzige aktive Kopie in `mods\`.
>
> **Alte / VISE-Kopien aufräumen**: Hat ein älterer Installer die Mod in `plugins\` abgelegt und F8 reagierte nicht, installiere sie mit Manager/Installer nach `mods\`. Die alte Kopie entfernst du mit `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` (zuerst geprüfte Sicherung, dann Papierkorb) oder mit `-All` für alle Kopien. Manager/Installer löschen inaktive Kopien nie automatisch. **Die VISE-Installationsmethode `plugins\` ist entfernt und kein automatisches Ziel mehr.**

### Kommandozeile (Fortgeschrittene / Umgebungen ohne GUI)

`Install.bat` / `安装.bat` bleiben der 12-sprachige Konsolenassistent; `install.ps1`, `reinstall.ps1` und `uninstall.ps1` sind die Kommandozeilen-Einstiege (Aktualisieren/Deinstallieren simuliert standardmäßig; `-Execute` führt aus):

```powershell
# Nur Vorschau
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -DryRun

# Unbeaufsichtigte Installation/Aktualisierung in den aktiven mods-Ordner
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Yes

# Aktualisieren oder reparieren (behält config.ini-Einstellungen)
.\installer\reinstall.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Execute

# Kopie im aktiven Loader deinstallieren
.\installer\uninstall.ps1 -RunnerPath "<runner folder>" -Execute
```

Die automatische Erkennung wählt `plugins\` nicht mehr als Ziel; `-LoaderDirectory mods` wählt `mods\` ausdrücklich (oder einen anderen benutzerdefinierten Ordner, der aber nicht garantiert geladen wird). Bei Erfolg: `INSTALL_OK|...`, `REINSTALL_OK|...` oder `UNINSTALL_OK|...`.

## Im Spiel

**F8** öffnet/schließt das Panel; `Tab` / `Shift+Tab` wechseln die Seite, `↑` / `↓` die Zeile, `←` / `→` ändern einen Wert, `Enter` bestätigt oder öffnet Details, `Esc` geht zurück oder schließt.

Die vier Reiter sind **Allgemein / Kategorien / Platzierung / Panel**. Der Reiter Kategorien konfiguriert Anzeige, Quellenlabel, Position, Schriftgröße sowie Sprecher-/Text-/Konturfarbe für jede der sechs Audio-Untertitelkategorien; Platzierung stellt die Bereiche oben/unten/seitlich ein; Panel setzt Oberflächensprache, Menü-Taste, Anzeigesprache und „Übersetzungssprache“.

- Solange das Panel offen ist, fängt es nur die Tasten ab, die es braucht (Pfeile, Enter, Esc, Backspace, Tab und den aktuellen Hotkey); WASD und Tippen erreichen weiter das Spiel.
- **Quellenlabels**: Radio-Moderationszeilen zeigen den Sendernamen (andernfalls „Radio“), Songtexte zeigen „Songtext“, Passantengespräche zeigen „Passant“ und Polizeifunk zeigt je nach Rolle „Disponent“, „Flugkontrolle“ oder „Beamter“. Die Labels werden in die aktuelle Untertitelsprache lokalisiert und nutzen das native Format `Sprecher: Text`. Auf der Stilseite jeder Kategorie lässt sich „Quellenlabel“ separat ausschalten; der Schalter „Kategorie anzeigen“ steuert weiterhin, ob die ganze Kategorie erscheint.
- **Standardeinstellungen des Panels**: Radio oben; Songtexte, NPC-Dialoge und Polizeifunk unten (über den nativen Dialogen); alle sechs Kategorien mit aktivierten Quellenlabels; `caption_render=overlay`, `menu_language=auto`, `menu_hotkey=F8`, Skalierung 100 %, Sprecher-/Text-/Konturfarbe `#D9A6FF` / `#FFFFFF` / `#000000`. Jede Änderung wirkt sofort und wird in `config.ini` zurückgeschrieben.
- Die Zeile „Übersetzungssprache“ schaltet den Text der nativen Untertitel zwischen installierten `data\*.nsr`-Dateien um; das Audio-Untertitelpaket folgt der letzten Auswahl „Als aktuelle Sprache setzen“ im Manager. Um beides zusammen umzustellen, nutze den Manager.
- **Updates sind nicht im In-Game-Panel**: Aktualisiere über den Reiter Mod des Managers oder starte `Update.bat` / `更新.bat` aus dem Paket, nachdem du das Spiel geschlossen hast; siehe „Aktualisieren / Reparieren / Deinstallieren“.

## So funktionieren die Untertitelsprachen

- **Native Dialog-Untertitel**: `data\<locale>.nsr` ist ein schreibgeschützter Textindex; das Plugin hängt `subtitle_add` des Spiels ab und ersetzt den Text für die aktive Sprache, andernfalls bleibt das Original. Schrift, Kontur, Dauer und das Format `Sprecher: Text` steuert weiterhin das Spiel.
- **Audio-Untertitel** (Radio/Podcasts, Songtexte, Passanten in der Nähe, Polizeifunk): `worker_assets\gtasub_subs.pack.sqlite` enthält die Cue-Daten. Der Manager erzeugt `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite` für die gewählte Sprache und schaltet `worker_assets\gtasub_subs.pack.sqlite` darauf um; `ko`/`pt-BR` haben keine Songtext-Cues, daher erscheinen keine Songtexte.
- **6Mods-/OpenSix-Anordnung**: 6Mods überspringt `.py`, kopiert aber `worker_assets\worker_bundle.txt`; das Worker-Log schreibt `caption bridge: worker layout=bundle`, und die Audio-Untertitel starten trotzdem.
- **Quellenlabels der Audio-Untertitel**: Labels wie „Songtext“, „Passant“, „Beamter“, „Disponent“, „Flugkontrolle“ und „Radio“ werden in die aktuelle Untertitelsprache (`locale` in `config.ini`) lokalisiert und aktualisieren sich beim nächsten Untertitel nach einem Wechsel; Sendernamen bleiben wie im Spiel. Das Quellenlabel jeder Kategorie lässt sich auf ihrer Stilseite abschalten.
- Sprachpakete und Metadaten beschreibt `installer\languages.json`; `tools\install_language.py` übernimmt Download, Prüfung, Build und Aktivierung. Manuelle Installation und lokaler Import nutzen denselben Weg.

## Aktualisieren / Reparieren / Deinstallieren

- **Manager**: „Mod aktualisieren“, „Mod reparieren“ und „Mod deinstallieren“ im Reiter Mod rufen den Installer auf, aktualisieren danach den Zustand und zeigen das Log.
- **Online-Update**: `Update.bat` / `更新.bat` im Paket (nach Installation auch `<loader>\GtaNativeSub\update.bat`) fragen das neueste GitHub-Release ab, prüfen SHA-256 und starten den Assistenten des neuen Pakets; bei blockiertem GitHub `-Proxy http://127.0.0.1:7890` nutzen. **Updates gibt es nicht mehr im In-Game-Panel** (der Reiter „Aktualisierung“ wurde in 0.5.3 entfernt); das In-Game-Panel behält nur noch Einstellungen für Untertitel und Untertitelstil.
- **Proxy**: Setze `[update] proxy=` in `config.ini`, dann nutzen die Updates des Managers, die Sprachpaket-Downloads und Online-Installationen ihn; `Update.bat` akzeptiert `-Proxy` oder nutzt die Umgebungsvariablen / den Systemproxy.
- **Sicherungen**: Updates/Deinstallationen erstellen zuerst eine dateiweise SHA-256-geprüfte Sicherung unter `<loader>\.disabled\GtaNativeSub-...` und verschieben Dateien dann in den Papierkorb; Updates behalten `config.ini` und ergänzen neue Standardwerte.
- **Spracherhalt**: Aktualisierungen/Reparaturen über den Manager oder `Update.bat` behalten andere installierte Untertitelsprachen (`data\*.nsr`), deren Audiopakete und den Download-Cache bei; die aktuelle Sprache bleibt aktiv. Die mitgelieferten vereinfacht-chinesischen Daten und `packs\gtasub_subs.zh-Hans.pack.sqlite` werden auf die neue Version gebracht.
- **Alte Kopien**: Der Installer ändert nur die aktive Kopie in `mods\`; eine alte `plugins\`-Kopie entfernst du ausdrücklich mit `-LoaderDirectory plugins` oder `-All`.

## Logs und Fehlerbehebung

Log: `<runner>\mods\GtaNativeSub.log` (ViceHook-/OpenSix-/6Mods-Anordnung; VISE-Installation wird nicht mehr unterstützt). Worker-Log: `mods\GtaNativeSub\bridge_worker.log`.

- **F8 reagiert nicht / kein Panel**: Prüfe zuerst, ob `<runner>\mods\GtaNativeSub.log` existiert und `GtaNativeSub 0.5.3 loader=...` enthält. Fehlt das Log, wurde die Mod nicht geladen: Prüfe `mods\ViceHook.dll` oder den `xinput1_4.dll`-Proxy und ob sie noch nur im alten `plugins\` liegt. Manager/Installer installieren jetzt nur noch nach `mods\`.
- **Panel erscheint, aber keine Untertitel**: Suche nach `caption bridge: worker layout=...` und `caption bridge started`. Bei 6Mods muss `layout=bundle` erscheinen; `caption bridge not started: missing ...` bedeutet, dass dem Paket `worker_assets\worker_bundle.txt` oder `runtime\python.exe` fehlt.
- **`calls=0`**: Die aktuelle Sitzung hat das native `subtitle_add` noch nicht aufgerufen. `calls=0` ist beim Fahren, Radiohören oder im Kleiderschrank normal; löse einen Story-Dialog / eine Zwischensequenz aus und prüfe erneut. Erst wenn es während eines Dialogs 0 bleibt, solltest du Profil oder andere Hooks untersuchen. Setze vorübergehend `log_matches=1`, um jedes `MATCH` / `MISS` zu protokollieren.
- **Keine Audio-Untertitel**: Prüfe, ob `mods\GtaSub.asi` und `AudioProbe.*` existieren; sieh im `bridge_worker.log` nach `[worker] init` / `emit` / `ticks=`. `ko` / `pt-BR` haben keine Songtext-Untertitel, weil das Upstream-Paket kein `music` enthält; das ist kein Fehler.
- **Sprachpaket-Download schlägt fehl**: Setze `proxy=http://127.0.0.1:7890` (dein Proxy) im Abschnitt `[update]` von `config.ini` oder nutze „Aus lokalem Paket installieren...“ mit `pack.<locale>.zip`. Der Manager liest auch den Systemproxy.
- **Kästchen statt Text**: Der Spielschrift fehlen Glyphen der Zielsprache; nutze eine Schrift/Sprache, die sie unterstützt.
- Vollständige Konfiguration, Profile, Installer-Details und Fehlerbehebung: [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) und [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).

## Übersetzungsquellen und Lizenz

- Übersetzungen und Audio-Cue-Daten stammen von **LocalizationPlus**: [`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) und [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus). Diese Version nutzt Upstream **v1.5.0** (Commit `6388ba88d137e9e74c540c3f509a315f77d9c8ef`, 2026-12-29); Vollständigkeit und Lücken für vereinfachtes Chinesisch, traditionelles Chinesisch, Русский, 한국어 und Português (Brasil) stehen in [docs/LANGUAGES.md](docs/LANGUAGES.md).
- Übersetzungen stehen unter **CC BY-SA 4.0**, zugeschrieben **LocalizationPlus translation contributors**; Spieldialoge, Songtexte, Namen und andere Quelltexte Dritter bleiben bei ihren Rechteinhabern, u. a. Rockstar Games / Take-Two Interactive. Siehe [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md).
- Code und Dokumentation dieses Projekts stehen unter **GNU GPL v3.0-only (GPL-3.0-only)** ([`LICENSE`](LICENSE)); Drittanbieter und Lizenzen stehen in [`NOTICE.txt`](NOTICE.txt), [`CONTRIBUTORS.md`](CONTRIBUTORS.md) und [`docs/REFERENCES.md`](docs/REFERENCES.md).

## Quellen, Tests und Dokumentation

```powershell
.\build.ps1 -Test                 # Build + Unit-Tests + Integrationstests (inkl. worker bundle layout)
.\installer\package.ps1           # Release-Paket bauen (nach dem Build; erzeugt worker_bundle.txt und SHA256SUMS)
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

Struktur: `src/` (C++-Plugin), `installer/` (Installer und Manager), `tools/` (Worker, Build- und Sprachwerkzeuge), `gamesub/` (Probe-Auswertung), `profiles/`, `tests/`, `docs/`. Diese Mod ist nicht mit Rockstar Games oder Take-Two Interactive verbunden, verteilt keine Spieldateien oder Anti-Tamper-Umgehungen und darf nicht in Mehrspieler- oder Anti-Cheat-Umgebungen verwendet werden.
