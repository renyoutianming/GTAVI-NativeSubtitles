# GtaNativeSub (sottotitoli nativi per GTA VI)

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · **Italiano** · [Polski](README.pl.md)

> Versione attuale **v0.5.3** · [Scarica la release](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [Pagina GTA6-Mods](https://gta6-mods.fr/en/gtavi-nativesubtitles/) · [Lingue dei sottotitoli e completezza](docs/LANGUAGES.md)

Una mod di sottotitoli per la porta PC non ufficiale di GTA VI (Scarlett): **sostituisce i sottotitoli dei dialoghi nativi del gioco con la lingua scelta e aggiunge sottotitoli per radio, testi delle canzoni, conversazioni dei passanti e polizia, che prima non ne avevano.**

Dalla 0.5.3 include un **gestore dei sottotitoli** multilingue che installa/aggiorna/ripara/disinstalla la mod e permette di scegliere, scaricare e cambiare tra cinque lingue di sottotitoli pubblicate.

## Novità della 0.5.3

- **Installazione VISE rimossa**: l'installer non rileva più né scrive in `plugins\` di VISE. Installa solo in `mods\` (ViceHook / OpenSix / 6Mods / LARP) oppure nelle posizioni ScriptHook VI / loader proxy. Un runner VODKA che conserva ancora `vise_core.dll` e `plugins\` non riceve più `plugins\` come destinazione: la mod non può più finire in una cartella che non viene mai caricata.
- **Risolti i sottotitoli mancanti con 6Mods / OpenSix**: 6Mods copia solo i file di dati e salta tutti i `.py`. Il pacchetto ora include `worker_assets\worker_bundle.txt`; il worker dei sottotitoli audio ripiega su quel bundle, così il pannello F8 e i sottotitoli audio funzionano.
- **Sottotitoli multilingue**: cinque pacchetti di lingua LocalizationPlus pubblicati (cinese semplificato, cinese tradizionale, Русский, 한국어, Português (Brasil)); la completezza è elencata sotto.
- **Nuovo gestore dei sottotitoli** (`Manager.bat` / `管理.bat`, 12 lingue dell'interfaccia): rileva gioco e mod, installa/aggiorna/ripara/disinstalla, seleziona e cambia le lingue dei sottotitoli e importa pacchetti di lingua locali.
- **Pannello in gioco ridotto a quattro schede** (Generale / Categorie / Posizione / Pannello): **la scheda «Aggiornamenti» viene rimossa**; gli aggiornamenti vengono gestiti dal gestore o da `Update.bat`.
- **Etichette sorgente dei sottotitoli audio**: ogni sottotitolo audio mostra ora un'etichetta sorgente localizzata nel formato nativo `Interlocutore: testo` (nome dell'emittente / «Testo» / «Passante» / «Agente» / «Operatore» / «Coordinamento aereo»). Ogni categoria può attivare o disattivare «Etichetta sorgente» nella propria pagina di stile.
- **Impostazioni predefinite del pannello**: radio in alto per impostazione predefinita; testi, dialoghi NPC e radio di polizia in basso, sopra i dialoghi nativi; tutte e sei le categorie sono mostrate con le etichette sorgente attive; modalità overlay, `F8`, lingua dell'interfaccia che segue quella dei sottotitoli, scala 100% e colori parlante / testo / contorno lavanda / bianco / nero.
- **Tutti i README riscritti** in 12 lingue; vedi i link in alto.

## Lingue dei sottotitoli e completezza

Fonte: indice di rilascio **v1.5.0** di LocalizationPlus a monte (generato il 2026-12-29, commit `6388ba88`). Il set di riferimento completo comprende **1.266.723** cue.

| Lingua | Codice | Complessiva | Radio/podcast | Musica/testi | Dialoghi NPC | Radio di polizia | Note |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| Cinese semplificato | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | Incluso nel pacchetto |
| Cinese tradizionale | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | Da scaricare/importare nel gestore |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | Mancano 503 cue NPC e 58 cue polizia |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | Non ancora testi delle canzoni |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | Non ancora testi; mancano 2 cue NPC e 38 cue radio |

- La completezza complessiva è `approved / 1.266.723` dall'indice a monte. I file `data\*.nsr` contengono solo cue con sorgente e traduzione non vuote, quindi il numero di record varia leggermente (cinese semplificato: 1.266.671; 52 cue musicali non hanno il testo sorgente a monte, quindi vengono saltati nell'NSR, ma il pacchetto di sottotitoli audio li include comunque).
- I pacchetti a monte `ko` / `pt-BR` non includono ancora i testi, quindi la categoria «Musica e testi» non ha sottotitoli; le altre funzionano.
- Il registro delle lingue a monte apre anche `es`, `es-419`, `ja`, `fr`, `de`, `ar` e `fa`, ma **non è ancora pubblicato alcun pacchetto** (0% di completezza). I contributi vanno inviati a monte.
- La scheda «Lingue dei sottotitoli» del gestore legge gli stessi dati e mostra completezza, categorie mancanti e presenza dei testi. Dettagli: [docs/LANGUAGES.md](docs/LANGUAGES.md).

## Requisiti

1. **Windows 10/11 x64** con la porta PC non ufficiale di GTA VI installata e giocabile (questa versione è per Scarlett: `game\game_scarlett_master.exe`, timestamp PE `0x6AF783D4`).
2. **Un loader ASI supportato** (rilevato automaticamente; **l'installazione VISE in `plugins\` è stata rimossa**):
   - **ViceHook 3.x**: `<runner>\mods\ViceHook.dll` (VODKA e runner simili lo caricano, poi i file `.asi` accanto; anche 6Mods installa qui);
   - **OpenSix**: proxy `xinput1_4.dll` + `mods\`;
   - **ScriptHook VI**: `mods\GtaNativeSub\`;
   - oppure un loader ASI generico con proxy DLL (richiede `-AllowUnknownLoader` o una proxy DLL già presente).
3. **Versione del gioco**: il profilo mira al timestamp PE `0x6AF783D4` o allo stesso prologo di 16 byte di `subtitle_add`; l'installer lo verifica.
4. **Glifi della lingua di destinazione**: il font del gioco deve poterli mostrare (il cinese richiede glifi CJK; russo, coreano e portoghese richiedono i propri), altrimenti appaiono dei quadrati.
5. Chiudi gioco e launcher prima dell'installazione; riserva circa 600 MB o più. Ogni lingua aggiuntiva richiede circa 280 MB (`data\<locale>.nsr`) e 235 MB (pacchetto audio), più spazio temporaneo di build.
6. I sottotitoli audio richiedono la `GtaSub.asi` inclusa, il runtime Python portatile e `worker_assets\`; senza di essi funziona solo la sostituzione dei dialoghi nativi.

## Installazione

### Consigliato: il gestore dei sottotitoli

1. Scarica `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` da [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) ed estrailo (i checksum sono negli allegati della release / `SHA256SUMS.txt` nel pacchetto).
2. Fai doppio clic su **`Manager.bat`** o **`管理.bat`** nella cartella estratta per aprire il gestore dei sottotitoli GtaNativeSub.
3. Scheda **Mod**: il gestore trova la cartella del gioco, il runner e `mods\GtaNativeSub` e mostra lo stato. Clicca «Installa mod»; una volta installata il pulsante diventa «Aggiorna mod» o «Ripara mod», ed è disponibile anche «Disinstalla mod». Ogni operazione esegue prima un backup verificato.
4. Scheda **Lingue dei sottotitoli**: scegli una lingua e clicca «Installa / aggiorna lingua». Il gestore scarica `pack.<locale>.zip` da LocalizationPlus (circa 130 MB; usa il proxy di sistema o `[update] proxy` di `config.ini`), verifica SHA-256, crea `data\<locale>.nsr` e il pacchetto di sottotitoli audio corrispondente e attiva la lingua.
   - Se GitHub è lento o bloccato, scarica `pack.<locale>.zip` con proxy/browser e usa «Installa da pacchetto locale...».
   - Le lingue installate si cambiano in qualsiasi momento con «Imposta come lingua attuale», senza riscaricare.
   - `.nsr` e pacchetto audio del cinese semplificato sono inclusi: la prima installazione non richiede rete.
5. Avvia il gioco e premi **F8**; completezza, log e lingua attuale sono mostrati anche nel gestore.

> **Utenti 6Mods**: puoi installare il nuovo pacchetto direttamente con 6Mods (copia anche `worker_assets\worker_bundle.txt`) oppure installarlo in `mods\` con gestore/installer. Entrambi caricano l'unica copia attiva in `mods\`.
>
> **Pulizia delle vecchie copie / VISE**: se un vecchio installer ha messo la mod in `plugins\` e F8 non faceva nulla, installala in `mods\` con gestore/installer. Rimuovi la vecchia copia con `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` (prima backup verificato, poi Cestino), oppure aggiungi `-All` per pulire tutte le copie. Gestore/installer non eliminano mai automaticamente le copie inattive. **Il metodo di installazione VISE `plugins\` è rimosso e non è più una destinazione automatica.**

### Riga di comando (utenti avanzati / ambienti senza GUI)

`Install.bat` / `安装.bat` restano la procedura guidata console in 12 lingue; `install.ps1`, `reinstall.ps1` e `uninstall.ps1` sono i punti d'ingresso da riga di comando (aggiornamento/disinstallazione simulano per impostazione predefinita; aggiungi `-Execute` per agire):

```powershell
# Solo anteprima
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -DryRun

# Installazione/aggiornamento senza interazione nella cartella mods attiva
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Yes

# Aggiorna o ripara (conserva le impostazioni di config.ini)
.\installer\reinstall.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Execute

# Disinstalla la copia nel loader attivo
.\installer\uninstall.ps1 -RunnerPath "<runner folder>" -Execute
```

Il rilevamento automatico non sceglie più `plugins\` come destinazione; `-LoaderDirectory mods` seleziona esplicitamente `mods\` (o un'altra cartella personalizzata, non garantita come caricata). In caso di successo: `INSTALL_OK|...`, `REINSTALL_OK|...` o `UNINSTALL_OK|...`.

## Nel gioco

Premi **F8** per aprire/chiudere il pannello; `Tab` / `Shift+Tab` cambiano pagina, `↑` / `↓` selezionano una riga, `←` / `→` modificano un valore, `Enter` conferma o apre i dettagli, `Esc` torna indietro o chiude.

Le quattro schede sono **Generale / Categorie / Posizione / Pannello**. La scheda Categorie configura visualizzazione, etichetta sorgente, posizione, dimensione testo e colori parlante/testo/contorno per ciascuna delle sei categorie di sottotitoli audio; Posizione regola gli intervalli alto/basso/laterale; Pannello imposta lingua dell'interfaccia, tasto del menu, lingua di visualizzazione e «Lingua di traduzione».

- Mentre il pannello è aperto intercetta solo i tasti che gli servono (frecce, Enter, Esc, Backspace, Tab e la scorciatoia attuale); WASD e la digitazione arrivano comunque al gioco.
- **Etichette sorgente**: le righe del conduttore radio mostrano il nome dell'emittente (in mancanza, «Radio»), i testi mostrano «Testo», le chiacchiere dei passanti mostrano «Passante» e la radio di polizia mostra, in base al ruolo, «Operatore», «Coordinamento aereo» o «Agente». Le etichette sono localizzate nella lingua attuale dei sottotitoli e usano il formato nativo `Interlocutore: testo`. Nella pagina di stile di ogni categoria si può disattivare «Etichetta sorgente» singolarmente; l'interruttore «Mostra questa categoria» controlla ancora se l'intera categoria viene visualizzata.
- **Impostazioni predefinite del pannello**: radio in alto; testi, dialoghi NPC e radio di polizia in basso (sopra i dialoghi nativi); tutte e sei le categorie mostrate con le etichette sorgente attive; `caption_render=overlay`, `menu_language=auto`, `menu_hotkey=F8`, scala 100%, colori parlante / testo / contorno `#D9A6FF` / `#FFFFFF` / `#000000`. Ogni modifica si applica subito e viene riscritta in `config.ini`.
- La riga «Lingua di traduzione» cambia a caldo il testo dei sottotitoli nativi tra i file `data\*.nsr` installati; il pacchetto di sottotitoli audio segue l'ultima scelta «Imposta come lingua attuale» del gestore. Per cambiare entrambi insieme, usa il gestore.
- **Gli aggiornamenti non sono nel pannello in gioco**: aggiorna dalla scheda Mod del gestore oppure esegui `Update.bat` / `更新.bat` dal pacchetto dopo aver chiuso il gioco; vedi «Aggiornamento / riparazione / disinstallazione».

## Come funzionano le lingue dei sottotitoli

- **Sottotitoli dei dialoghi nativi**: `data\<locale>.nsr` è un indice di testo in sola lettura; il plugin aggancia `subtitle_add` del gioco e sostituisce il testo per la lingua attiva, mantenendo l'originale se non trova corrispondenze. Font, contorno, durata e formato `Interlocutore: testo` restano sotto il controllo del gioco.
- **Sottotitoli audio** (radio/podcast, testi, passanti vicini, polizia): `worker_assets\gtasub_subs.pack.sqlite` contiene i dati dei cue. Il gestore crea `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite` per la lingua scelta e sposta `worker_assets\gtasub_subs.pack.sqlite` su quel file; `ko`/`pt-BR` non hanno cue dei testi, quindi i testi non compaiono.
- **Disposizione 6Mods / OpenSix**: 6Mods salta i `.py` ma copia `worker_assets\worker_bundle.txt`; il log del worker scrive `caption bridge: worker layout=bundle` e i sottotitoli audio partono comunque.
- **Etichette sorgente dei sottotitoli audio**: etichette come «Testo», «Passante», «Agente», «Operatore», «Coordinamento aereo» e «Radio» vengono localizzate nella lingua attuale dei sottotitoli (`locale` di `config.ini`) e si aggiornano con il sottotitolo successivo dopo il cambio; i nomi delle emittenti restano quelli del gioco. L'etichetta sorgente di ogni categoria può essere disattivata nella relativa pagina di stile.
- I pacchetti di lingua e i metadati sono descritti da `installer\languages.json`; `tools\install_language.py` gestisce download, verifica, build e attivazione. L'installazione manuale e l'import locale seguono lo stesso percorso.

## Aggiornamento / riparazione / disinstallazione

- **Gestore**: «Aggiorna mod», «Ripara mod» e «Disinstalla mod» nella scheda Mod chiamano l'installer, poi aggiornano lo stato e mostrano il log.
- **Aggiornamento online**: `Update.bat` / `更新.bat` nel pacchetto (e `<loader>\GtaNativeSub\update.bat` dopo l'installazione) interrogano l'ultima release GitHub, verificano SHA-256 e avviano la procedura guidata del nuovo pacchetto; usa `-Proxy http://127.0.0.1:7890` se GitHub è bloccato. **Gli aggiornamenti non sono più nel pannello in gioco** (la scheda «Aggiornamenti» è stata rimossa nella 0.5.3); il pannello in gioco conserva solo le impostazioni di sottotitoli e del loro stile.
- **Proxy**: imposta `[update] proxy=` in `config.ini` e gli aggiornamenti del gestore, i download dei pacchetti di lingua e le installazioni online lo useranno; `Update.bat` accetta `-Proxy` oppure usa le variabili d'ambiente / il proxy di sistema.
- **Backup**: aggiornamenti/disinstallazioni creano prima un backup verificato file per file (SHA-256) in `<loader>\.disabled\GtaNativeSub-...`, poi spostano i file nel Cestino; gli aggiornamenti conservano `config.ini` e aggiungono i nuovi valori predefiniti.
- **Conservazione delle lingue**: aggiornamenti/riparazioni tramite il gestore o `Update.bat` mantengono le altre lingue di sottotitoli installate (`data\*.nsr`), i relativi pacchetti audio e la cache dei download, e la lingua attiva resta invariata; i dati integrati in cinese semplificato e `packs\gtasub_subs.zh-Hans.pack.sqlite` vengono aggiornati alla nuova versione.
- **Vecchie copie**: l'installer tocca solo la copia attiva in `mods\`; rimuovi una vecchia copia `plugins\` esplicitamente con `-LoaderDirectory plugins` o `-All`.

## Log e risoluzione dei problemi

Log: `<runner>\mods\GtaNativeSub.log` (disposizione ViceHook / OpenSix / 6Mods; l'installazione VISE non è più supportata). Log del worker: `mods\GtaNativeSub\bridge_worker.log`.

- **F8 non fa nulla / nessun pannello**: verifica prima che `<runner>\mods\GtaNativeSub.log` esista e contenga `GtaNativeSub 0.5.3 loader=...`. Se non c'è log, la mod non è stata caricata: controlla `mods\ViceHook.dll` o il proxy `xinput1_4.dll` e assicurati che non sia ancora installata solo nel vecchio `plugins\`. Gestore/installer ora installano solo in `mods\`.
- **Il pannello compare ma nessun sottotitolo**: cerca `caption bridge: worker layout=...` e `caption bridge started`. Una disposizione 6Mods deve mostrare `layout=bundle`; `caption bridge not started: missing ...` indica che al pacchetto manca `worker_assets\worker_bundle.txt` o `runtime\python.exe`.
- **`calls=0`**: la sessione corrente non ha ancora chiamato il `subtitle_add` nativo. `calls=0` è normale in auto, alla radio o nello spogliatoio; attiva un dialogo di missione / una scena e ricontrolla. Indaga profilo o altri hook solo se resta 0 durante un dialogo. Imposta temporaneamente `log_matches=1` per registrare ogni `MATCH` / `MISS`.
- **Nessun sottotitolo audio**: verifica che `mods\GtaSub.asi` e `AudioProbe.*` esistano; controlla `bridge_worker.log` per `[worker] init` / `emit` / `ticks=`. `ko` / `pt-BR` non hanno sottotitoli dei testi perché il pacchetto a monte non contiene `music`; non è un guasto.
- **Download del pacchetto di lingua non riuscito**: imposta `proxy=http://127.0.0.1:7890` (il tuo proxy) nella sezione `[update]` di `config.ini`, oppure usa «Installa da pacchetto locale...» con `pack.<locale>.zip`. Il gestore legge anche il proxy di sistema.
- **Quadrati al posto del testo**: il font del gioco non ha i glifi della lingua di destinazione; usa un font/lingua che li supporti.
- Configurazione completa, profili, dettagli dell'installer e risoluzione dei problemi: [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) e [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).

## Origine delle traduzioni e licenza

- Traduzioni e dati dei cue audio provengono da **LocalizationPlus**: [`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) e [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus). Questa versione usa l'upstream **v1.5.0** (commit `6388ba88d137e9e74c540c3f509a315f77d9c8ef`, 2026-12-29); completezza e mancanze per cinese semplificato, cinese tradizionale, Русский, 한국어 e Português (Brasil) sono in [docs/LANGUAGES.md](docs/LANGUAGES.md).
- Le traduzioni sono sotto licenza **CC BY-SA 4.0**, accreditate a **LocalizationPlus translation contributors**; dialoghi, testi delle canzoni, nomi e altri testi sorgente di terzi restano ai rispettivi titolari, tra cui Rockstar Games / Take-Two Interactive. Vedi [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md).
- Codice e documentazione di questo progetto sono sotto **GNU GPL v3.0-only (GPL-3.0-only)** ([`LICENSE`](LICENSE)); autori e licenze di terzi sono in [`NOTICE.txt`](NOTICE.txt), [`CONTRIBUTORS.md`](CONTRIBUTORS.md) e [`docs/REFERENCES.md`](docs/REFERENCES.md).

## Sorgenti, test e documentazione

```powershell
.\build.ps1 -Test                 # build + unit test + integration test (inclusa la disposizione worker bundle)
.\installer\package.ps1           # crea il pacchetto di rilascio (dopo la build; genera worker_bundle.txt e SHA256SUMS)
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

Struttura: `src/` (plugin C++), `installer/` (installer e gestore), `tools/` (worker, strumenti di build e linguistici), `gamesub/` (analisi delle sonde), `profiles/`, `tests/`, `docs/`. Questa mod non è affiliata a Rockstar Games né a Take-Two Interactive, non distribuisce file di gioco né aggiramenti anti-manomissione e non deve essere usata in multiplayer o ambienti anti-cheat.
