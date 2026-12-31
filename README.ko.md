# GtaNativeSub (GTA VI 네이티브 자막)

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · **한국어** · [Русский](README.ru.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Polski](README.pl.md)

> 현재 버전 **v0.5.3** · [릴리스 다운로드](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods 소개 페이지](https://gta6-mods.fr/zh/gtavi-nativesubtitles/) · [자막 언어 및 완성도](docs/LANGUAGES.md)

GTA VI PC 비공식 포트(Scarlett)용 자막 Mod입니다. **게임의 네이티브 대사 자막을 선택한 언어로 바꾸고, 원래 자막이 없던 라디오, 노래 가사, 행인 잡담, 경찰 무전에 자막을 추가합니다.**

0.5.3부터 다국어 **자막 관리자**가 포함되어 Mod 설치·업데이트·복구·제거와 5개 공개 자막 언어의 선택·다운로드·전환을 할 수 있습니다.

## 0.5.3 변경 사항

- **VISE 설치 방식 제거**: 설치 프로그램은 더 이상 VISE의 `plugins\`를 감지하거나 쓰지 않고, `mods\`(ViceHook / OpenSix / 6Mods / LARP)와 ScriptHook VI / 프록시 로더 위치에만 설치합니다. VODKA 같은 러너에 `vise_core.dll`와 `plugins\`가 남아 있어도 로드되지 않는 폴더에 Mod를 설치하지 않습니다.
- **6Mods / OpenSix 설치 후 자막이 나오지 않던 문제 수정**: 6Mods는 데이터 파일만 복사하고 모든 `.py`를 건너뜁니다. 릴리스에 `worker_assets\worker_bundle.txt`를 추가해 오디오 자막 worker가 이 번들로 자동 대체되므로 F8 패널과 오디오 자막이 모두 정상 동작합니다.
- **다국어 자막**: 공개된 LocalizationPlus 언어 팩 5종(중국어 간체, 중국어 번체, Русский, 한국어, Português (Brasil))을 지원합니다. 완성도는 아래 표와 같습니다.
- **자막 관리자 추가** (`Manager.bat` / `管理.bat`, UI 12개 언어): 게임과 Mod 감지, 설치/업데이트/복구/제거, 자막 언어 선택과 전환, 로컬 언어 팩 가져오기.
- **게임 내 패널을 4개 탭으로 간소화** (일반 / 카테고리 / 배치 / 패널): **"업데이트" 탭 제거**, 업데이트는 관리자 또는 `Update.bat`에서 수행합니다.
- **오디오 자막 출처 표시**: 모든 오디오 자막에 출처별 현지화 라벨(방송국 이름 / 가사 / 행인 / 경찰관 / 상황실 / 항공 관제)을 `화자: 본문` 형식으로 표시합니다. 각 분류의 스타일 페이지에서 "출처 표시"를 개별적으로 켜고 끌 수 있습니다.
- **기본 패널 설정**: 라디오는 기본적으로 상단, 가사·NPC 대화·경찰 무전은 기본적으로 하단 네이티브 대사 위에 표시됩니다. 6개 분류 모두 표시, "출처 표시" 켜짐, 오버레이 모드, `F8`, UI 언어는 자막 언어를 따름, 글자 크기 100%, 화자/본문/외곽선은 보라/흰색/검은색.
- **모든 언어 README 재작성**: 12개 언어를 제공하며 페이지 상단 링크에서 선택할 수 있습니다.

## 자막 언어 및 완성도

출처: LocalizationPlus 업스트림 **v1.5.0** 릴리스 인덱스(2026-12-29 생성, 커밋 `6388ba88`). 전체 참조 세트는 **1,266,723**개 자막입니다.

| 언어 | 코드 | 전체 완성도 | 라디오/팟캐스트 | 음악/가사 | NPC 대화 | 경찰 무전 | 비고 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| 중국어 간체 | `zh-Hans` | **100%** | 100% | 100% | 100% | 100% | 패키지에 포함, 바로 사용 가능 |
| 중국어 번체 | `zh-Hant` | **100%** | 100% | 100% | 100% | 100% | 관리자에서 다운로드/가져오기 |
| Русский | `ru` | **99.96%** | 100% | 100% | 99.39% | 99.99% | NPC 503개, 경찰 무전 58개 누락 |
| 한국어 | `ko` | **97.14%** | 100% | 0% | 100% | 100% | 가사 자막 아직 없음 |
| Português (Brasil) | `pt-BR` | **97.14%** | 99.89% | 0% | 100% | 100% | 가사 자막 아직 없음; NPC 2개, 라디오 38개 누락 |

- 전체 완성도는 업스트림 인덱스의 `approved / 1,266,723` 기준입니다. 실제 `data\*.nsr`에는 원문과 번역이 모두 비어 있지 않은 cue만 기록되므로 레코드 수는 조금 다릅니다(중국어 간체는 1,266,671개; 음악 cue 52개는 업스트림에 원문이 없지만 오디오 자막 팩에는 그대로 수록됩니다).
- `ko` / `pt-BR` 업스트림 언어 팩에는 아직 가사가 없어 "음악 및 가사" 분류에 자막이 없습니다. 나머지 분류는 사용할 수 있습니다.
- 업스트림 언어 레지스트리에는 `es`, `es-419`, `ja`, `fr`, `de`, `ar`, `fa`도 열려 있지만 아직 **공개된 팩이 없습니다**(완성도 0%). 업스트림 커뮤니티에 기여하면 됩니다.
- 관리자의 "자막 언어" 탭은 같은 데이터를 읽어 각 언어의 완성도, 누락 분류, 가사 포함 여부를 표시합니다. 자세한 내용은 [docs/LANGUAGES.md](docs/LANGUAGES.md)를 참고하세요.

## 필수 환경

1. **Windows 10/11 x64**에 정상 실행되는 GTA VI PC 비공식 포트가 설치되어 있어야 합니다(이 버전은 Scarlett 대상: `game\game_scarlett_master.exe`, PE 타임스탬프 `0x6AF783D4`).
2. **지원되는 ASI 로더**(설치 프로그램이 자동 감지, **VISE `plugins\` 설치 방식은 제거됨**):
   - **ViceHook 3.x**: `<runner>\mods\ViceHook.dll` (VODKA 등 러너가 자동으로 로드한 뒤 같은 폴더의 `.asi`를 로드합니다. 6Mods도 여기에 설치합니다);
   - **OpenSix**: `xinput1_4.dll` 프록시 + `mods\`;
   - **ScriptHook VI**: `mods\GtaNativeSub\`;
   - 또는 프록시 DLL을 쓰는 일반 ASI 로더(`-AllowUnknownLoader` 필요, 또는 기존 프록시 DLL 존재).
3. **게임 빌드**: 이 버전의 profile은 PE 타임스탬프 `0x6AF783D4` 또는 동일한 `subtitle_add` 16바이트 프롤로그와 일치해야 합니다. 설치 프로그램이 검증합니다.
4. **대상 언어 글리프**: 게임 글꼴이 대상 언어를 표시할 수 있어야 합니다(중국어는 CJK 글리프, 러시아어/한국어/포르투갈어도 각각의 글리프 필요). 없으면 네모(□)로 표시됩니다.
5. 설치 전 **게임과 런처를 종료**하고 디스크에 약 600 MB 이상의 여유 공간을 확보하세요. 자막 언어를 하나 더 설치할 때마다 약 280 MB(`data\<locale>.nsr`)와 235 MB(오디오 자막 팩, 빌드 중에는 임시 공간 추가)가 더 필요합니다.
6. 오디오 자막은 패키지에 포함된 `GtaSub.asi`, 포터블 Python 런타임, `worker_assets\` 자막 팩에 의존합니다. 없으면 네이티브 대사 자막 교체만 동작합니다.

## 설치

### 권장: 자막 관리자

1. [GitHub Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest)에서 `GtaNativeSub-0.5.3-scarlett-6AF783D4.zip`을 내려받아 압축을 풉니다(체크섬은 릴리스 첨부 파일 / 패키지 내 `SHA256SUMS.txt` 참조).
2. 압축을 푼 폴더에서 **`Manager.bat`** 또는 **`管理.bat`**을 더블클릭해 "GtaNativeSub 자막 관리자"를 엽니다.
3. **Mod** 탭: 관리자가 게임 폴더, 러너, `mods\GtaNativeSub`를 자동으로 찾아 설치 상태를 표시합니다. "Mod 설치"를 누릅니다. 이미 설치되어 있으면 버튼이 "Mod 업데이트" 또는 "Mod 복구"로 바뀌며 "Mod 제거"도 선택할 수 있습니다. 모든 작업은 먼저 백업과 검증을 합니다.
4. **자막 언어** 탭: 사용할 언어를 선택하고 "언어 설치 / 업데이트"를 누릅니다. 관리자는 LocalizationPlus 업스트림에서 `pack.<locale>.zip`(약 130 MB, 시스템 프록시 또는 `config.ini`의 `[update] proxy` 지원)을 내려받아 SHA-256을 검증하고 `data\<locale>.nsr`와 해당 언어의 오디오 자막 팩을 생성한 뒤 현재 언어로 설정합니다.
   - 네트워크가 느리거나 GitHub에 연결할 수 없으면 프록시/브라우저로 `pack.<locale>.zip`을 내려받고 "로컬 팩에서 설치..."로 가져오세요.
   - 설치된 언어는 "현재 언어로 설정"으로 언제든지 전환할 수 있으며 다시 내려받을 필요가 없습니다.
   - 중국어 간체 `.nsr`과 오디오 팩은 패키지에 포함되어 있어 첫 설치에는 네트워크가 필요 없습니다.
5. 게임을 시작하고 **F8**을 눌러 패널을 엽니다. 완성도, 로그, 현재 언어도 관리자에 표시됩니다.

> **6Mods 사용자**: 새 릴리스 패키지를 6Mods 자체로 설치해도 됩니다(`worker_assets\worker_bundle.txt`도 함께 복사됩니다). 관리자/설치 스크립트로 `mods\`에 설치할 수도 있습니다. 두 방법 모두 활성 `mods\` 폴더의 복사본 하나만 로드합니다.
>
> **구버전 / VISE 정리**: 이전 설치 프로그램이 Mod를 `plugins\`에 설치해 F8을 눌러도 아무 반응이 없었다면 관리자/설치 프로그램으로 `mods\`에 다시 설치하세요. 이전 복사본은
> `.\installer\uninstall.ps1 -RunnerPath "<runner>" -LoaderDirectory plugins -Execute`로 정리할 수 있습니다(검증 백업 후 휴지통으로 이동). 모든 복사본을 지우려면 `-All`을 추가합니다. 관리자와 설치 프로그램은 비활성 복사본을 자동으로 삭제하지 않습니다. **VISE `plugins\` 설치 방식은 제거되어 더 이상 자동 감지/설치 대상이 아닙니다.**

### 명령줄 설치(고급 사용자 / GUI 없는 환경)

`Install.bat` / `安装.bat`은 여전히 12개 언어 콘솔 설치 마법사이며, `install.ps1`, `reinstall.ps1`, `uninstall.ps1`이 명령줄 진입점입니다(업데이트/제거는 기본적으로 미리보기만 하고 `-Execute`를 붙여야 실행):

```powershell
# 미리보기만 (파일을 쓰지 않음)
.\installer\install.ps1 -RunnerPath "<runner 폴더>" -GamePath "<게임 폴더>" -DryRun

# 활성 mods 폴더에 무인 설치/업데이트
.\installer\install.ps1 -RunnerPath "<runner 폴더>" -GamePath "<게임 폴더>" -Yes

# 업데이트 또는 복구 (config.ini 설정 유지)
.\installer\reinstall.ps1 -RunnerPath "<runner 폴더>" -GamePath "<게임 폴더>" -Execute

# 활성 로더 안의 복사본 제거
.\installer\uninstall.ps1 -RunnerPath "<runner 폴더>" -Execute
```

자동 감지는 더 이상 `plugins\`를 설치 지점으로 선택하지 않습니다. `-LoaderDirectory mods`로 `mods\`를 명시할 수 있습니다(또는 다른 사용자 지정 폴더, 다만 로드가 보장되지는 않음). 성공하면 `INSTALL_OK|...`, `REINSTALL_OK|...`, `UNINSTALL_OK|...`를 출력합니다.

## 게임 내 사용

**F8**로 패널을 열고 닫습니다. `Tab` / `Shift+Tab`으로 탭 전환, `↑` `↓`로 항목 선택, `←` `→`로 값 조정, `Enter`로 확인 또는 상세 화면, `Esc`로 뒤로 가기/닫기입니다.

4개 탭은 **일반 / 카테고리 / 배치 / 패널**입니다. 카테고리 탭에서는 6개 오디오 자막 분류마다 표시 스위치, "출처 표시", 위치, 글자 크기, 화자/본문/외곽선 색상을 설정합니다. 위치 탭에서는 상단/하단/측면 범위를 조정하고, 패널 탭에서는 UI 언어, 메뉴 단축키, 표시 언어, "번역 언어"를 바꿉니다.

- 패널이 열려 있는 동안 필요한 키(방향키, Enter, Esc, Backspace, Tab, 현재 단축키)만 가로채며 WASD와 타이핑은 그대로 게임에 전달됩니다.
- **출처 표시**: 라디오 진행자에는 방송국 이름(알 수 없으면 "라디오"), 가사에는 "가사", 행인 잡담에는 "행인", 경찰 무전에는 역할에 따라 "상황실"·"항공 관제"·"경찰관"을 표시합니다. 라벨은 현재 자막 언어에 맞춰 현지화되며 네이티브 대사와 같이 `화자: 본문` 형식으로 표시됩니다. 분류 스타일 페이지에서 분류별로 "출처 표시"를 끌 수 있으며 "표시 스위치"는 여전히 분류 전체의 표시를 제어합니다.
- **기본 패널 설정**: 라디오는 상단, 가사·NPC 대화·경찰 무전은 하단(네이티브 대사 위)입니다. 6개 분류 모두 표시, "출처 표시" 켜짐, `caption_render=overlay`, `menu_language=auto`, `menu_hotkey=F8`, 글자 크기 100%, 화자/본문/외곽선 `#D9A6FF` / `#FFFFFF` / `#000000`입니다. 모든 변경 사항은 즉시 적용되고 `config.ini`에 다시 기록됩니다.
- **번역 언어** 행은 `data\*.nsr` 사이에서 네이티브 자막 텍스트를 즉시 전환합니다. 오디오 자막 팩은 관리자에서 마지막으로 "현재 언어로 설정"한 언어를 따릅니다. 둘을 함께 바꾸려면 관리자에서 자막 언어를 전환하세요.
- **업데이트는 게임 내 패널에 없습니다**: 관리자의 "Mod" 탭에서 업데이트하거나, 게임을 종료한 뒤 패키지의 `Update.bat` / `更新.bat`을 실행하세요. 자세한 내용은 "업데이트 / 복구 / 제거"를 참고하세요.

## 자막 언어 동작 방식

- **네이티브 대사 자막**: `data\<locale>.nsr`은 읽기 전용 텍스트 인덱스입니다. 플러그인이 게임의 `subtitle_add`를 후킹해 현재 언어로 텍스트를 바꾸고, 일치하지 않으면 원문을 남깁니다. 글꼴, 외곽선, 표시 시간, `화자: 본문` 형식은 게임이 관리합니다.
- **오디오 자막**(라디오/팟캐스트, 가사, 근처 행인, 경찰 무전): `worker_assets\gtasub_subs.pack.sqlite`가 cue 데이터를 제공합니다. 관리자는 선택한 언어용 `worker_assets\packs\gtasub_subs.<locale>.pack.sqlite`를 생성하고 `worker_assets\gtasub_subs.pack.sqlite`를 전환합니다. `ko`/`pt-BR`에는 가사 cue가 없으므로 가사가 표시되지 않습니다.
- **6Mods / OpenSix 레이아웃**: 6Mods는 `.py`를 건너뛰지만 `worker_assets\worker_bundle.txt`는 복사합니다. worker 로그에 `caption bridge: worker layout=bundle`이 기록되고 오디오 자막이 정상 시작됩니다.
- **오디오 자막 출처 표시**: "가사 / 행인 / 경찰관 / 상황실 / 항공 관제 / 라디오" 등의 출처 라벨은 현재 자막 언어(`config.ini`의 `locale`)에 맞춰 현지화되며, 번역 언어를 전환하면 다음 자막부터 반영됩니다. 방송국 이름은 게임 내 원래 이름을 유지합니다. 분류별 출처 표시는 해당 분류의 스타일 페이지에서 개별적으로 켜고 끌 수 있습니다.
- 언어 팩과 메타데이터는 `installer\languages.json`으로 설명되며, `tools\install_language.py`가 다운로드/검증/빌드/활성화를 담당합니다. 수동 설치와 로컬 가져오기도 같은 경로를 사용합니다.

## 업데이트 / 복구 / 제거

- **관리자**: Mod 탭의 "Mod 업데이트", "Mod 복구", "Mod 제거"가 설치 프로그램을 호출하고, 완료 후 상태를 새로 고치고 로그를 표시합니다.
- **온라인 업데이트**: 패키지의 `Update.bat` / `更新.bat`(설치 후에는 `<loader>\GtaNativeSub\update.bat`)가 GitHub 최신 릴리스를 조회하고 SHA-256을 검증한 뒤 새 패키지 마법사를 시작합니다. GitHub에 직접 연결할 수 없으면 `-Proxy http://127.0.0.1:7890`을 붙입니다. **업데이트는 게임 내 패널에 없습니다**(0.5.3부터 업데이트 탭 제거). 게임 내에는 자막과 자막 스타일 설정만 남아 있습니다.
- **프록시**: `config.ini`의 `[update] proxy=`에 프록시 주소를 입력하면 관리자의 업데이트와 언어 팩 다운로드, 온라인 설치에 사용됩니다. `Update.bat`은 `-Proxy` 또는 환경 변수/시스템 프록시를 사용합니다.
- **백업**: 업데이트/제거 전에 파일별 SHA-256 검증 백업을 `<loader>\.disabled\GtaNativeSub-...`에 만든 뒤 휴지통으로 보냅니다. 업데이트 시 `config.ini` 설정은 유지되고 새 기본값이 추가됩니다.
- **언어 보존**: 관리자 또는 `Update.bat`으로 업데이트/복구하면 설치된 다른 자막 언어(`data\*.nsr`), 각 언어의 오디오 팩, 다운로드 캐시가 유지되며 현재 언어도 그대로입니다. 내장된 중국어 간체 데이터와 `packs\gtasub_subs.zh-Hans.pack.sqlite`는 새 버전으로 갱신됩니다.
- **이전 복사본**: 설치 프로그램은 활성 `mods\` 복사본만 다룹니다. 이전 `plugins\` 복사본은 `-LoaderDirectory plugins` 또는 `-All`로 명시적으로 정리하세요.

## 로그 및 문제 해결

로그: `<runner>\mods\GtaNativeSub.log` (ViceHook / OpenSix / 6Mods 레이아웃; VISE 설치는 더 이상 지원되지 않음). 오디오 worker 로그: `mods\GtaNativeSub\bridge_worker.log`.

- **F8이 반응하지 않음 / 패널이 나타나지 않음**: 먼저 `<runner>\mods\GtaNativeSub.log`가 존재하고 `GtaNativeSub 0.5.3 loader=...`가 기록되었는지 확인합니다. 로그가 없으면 Mod가 로드되지 않은 것입니다. `mods\ViceHook.dll` 또는 `xinput1_4.dll` 프록시가 있는지, 이전 `plugins\`에만 설치되어 있지 않은지 확인하세요. 관리자/설치 프로그램은 이제 `mods\`에만 설치합니다.
- **패널은 뜨지만 자막이 없음**: 로그에 `caption bridge: worker layout=...`과 `caption bridge started`가 있는지 봅니다. 6Mods 레이아웃은 `layout=bundle`이어야 합니다. `caption bridge not started: missing ...`이 나오면 패키지에 `worker_assets\worker_bundle.txt` 또는 `runtime\python.exe`가 없는 것입니다.
- **`calls=0`**: 현재 세션에서 게임의 네이티브 `subtitle_add`가 아직 호출되지 않았다는 뜻입니다. 운전 중, 라디오를 들을 때, 옷장 안에서는 `calls=0`이 정상입니다. 스토리 대사나 컷신을 발생시킨 뒤 다시 확인하세요. 대사 중에도 0이면 profile이나 다른 hook을 조사해야 합니다. 임시로 `log_matches=1`을 설정하면 모든 `MATCH` / `MISS`를 기록합니다.
- **오디오 자막 없음**: `mods\GtaSub.asi`와 `AudioProbe.*`가 있는지 확인하고 `bridge_worker.log`의 `[worker] init` / `emit` / `ticks=`를 확인하세요. `ko` / `pt-BR`에 가사 자막이 없는 것은 업스트림 팩에 `music`이 없기 때문이며 오류가 아닙니다.
- **언어 팩 다운로드 실패**: `config.ini`의 `[update]` 섹션에 `proxy=http://127.0.0.1:7890`(사용하는 프록시에 맞게)을 설정하거나 "로컬 팩에서 설치..."로 `pack.<locale>.zip`을 가져오세요. 관리자는 시스템 프록시도 읽습니다.
- **글자가 네모로 표시됨**: 게임 글꼴에 대상 언어 글리프가 없습니다. 해당 언어를 지원하는 글꼴/언어 팩을 사용하세요.
- 전체 설정 항목, profile, 설치 프로그램 세부 사항과 문제 해결은 [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md)와 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)를 참고하세요.

