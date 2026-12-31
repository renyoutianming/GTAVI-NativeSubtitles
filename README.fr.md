# GtaNativeSub (sous-titres natifs pour GTA VI)

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · **Français** · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Polski](README.pl.md)

> Version actuelle **v0.5.3** · [Télécharger la version publiée](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [Page GTA6-Mods](https://gta6-mods.fr/en/gtavi-nativesubtitles/) · [Langues de sous-titres et complétude](docs/LANGUAGES.md)

Un mod de sous-titres pour le portage PC non officiel de GTA VI (Scarlett) : **il remplace les sous-titres de dialogue natifs du jeu par la langue de votre choix et ajoute des sous-titres pour la radio, les paroles des chansons, les conversations des passants et les communications de police qui n'en avaient pas.**

Depuis 0.5.3, il est livré avec un **gestionnaire de sous-titres** multilingue qui installe/met à jour/répare/désinstalle le mod et permet de choisir, télécharger et basculer entre cinq langues de sous-titres publiées.

## Nouveautés de 0.5.3

- **Installation par VISE supprimée** : l'installateur ne détecte plus et n'écrit plus dans `plugins\` de VISE. Il installe dans `mods\` (ViceHook / OpenSix / 6Mods / LARP) ou aux emplacements ScriptHook VI / chargeur proxy. Un runner VODKA qui conserve encore `vise_core.dll` et `plugins\` ne se voit plus proposer `plugins\` : le mod ne peut plus être installé dans un dossier qui n'est jamais chargé.
- **Correction de l'absence de sous-titres avec 6Mods / OpenSix** : 6Mods ne copie que les fichiers de données et ignore tous les `.py`. Le paquet fournit désormais `worker_assets\worker_bundle.txt` ; le worker des sous-titres audio se rabat sur ce bundle, et le panneau F8 comme les sous-titres audio fonctionnent.
- **Sous-titres multilingues** : cinq paquets de langue LocalizationPlus publiés (chinois simplifié, chinois traditionnel, Русский, 한국어, Português (Brasil)) ; la complétude figure ci-dessous.
- **Nouveau gestionnaire de sous-titres** (`Manager.bat` / `管理.bat`, 12 langues d'interface) : il détecte le jeu et le mod, installe/met à jour/répare/désinstalle, sélectionne et bascule les langues de sous-titres, et importe des paquets de langue locaux.
- **Panneau en jeu réduit à quatre onglets** (Général / Catégories / Placement / Panneau) : **l'onglet « Mises à jour » est supprimé** ; les mises à jour passent désormais par le gestionnaire ou `Update.bat`.
- **Libellés de source des sous-titres audio** : chaque sous-titre audio porte désormais un libellé de source localisé au format natif `Locuteur : texte` (nom de la station / « Paroles » / « Passant » / « Agent » / « Opérateur » / « Contrôle aérien »). Chaque catégorie peut activer ou désactiver « Libellé de source » sur sa page de style.
- **Réglages par défaut du panneau** : la radio s'affiche en haut ; les paroles, les dialogues des PNJ et la radio de police s'affichent en bas, au-dessus des dialogues natifs ; les six catégories sont affichées avec les libellés de source activés ; mode superposition, `F8`, langue de l'interface suivant celle des sous-titres, échelle 100 %, couleurs locuteur / texte / contour : lavande / blanc / noir.
- **Tous les README réécrits** en 12 langues ; voir les liens en haut de page.

## Langues de sous-titres et complétude

Source : index de publication **v1.5.0** de LocalizationPlus en amont (généré le 2026-12-29, commit `6388ba88`). L'ensemble de référence complet compte **1 266 723** cues.

| Langue | Code | Global | Radio/podcasts | Musique/paroles | Dialogue PNJ | Radio de police | Remarques |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| Chinois simplifié | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | Fourni avec le paquet |
| Chinois traditionnel | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | À télécharger/importer dans le gestionnaire |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | Manque 503 cues PNJ et 58 cues police |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | Pas encore de paroles de chansons |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | Pas encore de paroles ; manque 2 cues PNJ et 38 cues radio |

- La complétude globale est calculée par `approved / 1 266 723` dans l'index amont. Les fichiers `data\*.nsr` ne stockent que les cues dont la source et la traduction sont non vides ; le nombre d'enregistrements diffère donc légèrement (chinois simplifié : 1 266 671 ; 52 cues de musique n'ont pas de texte source en amont, donc ils sont absents du NSR, mais le paquet de sous-titres audio les inclut quand même).
- Les paquets amont `ko` / `pt-BR` n'incluent pas encore de paroles, donc la catégorie « Musique et paroles » n'a pas de sous-titres ; les autres catégories fonctionnent.
- Le registre de langues amont ouvre aussi `es`, `es-419`, `ja`, `fr`, `de`, `ar` et `fa`, mais **aucun paquet n'est publié** pour l'instant (0 % de complétude). Les contributions se font en amont.
- L'onglet « Langues de sous-titres » du gestionnaire lit ces mêmes données et affiche la complétude, les catégories manquantes et la présence des paroles. Détails : [docs/LANGUAGES.md](docs/LANGUAGES.md).

## Prérequis

1. **Windows 10/11 x64**, avec le portage PC non officiel de GTA VI installé et jouable (cette version cible Scarlett : `game\game_scarlett_master.exe`, horodatage PE `0x6AF783D4`).
2. **Un chargeur ASI pris en charge** (détecté automatiquement ; **l'installation VISE `plugins\` est supprimée**) :
   - **ViceHook 3.x** : `<runner>\mods\ViceHook.dll` (VODKA et les runners similaires le chargent, puis les fichiers `.asi` à côté ; 6Mods installe aussi ici) ;
   - **OpenSix** : proxy `xinput1_4.dll` + `mods\` ;
   - **ScriptHook VI** : `mods\GtaNativeSub\` ;
   - ou un chargeur ASI générique à proxy DLL (nécessite `-AllowUnknownLoader` ou un proxy DLL déjà présent).
3. **Version du jeu** : le profil cible l'horodatage PE `0x6AF783D4` ou le même prologue de 16 octets de `subtitle_add` ; l'installateur vérifie ce point.
4. **Glyphes de la langue cible** : la police du jeu doit pouvoir les afficher (le chinois nécessite des glyphes CJK ; le russe, le coréen et le portugais nécessitent aussi leurs glyphes), sinon les sous-titres apparaissent en carrés.
5. Fermez le jeu et le lanceur avant l'installation ; prévoyez environ 600 Mo ou plus. Chaque langue supplémentaire ajoute environ 280 Mo (`data\<locale>.nsr`) et 235 Mo (paquet audio), plus l'espace temporaire de compilation.
6. Les sous-titres audio nécessitent le `GtaSub.asi` fourni, le runtime Python portable et `worker_assets\` ; sans eux, seul le remplacement des dialogues natifs fonctionne.

## Installation

### Recommandé : le gestionnaire de sous-titres

1. Téléchargez `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` depuis [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) et extrayez-le (les sommes de contrôle figurent dans les pièces jointes de la release / `SHA256SUMS.txt` dans le paquet).
2. Double-cliquez sur **`Manager.bat`** ou **`管理.bat`** dans le dossier extrait pour ouvrir le gestionnaire de sous-titres GtaNativeSub.
3. Onglet **Mod** : le gestionnaire recherche le dossier du jeu, le runner et `mods\GtaNativeSub`, puis affiche l'état. Cliquez sur « Installer le mod » ; une fois installé, le bouton devient « Mettre à jour le mod » ou « Réparer le mod », et « Désinstaller le mod » est aussi disponible. Chaque opération commence par une sauvegarde vérifiée.
4. Onglet **Langues de sous-titres** : choisissez une langue puis « Installer / mettre à jour la langue ». Le gestionnaire télécharge `pack.<locale>.zip` depuis LocalizationPlus (environ 130 Mo ; utilise le proxy système ou `[update] proxy` de `config.ini`), vérifie le SHA-256, construit `data\<locale>.nsr` et le paquet de sous-titres audio correspondant, puis active la langue.
   - Si GitHub est lent ou inaccessible, téléchargez `pack.<locale>.zip` avec un proxy/un navigateur et utilisez « Installer depuis un pack local... ».
   - Les langues installées peuvent être basculées à tout moment avec « Définir comme langue actuelle », sans retélécharger.
   - Le `.nsr` et le paquet audio du chinois simplifié sont fournis avec le paquet : la première installation ne nécessite aucun réseau.
5. Lancez le jeu et appuyez sur **F8** ; la complétude, le journal et la langue actuelle s'affichent aussi dans le gestionnaire.

> **Utilisateurs de 6Mods** : vous pouvez installer le nouveau paquet avec 6Mods lui-même (il copie aussi `worker_assets\worker_bundle.txt`), ou l'installer dans `mods\` avec le gestionnaire/l'installateur. Les deux chargent l'unique copie active dans `mods\`.
>
> **Nettoyage des anciennes copies / VISE** : si un ancien installateur a placé le mod dans `plugins\` et que F8 ne faisait rien, installez-le dans `mods\` avec le gestionnaire/l'installateur. Supprimez l'ancienne copie avec `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` (sauvegarde vérifiée d'abord, puis Corbeille), ou ajoutez `-All` pour nettoyer toutes les copies. Le gestionnaire/l'installateur ne supprime jamais automatiquement les copies inactives. **La méthode d'installation VISE `plugins\` est supprimée et n'est plus une cible automatique.**

### Ligne de commande (utilisateurs avancés / environnements sans interface)

`Install.bat` / `安装.bat` restent l'assistant console en 12 langues ; `install.ps1`, `reinstall.ps1` et `uninstall.ps1` sont les points d'entrée en ligne de commande (la mise à jour/désinstallation simule par défaut ; ajoutez `-Execute` pour agir) :

```powershell
# Simulation seule
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -DryRun

# Installation/mise à jour sans intervention dans le dossier mods actif
.\installer\install.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Yes

# Mise à jour ou réparation (conserve les réglages de config.ini)
.\installer\reinstall.ps1 -RunnerPath "<runner folder>" -GamePath "<game folder>" -Execute

# Désinstaller la copie du chargeur actif
.\installer\uninstall.ps1 -RunnerPath "<runner folder>" -Execute
```

La détection automatique ne choisit plus `plugins\` comme cible ; `-LoaderDirectory mods` sélectionne explicitement `mods\` (ou un autre dossier personnalisé, sans garantie qu'il soit chargé). En cas de succès : `INSTALL_OK|...`, `REINSTALL_OK|...` ou `UNINSTALL_OK|...`.

## En jeu

Appuyez sur **F8** pour afficher/masquer le panneau ; `Tab` / `Shift+Tab` changent de page, `↑` / `↓` sélectionnent une ligne, `←` / `→` modifient une valeur, `Enter` valide ou ouvre les détails, `Esc` revient en arrière ou ferme.

Les quatre onglets sont **Général / Catégories / Placement / Panneau**. L'onglet Catégories configure l'affichage, le libellé de source, la position, la taille de police et les couleurs du locuteur / du texte / du contour pour chacune des six catégories de sous-titres audio ; Placement règle les plages haut / bas / latérales ; Panneau définit la langue de l'interface, le raccourci du menu, la langue d'affichage et la « Langue de traduction ».

- Tant que le panneau est ouvert, il n'intercepte que les touches dont il a besoin (flèches, Enter, Esc, Backspace, Tab et le raccourci actuel) ; WASD et la saisie continuent d'atteindre le jeu.
- **Libellés de source** : les lignes des animateurs radio affichent le nom de la station (ou « Radio » à défaut), les paroles affichent « Paroles », les conversations des passants affichent « Passant » et la radio de police affiche « Opérateur », « Contrôle aérien » ou « Agent » selon le rôle. Les libellés sont localisés dans la langue actuelle des sous-titres et utilisent le format natif `Locuteur : texte`. La page de style de chaque catégorie permet de désactiver indépendamment « Libellé de source » ; l'interrupteur « Afficher cette catégorie » contrôle toujours l'affichage de toute la catégorie.
- **Réglages par défaut du panneau** : la radio s'affiche en haut ; les paroles, les dialogues des PNJ et la radio de police s'affichent en bas (au-dessus des dialogues natifs) ; les six catégories sont affichées avec les libellés de source activés ; `caption_render=overlay`, `menu_language=auto`, `menu_hotkey=F8`, échelle 100 %, couleurs locuteur / texte / contour `#D9A6FF` / `#FFFFFF` / `#000000`. Toute modification s'applique immédiatement et est réécrite dans `config.ini`.
- La ligne « Langue de traduction » bascule à chaud le texte des sous-titres natifs entre les fichiers `data\*.nsr` installés ; le paquet de sous-titres audio suit le dernier choix « Définir comme langue actuelle » du gestionnaire. Pour basculer les deux ensemble, utilisez le gestionnaire.
- **Les mises à jour ne sont pas dans le panneau en jeu** : mettez à jour depuis l'onglet Mod du gestionnaire, ou exécutez `Update.bat` / `更新.bat` du paquet après avoir fermé le jeu ; voir « Mise à jour / réparation / désinstallation ».

## Fonctionnement des langues de sous-titres

- **Sous-titres de dialogue natifs** : `data\<locale>.nsr` est un index de texte en lecture seule ; le plugin accroche `subtitle_add` du jeu et remplace le texte pour la langue active, en conservant l'original en cas d'absence de correspondance. Police, contour, durée et format `Locuteur : texte` restent sous le contrôle du jeu.
- **Sous-titres audio** (radio/podcasts, paroles, passants proches, police) : `worker_assets\gtasub_subs.pack.sqlite` contient les données de cues. Le gestionnaire crée `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite` pour la langue choisie et bascule `worker_assets\gtasub_subs.pack.sqlite` vers ce fichier ; `ko`/`pt-BR` n'ont pas de cues de paroles, celles-ci n'apparaissent donc pas.
- **Installation 6Mods / OpenSix** : 6Mods ignore les `.py` mais copie `worker_assets\worker_bundle.txt` ; le journal du worker indique `caption bridge: worker layout=bundle` et les sous-titres audio démarrent quand même.
- **Libellés de source des sous-titres audio** : des libellés tels que « Paroles », « Passant », « Agent », « Opérateur », « Contrôle aérien » et « Radio » sont localisés dans la langue actuelle des sous-titres (`locale` de `config.ini`) et mis à jour dès le sous-titre suivant après un changement ; les noms de stations restent tels quels dans le jeu. Le libellé de source de chaque catégorie peut être désactivé sur sa page de style.
- Les paquets de langue et les métadonnées sont décrits par `installer\languages.json` ; `tools\install_language.py` gère le téléchargement, la vérification, la construction et l'activation. L'installation manuelle et l'import local suivent le même chemin.

## Mise à jour / réparation / désinstallation

- **Gestionnaire** : « Mettre à jour le mod », « Réparer le mod » et « Désinstaller le mod » dans l'onglet Mod appellent l'installateur, puis actualisent l'état et affichent le journal.
- **Mise à jour en ligne** : `Update.bat` / `更新.bat` dans le paquet (et `<loader>\GtaNativeSub\update.bat` après installation) interrogent la dernière version GitHub, vérifient le SHA-256 et lancent l'assistant du nouveau paquet ; utilisez `-Proxy http://127.0.0.1:7890` si GitHub est bloqué. **Les mises à jour ne sont plus dans le panneau en jeu** (l'onglet « Mises à jour » a été supprimé en 0.5.3) ; le panneau en jeu ne conserve que les réglages des sous-titres et de leur style.
- **Proxy** : définissez `[update] proxy=` dans `config.ini` pour que les mises à jour du gestionnaire, les téléchargements de packs de langue et les installations en ligne l'utilisent ; `Update.bat` accepte `-Proxy` ou utilise les variables d'environnement / le proxy système.
- **Sauvegardes** : les mises à jour/désinstallations créent d'abord une sauvegarde vérifiée fichier par fichier (SHA-256) sous `<loader>\.disabled\GtaNativeSub-...`, puis déplacent les fichiers vers la Corbeille ; les mises à jour conservent `config.ini` et ajoutent les nouvelles valeurs par défaut.
- **Conservation des langues** : les mises à jour/réparations effectuées via le gestionnaire ou `Update.bat` conservent les autres langues de sous-titres installées (`data\*.nsr`), leurs packs audio et le cache de téléchargement, et la langue active reste inchangée ; les données intégrées en chinois simplifié et `packs\gtasub_subs.zh-Hans.pack.sqlite` sont actualisées vers la nouvelle version.
- **Anciennes copies** : l'installateur ne touche que la copie active dans `mods\` ; supprimez une ancienne copie `plugins\` explicitement avec `-LoaderDirectory plugins` ou `-All`.

## Journaux et dépannage

Journal : `<runner>\mods\GtaNativeSub.log` (installation ViceHook / OpenSix / 6Mods ; l'installation VISE n'est plus prise en charge). Journal du worker : `mods\GtaNativeSub\bridge_worker.log`.

- **F8 ne fait rien / pas de panneau** : vérifiez d'abord que `<runner>\mods\GtaNativeSub.log` existe et contient `GtaNativeSub 0.5.3 loader=...`. S'il n'y a aucun journal, le mod n'a pas été chargé : vérifiez `mods\ViceHook.dll` ou le proxy `xinput1_4.dll`, et assurez-vous qu'il n'est pas encore installé uniquement dans l'ancien `plugins\`. Le gestionnaire/l'installateur n'installe plus que dans `mods\`.
- **Le panneau s'affiche mais aucun sous-titre** : cherchez `caption bridge: worker layout=...` et `caption bridge started`. Une installation 6Mods doit afficher `layout=bundle` ; `caption bridge not started: missing ...` signifie que le paquet n'a pas `worker_assets\worker_bundle.txt` ou `runtime\python.exe`.
- **`calls=0`** : la session en cours n'a pas encore appelé `subtitle_add` natif. `calls=0` est normal en voiture, à la radio ou dans un vestiaire ; déclenchez un dialogue de mission / une cinématique puis vérifiez à nouveau. Ne cherchez le profil ou d'autres hooks que si la valeur reste à 0 pendant un dialogue. Mettez temporairement `log_matches=1` pour journaliser chaque `MATCH` / `MISS`.
- **Pas de sous-titres audio** : vérifiez la présence de `mods\GtaSub.asi` et `AudioProbe.*` ; consultez `bridge_worker.log` pour `[worker] init` / `emit` / `ticks=`. `ko` / `pt-BR` n'ont pas de sous-titres de paroles car le paquet amont n'a pas `music` ; ce n'est pas une panne.
- **Échec du téléchargement d'un paquet de langue** : définissez `proxy=http://127.0.0.1:7890` (votre proxy) dans la section `[update]` de `config.ini`, ou utilisez « Installer depuis un pack local... » avec `pack.<locale>.zip`. Le gestionnaire lit aussi le proxy système.
- **Carrés à la place du texte** : la police du jeu n'a pas les glyphes de la langue cible ; utilisez une police/une langue qui les prend en charge.
- Configuration complète, profils, détails de l'installateur et dépannage : [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) et [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).

## Sources des traductions et licence

- Les traductions et les données de cues audio proviennent de **LocalizationPlus** : [`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) et [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus). Cette version utilise la version amont **v1.5.0** (commit `6388ba88d137e9e74c540c3f509a315f77d9c8ef`, 2026-12-29) ; la complétude et les manques du chinois simplifié, du chinois traditionnel, du Русский, du 한국어 et du Português (Brasil) sont listés dans [docs/LANGUAGES.md](docs/LANGUAGES.md).
- Les traductions sont sous licence **CC BY-SA 4.0**, créditées à **LocalizationPlus translation contributors** ; les dialogues, paroles, noms et autres textes sources tiers restent la propriété de leurs ayants droit, dont Rockstar Games / Take-Two Interactive. Voir [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md).
- Le code et la documentation de ce projet sont sous **GNU GPL v3.0-only (GPL-3.0-only)** ([`LICENSE`](LICENSE)) ; les auteurs et licences tiers figurent dans [`NOTICE.txt`](NOTICE.txt), [`CONTRIBUTORS.md`](CONTRIBUTORS.md) et [`docs/REFERENCES.md`](docs/REFERENCES.md).

## Sources, tests et documentation

```powershell
.\build.ps1 -Test                 # compilation + tests unitaires + tests d'intégration (dont la disposition worker bundle)
.\installer\package.ps1           # génère le paquet de publication (après compilation ; génère worker_bundle.txt et SHA256SUMS)
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

Structure : `src/` (plugin C++), `installer/` (installateur et gestionnaire), `tools/` (worker, outils de compilation et de langues), `gamesub/` (analyse des sondes), `profiles/`, `tests/`, `docs/`. Ce mod n'est pas affilié à Rockstar Games ni à Take-Two Interactive, ne distribue pas de fichiers de jeu ni de contournement anti-altération, et ne doit pas être utilisé en multijoueur ou dans un environnement anti-triche.
