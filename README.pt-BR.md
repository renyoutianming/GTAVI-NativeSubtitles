# GtaNativeSub (legendas nativas de GTA VI)

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Español](README.es.md) · **Português (Brasil)** · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Polski](README.pl.md)

> Versão atual **v0.5.3** · [Baixar a versão](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [Página no GTA6-Mods](https://gta6-mods.fr/en/gtavi-nativesubtitles/) · [Idiomas das legendas e conclusão](docs/LANGUAGES.md)

Um mod de legendas para a versão não oficial de GTA VI para PC (Scarlett): **substitui as legendas nativas dos diálogos pelo idioma escolhido e adiciona legendas para rádio, letras de músicas, conversas de pedestres e rádio policial, que originalmente não tinham.**

A partir da 0.5.3 inclui um **Gerenciador de Legendas** multilíngue que instala/atualiza/repara/desinstala o mod e permite selecionar, baixar e alternar entre cinco idiomas publicados.

## Novidades da 0.5.3

- **Instalação via VISE removida**: o instalador não detecta nem grava mais em `plugins\` do VISE. Ele instala em `mods\` (ViceHook / OpenSix / 6Mods / LARP) ou nos locais do ScriptHook VI / carregador proxy. Um runner VODKA que ainda tenha `vise_core.dll` e `plugins\` não recebe mais `plugins\` como opção, então o mod não é mais instalado em uma pasta que nunca é carregada.
- **Corrigidas as legendas ausentes em instalações do 6Mods / OpenSix**: o 6Mods copia apenas arquivos de dados e ignora todo `.py`. O pacote agora inclui `worker_assets\worker_bundle.txt`; o worker de legendas de áudio recorre a esse bundle, então tanto o painel F8 quanto as legendas de áudio funcionam.
- **Legendas multilíngues**: cinco pacotes de idioma publicados da LocalizationPlus (简体中文, 繁體中文, Русский, 한국어, Português (Brasil)); a conclusão está abaixo.
- **Novo Gerenciador de Legendas** (`Manager.bat` / `管理.bat`, 12 idiomas de interface): detecta o jogo e o mod, instala/atualiza/repara/desinstala, seleciona e alterna o idioma das legendas e importa pacotes locais.
- **Painel do jogo reduzido a quatro abas** (Geral / Categorias / Posição / Painel): **a aba "Atualizações" foi removida**; as atualizações agora são feitas pelo gerenciador ou pelo `Update.bat`.
- **Rótulos da fonte das legendas de áudio**: cada legenda de áudio mostra agora um rótulo da fonte localizado no formato `Falante: texto` (nome da emissora / "Letra" / "Transeunte" / "Policial" / "Despachante" / "Controle aéreo"); cada categoria pode ativar ou desativar o "Rótulo da fonte" na sua página de estilo.
- **Ajustes padrão do painel**: rádio no topo; letras, diálogo de NPC e rádio policial embaixo, acima do diálogo nativo; as seis categorias visíveis com os rótulos da fonte ativados; modo sobreposto, `F8`, idioma da interface seguindo o idioma das legendas, escala 100% e falante/texto/contorno em lilás/branco/preto.
- **Todos os READMEs reescritos** em 12 idiomas; os links estão no topo.

## Idiomas das legendas e conclusão

Fonte: índice da versão **v1.5.0** da LocalizationPlus (gerado em 2026-12-29, commit `6388ba88`). O conjunto de referência completo tem **1.266.723** falas.

| Idioma | Código | Conclusão geral | Rádio/podcasts | Música/letras | Diálogo de NPC | Rádio policial | Observações |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| Chinês simplificado | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | Incluído no pacote, pronto para usar |
| Chinês tradicional | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | Baixar/importar no gerenciador |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | Faltam 503 de NPC e 58 de polícia |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | Ainda sem letras de músicas |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | Sem letras; faltam 2 de NPC e 38 de rádio |

- A conclusão geral é `approved / 1.266.723` segundo o índice upstream. O `data\*.nsr` real só grava falas com origem e tradução não vazias, então o número de registros varia um pouco (chinês simplificado: 1.266.671; 52 cues de música não têm texto de origem no upstream, então o NSR os ignora, mas o pacote de legendas de áudio ainda os inclui).
- Os pacotes upstream `ko` / `pt-BR` ainda não incluem letras, então a categoria "Música e letras" fica sem legendas; as demais funcionam.
- O registro de idiomas upstream também abre `es`, `es-419`, `ja`, `fr`, `de`, `ar` e `fa`, mas **ainda não há pacotes publicados** (conclusão 0%). As contribuições vão para o projeto upstream.
- A aba "Idiomas das legendas" do gerenciador lê os mesmos dados e mostra a conclusão, as categorias faltantes e se há letras. Detalhes em [docs/LANGUAGES.md](docs/LANGUAGES.md).

## Requisitos

1. **Windows 10/11 x64** com a versão não oficial de GTA VI para PC instalada e jogável (esta versão visa Scarlett: `game\game_scarlett_master.exe`, timestamp PE `0x6AF783D4`).
2. **Um carregador ASI compatível** (detectado automaticamente; **a instalação via VISE `plugins\` foi removida**):
   - **ViceHook 3.x**: `<runner>\mods\ViceHook.dll` (VODKA e runners semelhantes o carregam e depois os `.asi` ao lado; o 6Mods também instala aqui);
   - **OpenSix**: proxy `xinput1_4.dll` + `mods\`;
   - **ScriptHook VI**: `mods\GtaNativeSub\`;
   - ou um carregador ASI genérico com DLL proxy (requer `-AllowUnknownLoader` ou uma DLL proxy existente).
3. **Build do jogo**: o perfil aponta para o timestamp PE `0x6AF783D4` ou para o mesmo prólogo de 16 bytes de `subtitle_add`; o instalador verifica.
4. **Glifos para o idioma de destino**: a fonte do jogo precisa renderizar o idioma (chinês exige glifos CJK; russo, coreano e português também precisam dos seus), senão as legendas aparecem como quadrados.
5. Feche o jogo e o launcher antes de instalar; reserve cerca de 600 MB ou mais. Cada idioma adicional acrescenta cerca de 280 MB (`data\<locale>.nsr`) e 235 MB (pacote de áudio), além de espaço temporário para a compilação.
6. As legendas de áudio dependem de `GtaSub.asi`, do Python portátil e de `worker_assets\` incluídos no pacote; sem eles, só a substituição nativa de diálogos funciona.

## Instalação

### Recomendado: o Gerenciador de Legendas

1. Baixe `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip` em [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) e extraia (as somas de verificação estão nos arquivos da versão / em `SHA256SUMS.txt` dentro do pacote).
2. Dê dois cliques em **`Manager.bat`** ou **`管理.bat`** na pasta extraída para abrir o GtaNativeSub Subtitle Manager.
3. Aba **Mod**: o gerenciador localiza a pasta do jogo, o runner e `mods\GtaNativeSub`, e mostra o estado. Clique em "Instalar mod"; quando instalado, o botão vira "Atualizar mod" ou "Reparar mod", e também há "Desinstalar mod". Toda operação faz backup e verificação antes.
4. Aba **Idiomas das legendas**: escolha um idioma e clique em "Instalar / atualizar idioma". O gerenciador baixa `pack.<locale>.zip` da LocalizationPlus (cerca de 130 MB; usa o proxy do sistema ou `[update] proxy` do `config.ini`), verifica o SHA-256, gera `data\<locale>.nsr` e o pacote de legendas de áudio correspondente, e ativa o idioma.
   - Se o GitHub estiver lento ou bloqueado, baixe `pack.<locale>.zip` com proxy/navegador e use "Instalar de pacote local…".
   - Idiomas instalados podem ser alternados a qualquer momento com "Definir como idioma atual", sem baixar de novo.
   - O `.nsr` e o pacote de áudio do chinês simplificado já vêm incluídos; a primeira instalação não precisa de internet.
5. Inicie o jogo e pressione **F8** para abrir o painel; a conclusão, os logs e o idioma atual também aparecem no gerenciador.

> **Usuários do 6Mods**: você pode instalar o pacote novo pelo próprio 6Mods (ele também copia `worker_assets\worker_bundle.txt`) ou instalar em `mods\` com o gerenciador/instalador. Ambos carregam a única cópia ativa em `mods\`.
>
> **Limpeza de cópias antigas / VISE**: se um instalador antigo colocou o mod em `plugins\` e o F8 não fazia nada, instale em `mods\` pelo gerenciador/instalador. Remova a cópia antiga com `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute` (primeiro backup verificado, depois Lixeira) ou acrescente `-All` para limpar todas as cópias. O gerenciador/instalador nunca apaga cópias inativas automaticamente. **O método de instalação via VISE `plugins\` foi removido e não é mais escolhido automaticamente.**

### Linha de comando (avançado / ambientes sem GUI)

`安装.bat` / `Install.bat` continuam sendo o assistente de console em 12 idiomas; `install.ps1`, `reinstall.ps1` e `uninstall.ps1` são as entradas de linha de comando (atualizar/desinstalar apenas simulam por padrão; acrescente `-Execute` para agir):

```powershell
# Apenas simulação, sem gravar arquivos
.\installer\install.ps1 -RunnerPath "<pasta do runner>" -GamePath "<pasta do jogo>" -DryRun

# Instalação/atualização sem interação na pasta mods ativa
.\installer\install.ps1 -RunnerPath "<pasta do runner>" -GamePath "<pasta do jogo>" -Yes

# Atualizar ou reparar (mantém as configurações do config.ini)
.\installer\reinstall.ps1 -RunnerPath "<pasta do runner>" -GamePath "<pasta do jogo>" -Execute

# Desinstalar a cópia do carregador ativo
.\installer\uninstall.ps1 -RunnerPath "<pasta do runner>" -Execute
```

A detecção automática nunca escolhe `plugins\` como destino; `-LoaderDirectory mods` seleciona explicitamente `mods\` (ou outra pasta personalizada, mas não há garantia de que seja carregada). Em caso de sucesso, imprime `INSTALL_OK|...`, `REINSTALL_OK|...` ou `UNINSTALL_OK|...`.

## No jogo

Pressione **F8** para abrir/fechar o painel; `Tab` / `Shift+Tab` trocam de página, `↑` / `↓` selecionam a linha, `←` / `→` alteram um valor, `Enter` confirma ou abre detalhes e `Esc` volta ou fecha.

As quatro abas são **Geral / Categorias / Posição / Painel**. Em "Categorias" você configura exibição, rótulo da fonte, posição, tamanho da fonte e cores de falante/texto/contorno para cada uma das seis categorias de legendas de áudio; "Posição" ajusta os intervalos superior/inferior/lateral; "Painel" define o idioma da interface, o atalho do menu, o idioma de exibição e o "Idioma da tradução".

- Enquanto o painel está aberto, ele só captura as teclas de que precisa (setas, Enter, Esc, Backspace, Tab e o atalho atual); WASD e digitação continuam chegando ao jogo.
- **Rótulos da fonte**: o locutor de rádio mostra o nome da emissora (ou "Rádio" quando desconhecido), as letras mostram "Letra", a conversa de pedestres mostra "Transeunte" e a rádio policial mostra "Despachante", "Controle aéreo" ou "Policial" conforme o papel. Os rótulos são localizados no idioma atual das legendas e, como o diálogo nativo, aparecem no formato `Falante: texto`. Na página de estilo de cada categoria é possível desativar o "Rótulo da fonte" separadamente; o interruptor "Mostrar esta categoria" continua controlando a categoria inteira.
- **Ajustes padrão do painel**: rádio no topo; letras, diálogo de NPC e rádio policial embaixo (acima do diálogo nativo); as seis categorias visíveis com os rótulos da fonte ativados; `caption_render=overlay`, `menu_language=auto`, `menu_hotkey=F8`, escala 100% e falante/texto/contorno `#D9A6FF` / `#FFFFFF` / `#000000`. Todas as alterações entram em vigor imediatamente e são gravadas no `config.ini`.
- A linha "Idioma da tradução" troca a quente o texto das legendas nativas entre os `data\*.nsr` instalados; o pacote de legendas de áudio segue a última escolha "Definir como idioma atual" do gerenciador. Para trocar os dois juntos, use o gerenciador.
- **As atualizações não ficam no painel do jogo**: atualize na aba "Mod" do gerenciador ou execute o `Update.bat` / `更新.bat` do pacote com o jogo fechado; veja "Atualizar / reparar / desinstalar".

## Como funcionam os idiomas das legendas

- **Legendas nativas de diálogo**: `data\<locale>.nsr` é um índice de texto somente leitura; o plugin intercepta `subtitle_add` e substitui o texto pelo idioma ativo, mantendo o original quando não há correspondência. Fonte, contorno, duração e o formato `Falante: texto` continuam sob controle do jogo.
- **Legendas de áudio** (rádio/podcasts, letras, pedestres próximos, rádio policial): `worker_assets\gtasub_subs.pack.sqlite` guarda os dados de cue. O gerenciador gera `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite` para o idioma escolhido e troca `worker_assets\gtasub_subs.pack.sqlite` para ele; `ko`/`pt-BR` não têm cues de letras, então as letras não aparecem.
- **Layout do 6Mods / OpenSix**: o 6Mods ignora `.py`, mas copia `worker_assets\worker_bundle.txt`; o log do worker diz `caption bridge: worker layout=bundle` e as legendas de áudio iniciam normalmente.
- **Rótulos da fonte das legendas de áudio**: rótulos como "Letra / Transeunte / Policial / Despachante / Controle aéreo / Rádio" são localizados conforme o idioma atual das legendas (`locale` no `config.ini`) e passam a valer na próxima legenda após a troca; os nomes das emissoras continuam no original do jogo. O rótulo da fonte de cada categoria pode ser desativado na página de estilo.
- Pacotes de idioma e metadados são descritos em `installer\languages.json`; `tools\install_language.py` cuida do download, verificação, compilação e ativação. Instalação manual e importação local usam o mesmo caminho.

## Atualizar / reparar / desinstalar

- **Gerenciador**: os botões "Atualizar mod", "Reparar mod" e "Desinstalar mod" na aba Mod chamam o instalador, atualizam o estado e mostram o log.
- **Atualização online**: `Update.bat` / `更新.bat` no pacote (e `<loader>\GtaNativeSub\update.bat` após instalar) consultam a versão mais recente no GitHub, verificam o SHA-256 e iniciam o assistente do pacote novo; se a conexão direta falhar, use `-Proxy http://127.0.0.1:7890`. **As atualizações não ficam no painel do jogo** (a aba "Atualizações" foi removida na 0.5.3); no jogo ficam apenas os ajustes de legendas e de estilo.
- **Proxy**: ao preencher `[update] proxy=` no `config.ini`, as atualizações do gerenciador, o download de pacotes de idioma e a instalação online passam a usá-lo; o `Update.bat` usa `-Proxy` ou as variáveis de ambiente / o proxy do sistema.
- **Backups**: antes de atualizar/desinstalar é criado um backup verificado por SHA-256 de cada arquivo em `<loader>\.disabled\GtaNativeSub-...`, e os arquivos vão para a Lixeira; na atualização o `config.ini` é preservado e recebe os novos padrões.
- **Preservação de idiomas**: ao atualizar/reparar pelo gerenciador ou pelo `Update.bat`, os demais idiomas de legendas instalados (`data\*.nsr`), seus pacotes de áudio e o cache de downloads são preservados, e o idioma atual continua ativo; os dados integrados de chinês simplificado e `packs\gtasub_subs.zh-Hans.pack.sqlite` são atualizados para a nova versão.
- **Cópias antigas**: o instalador só mexe na cópia ativa em `mods\`; para remover uma cópia legada em `plugins\`, use explicitamente `-LoaderDirectory plugins` ou `-All`.

## Logs e solução de problemas

Log: `<runner>\mods\GtaNativeSub.log` (layout ViceHook / OpenSix / 6Mods; instalação via VISE não é mais suportada). Log do worker: `mods\GtaNativeSub\bridge_worker.log`.

- **F8 não faz nada / painel não aparece**: verifique primeiro se `<runner>\mods\GtaNativeSub.log` existe e contém `GtaNativeSub 0.5.3 loader=...`. Sem log, o mod não foi carregado: confira `mods\ViceHook.dll` ou o proxy `xinput1_4.dll`, e garanta que ele não está só no antigo `plugins\`. O gerenciador/instalador agora instala apenas em `mods\`.
- **Painel aparece, mas sem legendas**: procure `caption bridge: worker layout=...` e `caption bridge started`. No layout do 6Mods deve aparecer `layout=bundle`; `caption bridge not started: missing ...` indica falta de `worker_assets\worker_bundle.txt` ou `runtime\python.exe` no pacote.
- **`calls=0`**: a sessão atual ainda não chamou o `subtitle_add` nativo. `calls=0` é normal dirigindo, ouvindo rádio ou no vestiário; acione um diálogo da história / cutscene e verifique de novo. Só se continuar 0 durante um diálogo é que vale investigar o perfil ou outros hooks. Defina `log_matches=1` temporariamente para registrar cada `MATCH` / `MISS`.
- **Sem legendas de áudio**: confirme que existem `mods\GtaSub.asi` e `AudioProbe.*`; veja no `bridge_worker.log` as linhas `[worker] init` / `emit` / `ticks=`. `ko` / `pt-BR` não têm legendas de letras porque o pacote upstream não inclui `music`; isso não é falha.
- **Falha ao baixar o pacote de idioma**: defina `proxy=http://127.0.0.1:7890` (seu proxy) na seção `[update]` do `config.ini`, ou use "Instalar de pacote local…" com `pack.<locale>.zip`. O gerenciador também lê o proxy do sistema.
- **Quadrados em vez de texto**: a fonte do jogo não tem glifos do idioma de destino; use uma fonte/idioma que os suporte.
- Configuração completa, perfis, detalhes do instalador e solução de problemas: [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md) e [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md).

## Fontes da tradução e licença

- As traduções e os dados de áudio vêm da **LocalizationPlus**: [`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations) e [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus). Esta compilação usa o upstream **v1.5.0** (commit `6388ba88d137e9e74c540c3f509a315f77d9c8ef`, 2026-12-29); a conclusão e as lacunas de Simplified Chinese, Traditional Chinese, Русский, 한국어 e Português (Brasil) estão em [docs/LANGUAGES.md](docs/LANGUAGES.md).
- As traduções são licenciadas sob **CC BY-SA 4.0**, com crédito a **LocalizationPlus translation contributors**; diálogos, letras, nomes e outros textos originais de terceiros continuam com seus respectivos detentores, incluindo Rockstar Games / Take-Two Interactive. Veja [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md).
- O código e a documentação deste projeto são **GNU GPL v3.0-only** ([`LICENSE`](LICENSE)); autores e licenças de terceiros estão em [`NOTICE.txt`](NOTICE.txt), [`CONTRIBUTORS.md`](CONTRIBUTORS.md) e [`docs/REFERENCES.md`](docs/REFERENCES.md).

## Código-fonte, testes e documentação

```powershell
.\build.ps1 -Test                 # compilação + testes unitários + de integração (inclui worker bundle)
.\installer\package.ps1           # montar a versão (após compilar; gera worker_bundle.txt e SHA256SUMS)
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

Estrutura: `src/` (plugin C++), `installer/` (instalador e gerenciador), `tools/` (worker, compilação e ferramentas de idioma), `gamesub/` (análise de sondas), `profiles/`, `tests/`, `docs/`. Este mod não é afiliado à Rockstar Games nem à Take-Two Interactive, não distribui arquivos do jogo nem contornos anti-tamper e não deve ser usado em multiplayer ou ambientes com anticheat.
