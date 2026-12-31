# GtaNativeSub (subtítulos nativos de GTA VI)

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · **Español** · [Português (Brasil)](README.pt-BR.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Polski](README.pl.md)

> Versión actual **v0.5.3** · [Descargar la versión](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [Página en GTA6-Mods](https://gta6-mods.fr/en/gtavi-nativesubtitles/) · [Idiomas de subtítulos y completado](docs/LANGUAGES.md)

Un mod de subtítulos para el port no oficial de GTA VI para PC (Scarlett): **sustituye los subtítulos nativos de los diálogos por el idioma que elijas y añade subtítulos a la radio, las letras de canciones, las conversaciones de peatones y la radio policial, que originalmente no tenían.**

Desde 0.5.3 incluye un **gestor de subtítulos** multilingüe que instala/actualiza/repara/desinstala el mod y permite seleccionar, descargar y cambiar entre cinco idiomas publicados.

## Novedades de 0.5.3

- **Se elimina la instalación por VISE**: el instalador ya no detecta ni escribe en `plugins\` de VISE. Instala en `mods\` (ViceHook / OpenSix / 6Mods / LARP) o en las ubicaciones de ScriptHook VI / cargador proxy. A un runner VODKA que aún conserve `vise_core.dll` y `plugins\` ya no se le ofrece `plugins\`, así que el mod ya no puede acabar en una carpeta que nunca se carga.
- **Corregidos los subtítulos ausentes en instalaciones de 6Mods / OpenSix**: 6Mods solo copia archivos de datos y omite todo `.py`. El paquete incluye ahora `worker_assets\worker_bundle.txt`; el worker de subtítulos de audio recurre a ese bundle, de modo que tanto el panel F8 como los subtítulos de audio funcionan.
- **Subtítulos multilingües**: cinco paquetes de idioma publicados por LocalizationPlus (简体中文, 繁體中文, Русский, 한국어, Português (Brasil)); el completado está más abajo.
- **Nuevo gestor de subtítulos** (`Manager.bat` / `管理.bat`, 12 idiomas de interfaz): detecta el juego y el mod, instala/actualiza/repara/desinstala, selecciona y cambia el idioma de los subtítulos e importa paquetes de idioma locales.
- **Panel del juego reducido a cuatro pestañas** (General / Categorías / Posición / Panel): **se elimina la pestaña «Actualizaciones»**; las actualizaciones se hacen desde el gestor o con `Update.bat`.
- **Etiquetas de origen de los subtítulos de audio**: cada subtítulo de audio muestra ahora una etiqueta de origen localizada en el formato nativo `Hablante: texto` (nombre de emisora / «Letra» / «Transeúnte» / «Agente» / «Operador» / «Control aéreo»); cada categoría puede activar o desactivar su «Etiqueta de origen» en su página de estilo.
- **Ajustes predeterminados del panel**: la radio va arriba; letras, diálogo de NPC y radio policial van abajo, encima del diálogo nativo; las seis categorías se muestran con las etiquetas de origen activadas; modo superpuesto, `F8`, idioma de interfaz siguiendo el idioma de subtítulos, escala 100% y colores lavanda / blanco / negro para hablante / texto / contorno.
- **Todos los README reescritos** en 12 idiomas; los enlaces están arriba.

## Idiomas de subtítulos y completado

Fuente: índice de la versión **v1.5.0** de LocalizationPlus (generado el 2026-12-29, commit `6388ba88`). El conjunto de referencia completo es de **1 266 723** entradas.

| Idioma | Código | Completado total | Radio/pódcast | Música/letras | Diálogo NPC | Radio policial | Notas |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| Chino simplificado | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | Incluido en el paquete |
| Chino tradicional | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | Descargar/importar en el gestor |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | Faltan 503 de NPC y 58 de policía |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | Aún sin letras de canciones |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | Sin letras; faltan 2 de NPC y 38 de radio |

- El completado total es `approved / 1 266 723` según el índice upstream. El `data\*.nsr` real solo guarda entradas con origen y traducción no vacíos, por lo que el número de registros varía ligeramente (chino simplificado: 1 266 671; 52 entradas de música no tienen texto de origen en upstream, así que el NSR las omite, pero el paquete de subtítulos de audio las incluye igualmente).
- Los paquetes upstream `ko` / `pt-BR` aún no incluyen letras, así que la categoría «Música y letras» no tiene subtítulos; el resto de categorías funcionan.
- El registro de idiomas upstream también abre `es`, `es-419`, `ja`, `fr`, `de`, `ar` y `fa`, pero **aún no hay paquetes publicados** (completado 0%). Las contribuciones van al proyecto upstream.
- La pestaña «Idiomas de subtítulos» del gestor lee los mismos datos y muestra el completado, las categorías que faltan y si se incluyen letras. Más detalles en [docs/LANGUAGES.md](docs/LANGUAGES.md).

## Requisitos

1. **Windows 10/11 x64** con el port no oficial de GTA VI para PC instalado y jugable (esta versión apunta a Scarlett: `game\game_scarlett_master.exe`, marca PE `0x6AF783D4`).
2. **Un cargador ASI compatible** (se detecta automáticamente; **la instalación por VISE `plugins\` está eliminada**):
   - **ViceHook 3.x**: `<runner>\mods\ViceHook.dll` (VODKA y runners similares lo cargan y después los `.asi` que tiene al lado; 6Mods también instala aquí);
   - **OpenSix**: proxy `xinput1_4.dll` + `mods\`;
   - **ScriptHook VI**: `mods\GtaNativeSub\`;
   - o un cargador ASI genérico con DLL proxy (requiere `-AllowUnknownLoader` o una DLL proxy ya existente).
3. **Compilación del juego**: el perfil apunta a la marca PE `0x6AF783D4` o al mismo prólogo de 16 bytes de `subtitle_add`; el instalador lo verifica.
4. **Glifos para el idioma de destino**: la fuente del juego debe poder mostrarlo (el chino necesita glifos CJK; el ruso, el coreano y el portugués también necesitan los suyos), o los subtítulos saldrán como cuadros.
5. Cierra el juego y el lanzador antes de instalar; reserva unos 600 MB o más. Cada idioma adicional añade unos 280 MB (`data\<locale>.nsr`) y 235 MB (paquete de audio), además de espacio temporal para la compilación.
6. Los subtítulos de audio necesitan `GtaSub.asi`, el Python portátil y `worker_assets\` incluidos en el paquete; sin ellos solo funciona la sustitución de diálogos nativos.

## Instalación

### Recomendado: el gestor de subtítulos

1. Descarga `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` de [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) y descomprímelo (las sumas de comprobación están en los archivos del release / en `SHA256SUMS.txt` dentro del paquete).
2. Haz doble clic en **`Manager.bat`** o **`管理.bat`** dentro de la carpeta descomprimida para abrir GtaNativeSub Subtitle Manager.
3. Pestaña **Mod**: el gestor localiza la carpeta del juego, el runner y `mods\GtaNativeSub`, y muestra el estado. Pulsa «Instalar mod»; si ya está instalado, el botón pasa a «Actualizar mod» o «Reparar mod», y también está «Desinstalar mod». Cada operación hace primero una copia de seguridad.
4. Pestaña **Idiomas de subtítulos**: elige un idioma y pulsa «Instalar / actualizar idioma». El gestor descarga `pack.<locale>.zip` de LocalizationPlus (unos 130 MB; usa el proxy del sistema o `[update] proxy` de `config.ini`), verifica el SHA-256, genera `data\<locale>.nsr` y el paquete de subtítulos de audio correspondiente, y activa el idioma.
   - Si GitHub va lento o está bloqueado, descarga `pack.<locale>.zip` con un proxy/navegador y usa «Instalar desde paquete local…».
   - Los idiomas instalados se pueden cambiar en cualquier momento con «Establecer como idioma actual» sin volver a descargar.
   - El `.nsr` y el paquete de audio de chino simplificado ya vienen incluidos, así que la primera instalación no necesita conexión.
5. Inicia el juego y pulsa **F8**; el completado, los registros y el idioma actual también se muestran en el gestor.

> **Usuarios de 6Mods**: puedes instalar el paquete nuevo con el propio 6Mods (también copia `worker_assets\worker_bundle.txt`) o instalarlo en `mods\` con el gestor/instalador. Ambos cargan la única copia activa de `mods\`.
>
> **Limpieza de copias antiguas / VISE**: si un instalador anterior puso el mod en `plugins\` y F8 no hacía nada, instálalo en `mods\` con el gestor/instalador. Elimina la copia antigua con `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` (primero copia de seguridad verificada y luego la Papelera) o añade `-All` para limpiar todas las copias. El gestor/instalador nunca borra automáticamente copias inactivas. **El método de instalación por VISE `plugins\` está eliminado y ya no se elige automáticamente.**

### Línea de comandos (avanzado / entornos sin GUI)

`Install.bat` / `安装.bat` siguen siendo el asistente de consola en 12 idiomas; `install.ps1`, `reinstall.ps1` y `uninstall.ps1` son las entradas de línea de comandos (actualizar/desinstalar solo muestran una vista previa por defecto; añade `-Execute` para ejecutar):

```powershell
# Solo vista previa
.\installer\install.ps1 -RunnerPath "<carpeta runner>" -GamePath "<carpeta del juego>" -DryRun

# Instalación/actualización desatendida en la carpeta mods activa
.\installer\install.ps1 -RunnerPath "<carpeta runner>" -GamePath "<carpeta del juego>" -Yes

# Actualizar o reparar (conserva la configuración de config.ini)
.\installer\reinstall.ps1 -RunnerPath "<carpeta runner>" -GamePath "<carpeta del juego>" -Execute

# Desinstalar la copia del cargador activo
.\installer\uninstall.ps1 -RunnerPath "<carpeta runner>" -Execute
```

La detección automática nunca elige `plugins\` como destino; `-LoaderDirectory mods` selecciona explícitamente `mods\` (u otra carpeta personalizada, aunque no se garantiza que se cargue). Al terminar correctamente se imprime `INSTALL_OK|...`, `REINSTALL_OK|...` o `UNINSTALL_OK|...`.

## En el juego

Pulsa **F8** para abrir/cerrar el panel; `Tab` / `Shift+Tab` cambian de página, `↑` / `↓` eligen fila, `←` / `→` cambian un valor, `Enter` confirma o abre detalles y `Esc` vuelve atrás o cierra.

Las cuatro pestañas son **General / Categorías / Posición / Panel**. En «Categorías» se configuran la visibilidad, la etiqueta de origen, la posición, el tamaño de fuente y los colores de hablante/texto/contorno de cada una de las seis categorías de subtítulos de audio; «Posición» ajusta los rangos superior/inferior/lateral; «Panel» fija el idioma de la interfaz, la tecla de menú, el idioma de visualización y el «Idioma de traducción».

- Mientras el panel está abierto solo captura las teclas que necesita (flechas, Enter, Esc, Backspace, Tab y la tecla actual); WASD y la escritura siguen llegando al juego.
- **Etiquetas de origen**: las líneas del locutor de radio muestran el nombre de la emisora (si se desconoce, «Radio»), las letras muestran «Letra», la charla de peatones muestra «Transeúnte» y la radio policial muestra «Operador», «Control aéreo» o «Agente» según el rol. Las etiquetas se localizan al idioma actual de los subtítulos y usan el formato nativo `Hablante: texto`. La página de estilo de cada categoría permite desactivar su «Etiqueta de origen» por separado; el interruptor «Mostrar esta categoría» sigue controlando si aparece toda la categoría.
- **Ajustes predeterminados del panel**: radio arriba; letras, diálogo de NPC y radio policial abajo (encima del diálogo nativo); las seis categorías mostradas con etiquetas de origen activadas; `caption_render=overlay`, `menu_language=auto`, `menu_hotkey=F8`, escala 100%, hablante / texto / contorno `#D9A6FF` / `#FFFFFF` / `#000000`. Cada cambio se aplica al instante y se guarda en `config.ini`.
- La fila «Idioma de traducción» cambia en caliente el texto de los subtítulos nativos entre los `data\*.nsr` instalados; el paquete de subtítulos de audio sigue la última opción «Establecer como idioma actual» del gestor. Para cambiar ambos a la vez, usa el gestor.
- **Las actualizaciones no están en el panel del juego**: actualiza desde la pestaña Mod del gestor o ejecuta `Update.bat` / `更新.bat` del paquete tras cerrar el juego; consulta «Actualizar / reparar / desinstalar».

## Cómo funcionan los idiomas de subtítulos

- **Subtítulos nativos de diálogo**: `data\<locale>.nsr` es un índice de texto de solo lectura; el plugin intercepta `subtitle_add` y sustituye el texto por el idioma activo, dejando el original si no hay coincidencia. La fuente, el contorno, la duración y el formato `Hablante: texto` siguen bajo control del juego.
- **Subtítulos de audio** (radio/pódcast, letras, peatones cercanos, radio policial): `worker_assets\gtasub_subs.pack.sqlite` contiene los datos de cue. El gestor genera `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite` para el idioma elegido y cambia `worker_assets\gtasub_subs.pack.sqlite` a ese archivo; `ko`/`pt-BR` no tienen cues de letras, así que las letras no aparecen.
- **Instalación de 6Mods / OpenSix**: 6Mods omite `.py` pero copia `worker_assets\worker_bundle.txt`; el registro del worker dice `caption bridge: worker layout=bundle` y los subtítulos de audio arrancan igualmente.
- **Etiquetas de origen de los subtítulos de audio**: etiquetas como «Letra», «Transeúnte», «Agente», «Operador», «Control aéreo» y «Radio» se localizan al idioma actual de los subtítulos (`locale` de `config.ini`) y se actualizan con el siguiente subtítulo tras el cambio; los nombres de las emisoras se mantienen tal como están en el juego. La etiqueta de origen de cada categoría se puede desactivar en su página de estilo.
- Los paquetes de idioma y los metadatos se describen en `installer\languages.json`; `tools\install_language.py` se encarga de descargar, verificar, compilar y activar. La instalación manual y la importación local usan el mismo camino.

## Actualizar / reparar / desinstalar

- **Gestor**: los botones «Actualizar mod», «Reparar mod» y «Desinstalar mod» de la pestaña Mod llaman al instalador, refrescan el estado y muestran el registro.
- **Actualización en línea**: `Update.bat` / `更新.bat` del paquete (y `<loader>\GtaNativeSub\update.bat` tras instalar) consultan la última versión de GitHub, verifican SHA-256 e inician el asistente del paquete nuevo; si GitHub está bloqueado, usa `-Proxy http://127.0.0.1:7890`. **Las actualizaciones ya no están en el panel del juego** (la pestaña «Actualizaciones» se eliminó en 0.5.3); el panel del juego solo conserva los ajustes de subtítulos y su estilo.
- **Proxy**: define `[update] proxy=` en `config.ini` y las actualizaciones del gestor, las descargas de paquetes de idioma y la instalación en línea lo usarán; `Update.bat` acepta `-Proxy` o usa las variables de entorno / el proxy del sistema.
- **Copias de seguridad**: antes de actualizar/desinstalar se crea una copia verificada con SHA-256 por archivo en `<loader>\.disabled\GtaNativeSub-...` y luego se mueven los archivos a la Papelera; al actualizar se conserva `config.ini` y se añaden los valores predeterminados nuevos.
- **Conservación de idiomas**: al actualizar/reparar mediante el gestor o `Update.bat` se conservan los demás idiomas de subtítulos instalados (`data\*.nsr`), sus paquetes de audio y la caché de descargas, y el idioma actual sigue activo; los datos integrados de chino simplificado y `packs\gtasub_subs.zh-Hans.pack.sqlite` se actualizan a la nueva versión.
- **Copias antiguas**: el instalador solo toca la copia activa de `mods\`; para eliminar una copia heredada de `plugins\` usa explícitamente `-LoaderDirectory plugins` o `-All`.

## Registros y solución de problemas

Registro: `<runner>\mods\GtaNativeSub.log` (instalación de ViceHook / OpenSix / 6Mods; la instalación por VISE ya no está soportada). Registro del worker: `mods\GtaNativeSub\bridge_worker.log`.

- **F8 no hace nada / no aparece el panel**: comprueba primero que existe `<runner>\mods\GtaNativeSub.log` y contiene `GtaNativeSub 0.5.3 loader=...`. Si no hay registro, el mod no se cargó: comprueba `mods\ViceHook.dll` o el proxy `xinput1_4.dll` y asegúrate de que no sigue instalado solo en el antiguo `plugins\`. El gestor/instalador ahora instala solo en `mods\`.
- **Aparece el panel pero no hay subtítulos**: busca `caption bridge: worker layout=...` y `caption bridge started`. En una instalación de 6Mods debe aparecer `layout=bundle`; `caption bridge not started: missing ...` indica que falta `worker_assets\worker_bundle.txt` o `runtime\python.exe` en el paquete.
- **`calls=0`**: la sesión actual aún no ha llamado al `subtitle_add` nativo. `calls=0` es normal conduciendo, escuchando la radio o en el vestidor; activa un diálogo de historia / una cinemática y vuelve a mirar. Solo si sigue en 0 durante el diálogo hay que investigar el perfil u otros hooks. Pon `log_matches=1` temporalmente para registrar cada `MATCH` / `MISS`.
- **No hay subtítulos de audio**: confirma que existen `mods\GtaSub.asi` y `AudioProbe.*`; revisa `bridge_worker.log` para `[worker] init` / `emit` / `ticks=`. `ko` / `pt-BR` no tienen subtítulos de letras porque el paquete upstream no incluye `music`; no es una avería.
- **Falla la descarga del paquete de idioma**: pon `proxy=http://127.0.0.1:7890` (tu proxy) en la sección `[update]` de `config.ini`, o usa «Instalar desde paquete local…» con `pack.<locale>.zip`. El gestor también lee el proxy del sistema.
- **Cuadros en vez de texto**: a la fuente del juego le faltan glifos del idioma de destino; usa una fuente/idioma que los admita.
- Configuración completa, perfiles, detalles del instalador y solución de problemas: [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) y [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).

## Fuentes de traducción y licencia

- Las traducciones y los datos de audio proceden de **LocalizationPlus**: [`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) y [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus). Esta versión usa el upstream **v1.5.0** (commit `6388ba88d137e9e74c540c3f509a315f77d9c8ef`, 2026-12-29); el completado y las carencias de Simplified Chinese, Traditional Chinese, Русский, 한국어 y Português (Brasil) están en [docs/LANGUAGES.md](docs/LANGUAGES.md).
- Las traducciones se licencian bajo **CC BY-SA 4.0**, con crédito a **LocalizationPlus translation contributors**; los diálogos, letras, nombres y demás texto original de terceros siguen perteneciendo a sus respectivos titulares, incluidos Rockstar Games / Take-Two Interactive. Consulta [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md).
- El código y la documentación de este proyecto son **GNU GPL v3.0-only** ([`LICENSE`](LICENSE)); los autores y licencias de terceros están en [`NOTICE.txt`](NOTICE.txt), [`CONTRIBUTORS.md`](CONTRIBUTORS.md) y [`docs/REFERENCES.md`](docs/REFERENCES.md).

## Código fuente, pruebas y documentación

```powershell
.\build.ps1 -Test                 # compilación + pruebas unitarias + de integración (incluye worker bundle)
.\installer\package.ps1           # empaquetar la versión (tras compilar; genera worker_bundle.txt y SHA256SUMS)
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

Estructura: `src/` (plugin C++), `installer/` (instalador y gestor), `tools/` (worker, compilación y herramientas de idioma), `gamesub/` (análisis de sondas), `profiles/`, `tests/`, `docs/`. Este mod no está afiliado a Rockstar Games ni a Take-Two Interactive, no distribuye archivos del juego ni evasiones antimanipulación y no debe usarse en multijugador ni en entornos con anticheat.
