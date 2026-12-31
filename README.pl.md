# GtaNativeSub (natywne napisy do GTA VI)

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · **Polski**

> Bieżąca wersja **v0.5.3** · [Pobierz wydanie](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [Strona GTA6-Mods](https://gta6-mods.fr/en/gtavi-nativesubtitles/) · [Języki napisów i kompletność](docs/LANGUAGES.md)

Mod napisów do nieoficjalnego portu GTA VI na PC (Scarlett): **zastępuje natywne napisy dialogowe gry wybranym językiem i dodaje napisy do radia, tekstów piosenek, rozmów przechodniów i policji, które wcześniej ich nie miały.**

Od wersji 0.5.3 zawiera wielojęzyczny **menedżer napisów**, który instaluje/aktualizuje/naprawia/odinstalowuje mod oraz pozwala wybrać, pobrać i przełączać pięć opublikowanych języków napisów.

## Nowości w 0.5.3

- **Usunięto instalację przez VISE**: instalator nie wykrywa już ani nie zapisuje do `plugins\` VISE. Instaluje wyłącznie do `mods\` (ViceHook / OpenSix / 6Mods / LARP) lub w lokalizacjach ScriptHook VI / loader proxy. Runner VODKA, który nadal ma `vise_core.dll` i `plugins\`, nie dostaje już `plugins\` jako celu — mod nie trafi więc do folderu, który nigdy nie jest ładowany.
- **Naprawiono brak napisów po instalacji 6Mods / OpenSix**: 6Mods kopiuje tylko pliki danych i pomija wszystkie `.py`. Pakiet zawiera teraz `worker_assets\worker_bundle.txt`; worker napisów audio używa tego bundle jako fallbacku, więc panel F8 i napisy audio działają.
- **Wielojęzyczne napisy**: pięć opublikowanych pakietów językowych LocalizationPlus (uproszczony chiński, tradycyjny chiński, Русский, 한국어, Português (Brasil)); kompletność poniżej.
- **Nowy menedżer napisów** (`Manager.bat` / `管理.bat`, 12 języków interfejsu): wykrywa grę i mod, instaluje/aktualizuje/naprawia/odinstalowuje, wybiera i przełącza języki napisów oraz importuje lokalne pakiety językowe.
- **Panel w grze ograniczony do czterech zakładek** (Ogólne / Kategorie / Położenie / Panel): **zakładka „Aktualizacje” zostaje usunięta**; aktualizacje obsługuje teraz menedżer lub `Update.bat`.
- **Etykiety źródła napisów audio**: każdy napis audio ma teraz zlokalizowaną etykietę źródła w natywnym formacie `Mówiący: tekst` (nazwa stacji / „Tekst piosenki” / „Przechodzień” / „Funkcjonariusz” / „Dyspozytor” / „Kontrola lotnicza”). Każda kategoria może włączyć lub wyłączyć „Etykietę źródła” na swojej stronie stylu.
- **Domyślne ustawienia panelu**: radio domyślnie u góry; teksty piosenek, dialogi NPC i radio policyjne domyślnie u dołu, nad natywnymi dialogami; wszystkie sześć kategorii są wyświetlane z włączonymi etykietami źródła; tryb nakładki, `F8`, język interfejsu podążający za językiem napisów, skala 100% oraz kolory mówiącego / tekstu / obrysu: lawendowy / biały / czarny.
- **Przepisano wszystkie README** na 12 języków; linki na górze strony.

## Języki napisów i kompletność

Źródło: indeks wydania **v1.5.0** LocalizationPlus (wygenerowany 2026-12-29, commit `6388ba88`). Pełny zestaw referencyjny to **1 266 723** cue.

| Język | Kod | Ogółem | Radio/podcasty | Muzyka/teksty | Dialogi NPC | Radio policyjne | Uwagi |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| Chiński uproszczony | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | Dołączony do pakietu |
| Chiński tradycyjny | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | Pobierz/zaimportuj w menedżerze |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | Brakuje 503 cue NPC i 58 cue policji |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | Brak jeszcze tekstów piosenek |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | Brak jeszcze tekstów; brakuje 2 cue NPC i 38 cue radia |

- Ogólna kompletność liczona jest jako `approved / 1 266 723` z indeksu źródłowego. Pliki `data\*.nsr` zapisują tylko cue z niepustym źródłem i tłumaczeniem, więc liczba rekordów nieco się różni (chiński uproszczony: 1 266 671; 52 cue muzycznych nie ma w wersji źródłowej tekstu oryginalnego, więc są pomijane w NSR, ale pakiet napisów audio i tak je zawiera).
- Pakiety źródłowe `ko` / `pt-BR` nie zawierają jeszcze tekstów piosenek, więc kategoria „Muzyka i teksty” nie ma napisów; pozostałe kategorie działają.
- Rejestr języków źródłowych otwiera także `es`, `es-419`, `ja`, `fr`, `de`, `ar` i `fa`, ale **żaden pakiet nie został jeszcze opublikowany** (0% kompletności). Wkład zgłasza się u źródła.
- Zakładka „Języki napisów” menedżera czyta te same dane i pokazuje kompletność, brakujące kategorie oraz czy teksty piosenek są uwzględnione. Szczegóły: [docs/LANGUAGES.md](docs/LANGUAGES.md).

## Wymagania

1. **Windows 10/11 x64** z zainstalowanym i działającym nieoficjalnym portem GTA VI na PC (ta wersja jest dla Scarlett: `game\game_scarlett_master.exe`, znacznik czasu PE `0x6AF783D4`).
2. **Obsługiwany loader ASI** (wykrywany automatycznie; **instalacja VISE w `plugins\` została usunięta**):
   - **ViceHook 3.x**: `<runner>\mods\ViceHook.dll` (VODKA i podobne runnery ładują go, a potem pliki `.asi` obok; 6Mods też instaluje tutaj);
   - **OpenSix**: proxy `xinput1_4.dll` + `mods\`;
   - **ScriptHook VI**: `mods\GtaNativeSub\`;
   - lub ogólny loader ASI z proxy DLL (wymaga `-AllowUnknownLoader` lub istniejącej proxy DLL).
3. **Wersja gry**: profil celuje w znacznik czasu PE `0x6AF783D4` lub identyczny 16-bajtowy prolog `subtitle_add`; instalator to sprawdza.
4. **Glify języka docelowego**: czcionka gry musi umieć je wyświetlić (chiński wymaga glifów CJK; rosyjski, koreański i portugalski również wymagają swoich), inaczej pojawią się kwadraty.
5. Przed instalacją **zamknij grę i launcher**; zarezerwuj około 600 MB lub więcej. Każdy dodatkowy język napisów zajmuje około 280 MB (`data\<locale>.nsr`) i 235 MB (pakiet audio) plus tymczasową przestrzeń budowania.
6. Napisy audio wymagają dołączonego `GtaSub.asi`, przenośnego środowiska Python i `worker_assets\`; bez nich działa tylko zamiana natywnych dialogów.

## Instalacja

### Zalecane: menedżer napisów

1. Pobierz `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` z [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) i rozpakuj (sumy kontrolne są w załącznikach wydania / `SHA256SUMS.txt` w pakiecie).
2. Kliknij dwukrotnie **`Manager.bat`** lub **`管理.bat`** w rozpakowanym folderze, aby otworzyć menedżer napisów GtaNativeSub.
3. Zakładka **Mod**: menedżer odnajduje folder gry, runner i `mods\GtaNativeSub` oraz pokazuje stan instalacji. Kliknij „Zainstaluj mod”; po instalacji przycisk zmienia się w „Zaktualizuj mod” lub „Napraw mod”, dostępne jest też „Odinstaluj mod”. Każda operacja najpierw tworzy zweryfikowaną kopię zapasową.
4. Zakładka **Języki napisów**: wybierz język i kliknij „Zainstaluj / zaktualizuj język”. Menedżer pobiera `pack.<locale>.zip` z LocalizationPlus (około 130 MB; używa proxy systemowego lub `[update] proxy` z `config.ini`), weryfikuje SHA-256, tworzy `data\<locale>.nsr` i pasujący pakiet napisów audio oraz ustawia język jako bieżący.
   - Przy wolnym lub zablokowanym GitHubie pobierz `pack.<locale>.zip` przez proxy/przeglądarkę i użyj „Zainstaluj z lokalnego pakietu...”.
   - Zainstalowane języki można w każdej chwili przełączać przez „Ustaw jako bieżący język” bez ponownego pobierania.
   - `.nsr` i pakiet audio dla chińskiego uproszczonego są dołączone — pierwsza instalacja nie wymaga sieci.
5. Uruchom grę i naciśnij **F8**; kompletność, log i bieżący język pokazuje też menedżer.

> **Użytkownicy 6Mods**: możesz zainstalować nowy pakiet bezpośrednio przez 6Mods (kopiuje też `worker_assets\worker_bundle.txt`) lub zainstalować go w `mods\` za pomocą menedżera/instalatora. Oba sposoby ładują jedyną aktywną kopię z `mods\`.
>
> **Porządkowanie starych kopii / VISE**: jeśli starszy instalator umieścił mod w `plugins\` i F8 nic nie robiło, zainstaluj go w `mods\` przez menedżer/instalator. Starą kopię usuń jawnie poleceniem `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` (najpierw zweryfikowana kopia zapasowa, potem Kosz) lub dodaj `-All`, aby usunąć wszystkie kopie. Menedżer/instalator nigdy nie usuwa automatycznie nieaktywnych kopii. **Metoda instalacji VISE `plugins\` została usunięta i nie jest już automatycznym celem.**

### Wiersz poleceń (zaawansowani / środowiska bez GUI)

`Install.bat` / `安装.bat` pozostają 12-języcznym kreatorem konsolowym; `install.ps1`, `reinstall.ps1` i `uninstall.ps1` to wejścia wiersza poleceń (aktualizacja/odinstalowanie domyślnie tylko symuluje; `-Execute` wykonuje):

```powershell
# Tylko podgląd
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -DryRun

# Instalacja/aktualizacja bez nadzoru w aktywnym folderze mods
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Yes

# Aktualizacja lub naprawa (zachowuje ustawienia config.ini)
.\installer\reinstall.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Execute

# Odinstaluj kopię z aktywnego loadera
.\installer\uninstall.ps1 -RunnerPath "<runner folder>" -Execute
```

Automatyczne wykrywanie nie wybiera już `plugins\` jako celu; `-LoaderDirectory mods` jawnie wskazuje `mods\` (lub inny niestandardowy folder, bez gwarancji ładowania). Po sukcesie: `INSTALL_OK|...`, `REINSTALL_OK|...` lub `UNINSTALL_OK|...`.

## W grze

Naciśnij **F8**, aby otworzyć/zamknąć panel; `Tab` / `Shift+Tab` zmieniają stronę, `↑` / `↓` wybierają wiersz, `←` / `→` zmieniają wartość, `Enter` zatwierdza lub otwiera szczegóły, `Esc` wraca lub zamyka.

Cztery zakładki to **Ogólne / Kategorie / Położenie / Panel**. Kategorie konfigurują widoczność, etykietę źródła, pozycję, rozmiar czcionki oraz kolory mówiącego/tekstu/obrysu dla każdej z sześciu kategorii napisów audio; Położenie reguluje zakresy góra/dół/bok; Panel ustawia język interfejsu, klawisz menu, język wyświetlania i „Język tłumaczenia”.

- Dopóki panel jest otwarty, przechwytuje tylko potrzebne klawisze (strzałki, Enter, Esc, Backspace, Tab i bieżący skrót); WASD i pisanie nadal trafiają do gry.
- **Etykiety źródła**: wiersze prowadzącego audycję radiową pokazują nazwę stacji (w razie braku — „Radio”), teksty piosenek — „Tekst piosenki”, rozmowy przechodniów — „Przechodzień”, a radio policyjne pokazuje w zależności od roli „Dyspozytor”, „Kontrola lotnicza” lub „Funkcjonariusz”. Etykiety są lokalizowane w bieżącym języku napisów i używają natywnego formatu `Mówiący: tekst`. Na stronie stylu każdej kategorii można osobno wyłączyć „Etykietę źródła”; przełącznik „Pokaż kategorię” nadal decyduje o wyświetlaniu całej kategorii.
- **Domyślne ustawienia panelu**: radio u góry; teksty piosenek, dialogi NPC i radio policyjne u dołu (nad natywnymi dialogami); wszystkie sześć kategorii wyświetlane z włączonymi etykietami źródła; `caption_render=overlay`, `menu_language=auto`, `menu_hotkey=F8`, skala 100%, kolory mówiącego / tekstu / obrysu `#D9A6FF` / `#FFFFFF` / `#000000`. Każda zmiana działa natychmiast i jest zapisywana z powrotem w `config.ini`.
- Wiersz „Język tłumaczenia” przełącza na gorąco tekst natywnych napisów między zainstalowanymi plikami `data\*.nsr`; pakiet napisów audio podąża za ostatnim wyborem „Ustaw jako bieżący język” w menedżerze. Aby przełączyć oba razem, użyj menedżera.
- **Aktualizacje nie są w panelu w grze**: zaktualizuj z zakładki Mod menedżera lub uruchom `Update.bat` / `更新.bat` z pakietu po zamknięciu gry; zobacz „Aktualizacja / naprawa / odinstalowanie”.

## Jak działają języki napisów

- **Natywne napisy dialogowe**: `data\<locale>.nsr` to indeks tekstu tylko do odczytu; wtyczka podczepia `subtitle_add` gry i podmienia tekst dla aktywnego języka, a przy braku dopasowania zachowuje oryginał. Czcionka, obrys, czas trwania i format `Mówiący: tekst` pozostają pod kontrolą gry.
- **Napisy audio** (radio/podcasty, teksty piosenek, pobliskie przechodnie, policja): `worker_assets\gtasub_subs.pack.sqlite` zawiera dane cue. Menedżer tworzy `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite` dla wybranego języka i przełącza `worker_assets\gtasub_subs.pack.sqlite` na ten plik; `ko`/`pt-BR` nie mają cue tekstów piosenek, więc teksty się nie pojawiają.
- **Układ 6Mods / OpenSix**: 6Mods pomija `.py`, ale kopiuje `worker_assets\worker_bundle.txt`; log workera zapisuje `caption bridge: worker layout=bundle`, a napisy audio mimo to startują.
- **Etykiety źródła napisów audio**: etykiety takie jak „Tekst piosenki”, „Przechodzień”, „Funkcjonariusz”, „Dyspozytor”, „Kontrola lotnicza” i „Radio” są lokalizowane w bieżącym języku napisów (`locale` w `config.ini`) i aktualizują się przy następnym napisie po przełączeniu; nazwy stacji pozostają takie, jak w grze. Etykietę źródła każdej kategorii można wyłączyć na jej stronie stylu.
- Pakiety językowe i metadane opisuje `installer\languages.json`; `tools\install_language.py` obsługuje pobieranie, weryfikację, budowanie i aktywację. Instalacja ręczna i import lokalny korzystają z tej samej ścieżki.

## Aktualizacja / naprawa / odinstalowanie

- **Menedżer**: „Zaktualizuj mod”, „Napraw mod” i „Odinstaluj mod” w zakładce Mod wywołują instalator, po czym odświeżają stan i pokazują log.
- **Aktualizacja online**: `Update.bat` / `更新.bat` w pakiecie (po instalacji także `<loader>\GtaNativeSub\update.bat`) pytają o najnowsze wydanie GitHub, weryfikują SHA-256 i uruchamiają kreator nowego pakietu; gdy GitHub jest zablokowany, użyj `-Proxy http://127.0.0.1:7890`. **Aktualizacji nie ma już w panelu w grze** (zakładka „Aktualizacje” została usunięta w 0.5.3); panel w grze zachowuje tylko ustawienia napisów i ich stylu.
- **Proxy**: ustaw `[update] proxy=` w `config.ini`, a aktualizacje menedżera, pobieranie pakietów językowych i instalacje online będą go używać; `Update.bat` przyjmuje `-Proxy` lub korzysta ze zmiennych środowiskowych / proxy systemowego.
- **Kopie zapasowe**: aktualizacje/odinstalowanie najpierw tworzą kopię zapasową weryfikowaną plik po pliku (SHA-256) w `<loader>\.disabled\GtaNativeSub-...`, a potem przenoszą pliki do Kosza; aktualizacje zachowują `config.ini` i dodają nowe wartości domyślne.
- **Zachowanie języków**: aktualizacje/naprawy przez menedżera lub `Update.bat` zachowują inne zainstalowane języki napisów (`data\*.nsr`), ich pakiety audio i pamięć podręczną pobrań, a bieżący język pozostaje aktywny; wbudowane dane chińskiego uproszczonego i `packs\gtasub_subs.zh-Hans.pack.sqlite` są odświeżane do nowej wersji.
- **Stare kopie**: instalator dotyka tylko aktywnej kopii w `mods\`; starą kopię `plugins\` usuń jawnie przez `-LoaderDirectory plugins` lub `-All`.

## Logi i rozwiązywanie problemów

Log: `<runner>\mods\GtaNativeSub.log` (układ ViceHook / OpenSix / 6Mods; instalacja VISE nie jest już obsługiwana). Log workera: `mods\GtaNativeSub\bridge_worker.log`.

- **F8 nic nie robi / brak panelu**: najpierw sprawdź, czy `<runner>\mods\GtaNativeSub.log` istnieje i zawiera `GtaNativeSub 0.5.3 loader=...`. Brak logu oznacza, że mod nie został załadowany — sprawdź `mods\ViceHook.dll` lub proxy `xinput1_4.dll` i upewnij się, że nie jest zainstalowany tylko w starym `plugins\`. Menedżer/instalator instaluje teraz wyłącznie w `mods\`.
- **Panel się pojawia, ale brak napisów**: poszukaj `caption bridge: worker layout=...` i `caption bridge started`. Układ 6Mods powinien pokazać `layout=bundle`; `caption bridge not started: missing ...` oznacza brak `worker_assets\worker_bundle.txt` lub `runtime\python.exe` w pakiecie.
- **`calls=0`**: bieżąca sesja nie wywołała jeszcze natywnego `subtitle_add`. `calls=0` jest normalne podczas jazdy, słuchania radia lub w szafie; wywołaj dialog fabularny / przerywnik i sprawdź ponownie. Badaj profil lub inne hooki tylko wtedy, gdy pozostaje 0 podczas dialogu. Ustaw tymczasowo `log_matches=1`, aby logować każde `MATCH` / `MISS`.
- **Brak napisów audio**: potwierdź, że istnieją `mods\GtaSub.asi` i `AudioProbe.*`; sprawdź `bridge_worker.log` pod kątem `[worker] init` / `emit` / `ticks=`. `ko` / `pt-BR` nie mają napisów tekstów piosenek, bo pakiet źródłowy nie zawiera `music`; to nie jest usterka.
- **Pobieranie pakietu językowego nie działa**: ustaw `proxy=http://127.0.0.1:7890` (twoje proxy) w sekcji `[update]` pliku `config.ini` albo użyj „Zainstaluj z lokalnego pakietu...” z `pack.<locale>.zip`. Menedżer czyta też proxy systemowe.
- **Kwadraty zamiast tekstu**: czcionce gry brakuje glifów języka docelowego; użyj czcionki/języka, które je obsługują.
- Pełna konfiguracja, profile, szczegóły instalatora i rozwiązywanie problemów: [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) i [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).

## Źródła tłumaczeń i licencja

- Tłumaczenia i dane cue audio pochodzą z **LocalizationPlus**: [`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) i [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus). Ta wersja używa źródłowego **v1.5.0** (commit `6388ba88d137e9e74c540c3f509a315f77d9c8ef`, 2026-12-29); kompletność i braki dla chińskiego uproszczonego, chińskiego tradycyjnego, Русский, 한국어 i Português (Brasil) są w [docs/LANGUAGES.md](docs/LANGUAGES.md).
- Tłumaczenia są na licencji **CC BY-SA 4.0**, z uznaniem **LocalizationPlus translation contributors**; dialogi, teksty piosenek, nazwy i inne teksty źródłowe stron trzecich pozostają własnością ich właścicieli, m.in. Rockstar Games / Take-Two Interactive. Zobacz [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md).
- Kod i dokumentacja tego projektu są na licencji **GNU GPL v3.0-only (GPL-3.0-only)** ([`LICENSE`](LICENSE)); autorzy i licencje stron trzecich w [`NOTICE.txt`](NOTICE.txt), [`CONTRIBUTORS.md`](CONTRIBUTORS.md) i [`docs/REFERENCES.md`](docs/REFERENCES.md).

## Źródła, testy i dokumentacja

```powershell
.\build.ps1 -Test                 # kompilacja + testy jednostkowe + testy integracyjne (w tym układ worker bundle)
.\installer\package.ps1           # zbuduj pakiet wydania (po kompilacji; generuje worker_bundle.txt i SHA256SUMS)
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

Struktura: `src/` (wtyczka C++), `installer/` (instalator i menedżer), `tools/` (worker, narzędzia budowania i językowe), `gamesub/` (analiza sond), `profiles/`, `tests/`, `docs/`. Ten mod nie jest powiązany z Rockstar Games ani Take-Two Interactive, nie dystrybuuje plików gry ani obejść zabezpieczeń i nie powinien być używany w trybie wieloosobowym ani w środowiskach anty-cheat.