## 번역 출처 및 라이선스

- 번역과 오디오 cue 데이터는 **LocalizationPlus**에서 왔습니다: [`liusihang/GTAVI-LocalizationPlus-Translations`](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations), [`liusihang/Veyra-LocalizationPlus`](https://github.com/liusihang/Veyra-LocalizationPlus). 이 버전은 업스트림 **v1.5.0**(커밋 `6388ba88d137e9e74c540c3f509a315f77d9c8ef`, 2026-12-29)을 사용하며, 중국어 간체/중국어 번체/Русский/한국어/Português (Brasil)의 완성도와 누락 항목은 [docs/LANGUAGES.md](docs/LANGUAGES.md)에 있습니다.
- 번역은 **CC BY-SA 4.0**으로 라이선스되며 **LocalizationPlus translation contributors**에게 귀속됩니다. 게임 대사, 가사, 명칭 등 제3자 원문은 Rockstar Games / Take-Two Interactive 등 해당 권리자에게 있습니다. 자세한 내용은 [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)를 참고하세요.
- 이 프로젝트의 코드와 문서는 **GNU GPL v3.0-only**([`LICENSE`](LICENSE))입니다. 제3자 저자와 라이선스는 [`NOTICE.txt`](NOTICE.txt), [`CONTRIBUTORS.md`](CONTRIBUTORS.md), [`docs/REFERENCES.md`](docs/REFERENCES.md)를 참고하세요.

## 소스 코드, 테스트 및 문서

```powershell
.\build.ps1 -Test                 # 빌드 + 단위 테스트 + 통합 테스트(worker bundle 레이아웃 포함)
.\installer\package.ps1           # 릴리스 생성(빌드 후; worker_bundle.txt를 생성하고 SHA256SUMS에 기록)
.\runtime\python.exe tests\test_bridge.py --python .\runtime\python.exe
.\runtime\python.exe tests\test_language_manager.py
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_installer.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tests\test_manager.ps1
```

구성: `src/`(C++ 플러그인), `installer/`(설치 프로그램과 관리자), `tools/`(worker, 빌드 및 언어 도구), `gamesub/`(프로브 파싱), `profiles/`, `tests/`, `docs/`. 이 Mod는 Rockstar Games / Take-Two Interactive와 무관하며 게임 파일이나 안티탬퍼 우회를 포함하지 않고, 멀티플레이어나 안티치트 환경에서 사용하면 안 됩니다.
