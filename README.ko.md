# GTAVI-NativeSubtitles（GtaNativeSub）

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · **한국어** · [Русский](README.ru.md)

> 현재 버전 **v0.5.2** · [릴리스 다운로드](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) · [GTA6-Mods 소개 페이지](https://gta6-mods.fr/zh/gtavi-nativesubtitles/)

*Grand Theft Auto VI* **비공식 PC 이식판**용 간체 중국어 로컬라이제이션 모드입니다. 게임의 네이티브 대사 자막을 번역으로 바꾸는 동시에, 원래 자막이 없는 라디오 진행자·노래 가사·주변 행인 잡담·경찰 무전에도 자막을 붙여 줍니다.

## 어떤 효과를 얻을 수 있나요

| 영역 | 결과 |
| --- | --- |
| **네이티브 대사 자막** | HUD를 덧그리는 대신 게임이 직접 그리는 문자열을 치환합니다. 게임 기본 글꼴·외곽선·표시 시간·«화자: 내용» 형식이 그대로 유지되며, 번역이 없거나 게임 빌드가 맞지 않으면 원문을 표시합니다(깨짐·크래시 없음). |
| **음성 자막** | 라디오 진행자, 가사, 주변 행인, 경찰 무전이 대사 자막과 같은 스타일로 표시됩니다. 라디오는 방송국 이름(예 `Afrobank FM: …`), 경찰은 `调度员` / `空中调度` / `警员` 접두사가 붙고, 가사와 행인에는 붙지 않습니다. |
| **6개 분류별 설정** | 번역 라이브러리의 6개 분류(라디오·팟캐스트 / 음악·가사 / NPC 대화 / 경찰 무전 / 마일 제로: 기지·군용 무전 / 경찰 보도 보충)마다 **표시 ON/OFF, 위치, 글자 크기(60–180%), 화자·본문·외곽선 3색**을 따로 지정할 수 있습니다. 위치는 하단(네이티브 위치)·상단·좌/우 측면 좁은 열 중 선택하며 화면 중앙을 가리지 않습니다. 네 구역의 위치 범위도 조절 가능합니다. |
| **게임 내 설정 패널** | **F8**(변경 가능) 또는 일시정지 메뉴로 엽니다. 탭은 일반 → 분류 → 위치 → 패널 → 업데이트의 5개이며, 변경 즉시 적용되고 `config.ini`에 저장됩니다(재시작 불필요). 패널 UI는 **12개 언어**를 지원하고, UI 언어와 번역 언어는 서로 독립적입니다. |
| **업데이트 확인** | «업데이트» 탭에서 모드와 번역 라이브러리의 새 버전을 **수동으로** 확인한 뒤 각각 설치할지 선택합니다. 다운로드는 SHA256으로 검증하며 게임 종료 후 자동 설치됩니다(기존 파일 백업, `config.ini` 유지). GitHub에 직접 접속할 수 없다면 프록시를 사용할 수 있고, 별도의 `Update.bat`으로도 업데이트할 수 있습니다(아래 참고). |

**설치 전에 확인할 한계**

- 네이티브 **대사** 자막의 위치와 글자 크기는 게임이 제어하므로 이 모드로 바꿀 수 없습니다. 자유롭게 배치·색상·크기를 조정할 수 있는 것은 위 6개 **음성 자막**뿐입니다.
- 릴리스에 포함된 번역은 **간체 중국어** 한 종류뿐입니다(LocalizationPlus 제공, 약 126.6만 건). 패널을 한국어로 바꿔도 **자막 번역까지 한국어가 되는 것은 아닙니다**. 번역을 바꾸려면 «번역 언어» 행에서 `data\`에 추가한 다른 `.nsr` 파일을 선택해야 합니다.
- 아래의 특정 게임 빌드와 로더에만 대응합니다. 게임 실행 파일이나 우회 코드는 포함되지 않으며 싱글 플레이 전용입니다.

## 사전 요구 사항

1. **Windows 10/11 x64**와 정상 실행되는 **비공식 PC 이식판 GTA VI**(이 릴리스는 Scarlett 대응: `game\game_scarlett_master.exe`, PE 타임스탬프 `0x6AF783D4`).
2. **ASI 로더**(이 모드는 ASI 플러그인이므로 로더가 하나 필요하며, 설치 마법사가 자동으로 인식합니다): VISE([VISE 설치 안내](https://gta6-mods.fr/zh/vise-vi-script-extender/), Vodka 계열 러너의 `plugins\`), ViceHook / LARP / AudacityHook(`mods\`), ScriptHook VI(`mods\GtaNativeSub\`), 또는 일반 ASI 프록시 로더. 전체 목록은 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)를 참고하세요.
3. **게임 글꼴에 중국어 글리프가 있을 것**. 없으면 번역이 □로 표시됩니다.
4. 설치 전 **게임과 러너를 모두 종료**하고, 디스크 여유 공간 약 600 MB 확보(ZIP 약 240 MB, 압축 해제 후 더 큼).
5. 음성 자막에는 포함된 `GtaSub.asi` 오디오 프로브와 휴대용 Python 런타임이 필요합니다. 없으면 네이티브 대사 치환만 동작합니다.

## 설치 단계

1. [Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest)에서 `GtaNativeSub-0.5.2-scarlett-6AF783D4.zip`을 받아 압축을 풉니다(SHA256: `4ea203100c287c63e13fbd907325bf22cb68c6db6ebd58d990e3d792ee3ab7c7`).
2. **압축을 푼 폴더의 `Install.bat`을 두 번 클릭합니다.** 설치 마법사는 Windows 언어로 표시되며(중국어 간체/번체, 영어, 일본어, 한국어, 러시아어, 스페인어, 포르투갈어, 프랑스어, 독일어, 이탈리아어, 폴란드어) 다음을 자동으로 찾습니다.

   - **게임 폴더**: 실행 중인 프로세스, Windows 최근 실행 기록, 각 런처의 설정 파일(예: VODKA의 `launcher-config.json`), 바로 가기, Steam/Epic/Rockstar 라이브러리, 흔한 폴더 이름, 시간 제한이 있는 전체 디스크 검색;
   - **설치 가능한 위치**: VISE의 `plugins\`, ViceHook/LARP의 `mods\`, ScriptHook VI의 `mods\GtaNativeSub\`, 또는 게임 폴더 안의 프록시 DLL;
   - **이미 설치된 GtaNativeSub**: 0.4.x~0.5.x의 이전 버전을 모두 인식합니다(이전 설치 기록 및 레지스트리 포함).

   마법사는 찾은 결과를 보여 주고 설치 전 검사(패키지 무결성, 게임 빌드, 여유 공간, 쓰기 권한, 게임 종료 여부)를 수행한 뒤, **확인한 후에만 복사를 시작합니다**. 모든 항목은 폴더를 직접 선택해 바꿀 수 있습니다.

3. 파일을 기록하지 않고 어디에 설치되는지 보려면 미리보기를 실행합니다:

```powershell
.\installer\install.ps1 -DryRun
```

   자동 감지가 틀리면 경로를 직접 지정하세요(`plugins` = VISE, `mods` = ViceHook / LARP, `mods\GtaNativeSub` = ScriptHook VI):

```powershell
.\installer\install.ps1 -RunnerPath "<러너 폴더>" -GamePath "<게임 폴더>" -LoaderDirectory plugins
```

   무인 실행(스크립트, 일괄 배포)에서는 `-Yes`를 붙이면 감지 결과를 그대로 사용합니다: `.\installer\install.ps1 -Yes`.

런처별 호환 표·환경 변수·충돌 해결은 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md)를 참고하세요.

4. 게임을 시작하고 **F8**을 누릅니다. 패널이 열리고 대사 자막이 중국어로 바뀌면 설치 성공입니다. 음성 자막 브리지가 실행 중인지는 `<loader>\GtaNativeSub.log`의 `loader=...`, `profile=...`, `translation map loaded`, `caption bridge started`로 확인할 수 있습니다.

> 수동 복사도 가능하지만 다음 구조를 유지해야 합니다. `GtaSub.asi`는 `GtaNativeSub.asi`와 같은 폴더, `GtaNativeSub\`는 그 옆에 둡니다.

```text
<loader>\
  GtaNativeSub.asi
  GtaSub.asi
  GtaNativeSub\  config.ini / data\zh-Hans.nsr / profiles\ / runtime\ / tools\ / gamesub\ / worker_assets\
```

**업데이트 / 복구 / 제거**(먼저 게임을 끄세요):

- `Install.bat`을 다시 두 번 클릭합니다. 마법사가 설치된 사본을 찾으면 «새 버전으로 업데이트(설정 유지)», «복구», «다른 폴더로 이동», «제거» 중에서 선택하게 하며, 여러 곳에 설치되어 있다면 대상을 고르게 합니다.
- 모드 폴더 안의 `GtaNativeSub\uninstall.bat`은 모드와 함께 설치되는 제거 프로그램이라 배포 패키지를 지운 뒤에도 사용할 수 있습니다.
- 명령줄(기본은 미리보기이며 `-Execute`를 붙여야 실제로 실행됩니다):

```powershell
.\installer\reinstall.ps1 -Execute   # 업데이트 또는 복구
.\installer\uninstall.ps1 -Execute   # 제거. -All은 모든 사본을 한 번에 제거
# 자동 감지가 안 되면 -RunnerPath / -LoaderDirectory 추가
```

업데이트와 제거는 먼저 파일별로 SHA-256을 검증한 백업을 만든 뒤 이 모드의 파일만 휴지통으로 옮깁니다. 업데이트 시 `config.ini`의 설정은 유지되고 새 버전에서 추가된 옵션은 기본값으로 채워집니다. 폴더 안의 이 모드가 아닌 파일(예: 따로 설치한 `GtaSub\`)은 먼저 물어보므로 다른 모드는 건드리지 않습니다.

**온라인 업데이트(권장)**: 패키지 폴더의 `Update.bat`(중국어로 "업데이트"라는 뜻의 이름을 가진 bat 파일도 동일)를 두 번 클릭합니다. 설치 후에는 모드 폴더 안의 `GtaNativeSub\update.bat`도 사용할 수 있습니다. GitHub의 최신 버전을 조회해 설치된 버전과 비교하고, 릴리스 ZIP(약 240 MB)을 내려받아 GitHub에 공개된 SHA-256과 대조한 뒤 새 패키지의 설치 마법사를 시작해 업데이트를 마칩니다. 주요 스위치:
```bat
Update.bat                      :: 새 버전을 내려받고 설치 마법사를 시작
Update.bat -Check               :: 새 버전이 있는지만 확인
Update.bat -Proxy http://127.0.0.1:7890   :: GitHub가 차단된 네트워크에서 프록시 사용
Update.bat -DownloadOnly        :: 먼저 내려받고, 게임을 종료한 뒤 Update.bat -Apply로 설치
```

`-Proxy`를 지정하지 않으면 `HTTPS_PROXY` / `HTTP_PROXY` 환경 변수나 Windows 시스템 프록시가 자동으로 사용됩니다. 전체 패키지 대신 이 작은 업데이터만 내려받으려면 [Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest) 페이지에서 `GtaNativeSub-Updater-<버전>.zip`을 받으면 됩니다. 게임 내 업데이트 탭도 프록시를 지원합니다: `<로더 폴더>\GtaNativeSub\config.ini` 끝의 `[update]` 섹션에서 `proxy=`에 프록시 주소(예: `http://127.0.0.1:7890`)를 넣으면 되며, 재시작은 필요하지 않습니다.

## 게임 내 사용법

**F8**로 패널을 열고 닫습니다. `Tab` / `Shift+Tab` 탭 전환, `↑` `↓` 항목 선택, `←` `→` 값 조정(길게 누르면 연속 조정, 떼면 즉시 정지), `Enter` 확인·상세 화면, `Esc` 뒤로 가기·닫기입니다.

자주 쓰는 예시:

- **경찰 무전만 오른쪽에 보기**: «분류» → «경찰 무전»에서 `Enter` → «표시 위치»를 `right`로 변경. 불필요한 분류는 끕니다. 열 너비와 가장자리 여백은 «위치» 탭에서 조절합니다.
- **패널은 한국어, 자막은 간체 중국어로 유지**: «패널» → «표시 언어»를 `한국어`로, «번역 언어»는 `简体中文 (zh-Hans)`로 둡니다.
- **F8이 게임 키와 충돌할 때**: «패널» → «메뉴 핫키»에서 `Enter` 후 새 키를 누릅니다(`Esc` 취소).
- **새 버전 확인**: «업데이트» → «업데이트 확인» 후 모드와 번역 각각에 «예 / 아니요»를 선택합니다.

패널이 열려 있을 때 소비하는 키는 패널이 사용하는 키(방향키·Enter·Esc·Backspace·Tab·현재 핫키)뿐이라 WASD와 타이핑은 그대로 게임에 전달됩니다.

## 데모 이미지

| 음성 자막 (모의 화면) | 설정 패널 · 분류 탭 |
| --- | --- |
| 게임 내 스크린샷: 중국어 대사 자막과 F8 설정 패널 |
| --- |
| <img src="docs/images/ingame-panel-zh-Hans.jpg" width="640" alt="게임 내 스크린샷: GTA VI 화면 위에 표시된 중국어 대사 자막과 GtaNativeSub 설정 패널"> |

| <img src="docs/images/demo-overlay-captions.png" width="440" alt="음성 자막 예: 상단 라디오, 좌우 경찰 무전, 하단 네이티브 대사 자막"> | <img src="docs/images/panel-categories.png" width="440" alt="설정 패널 분류 탭"> |
| **분류 스타일 화면**: 표시·위치·글자 크기·3색 | **업데이트 탭**: 모드와 번역 수동 확인 |
| <img src="docs/images/panel-style.png" width="440" alt="분류 스타일 화면"> | <img src="docs/images/panel-update.png" width="440" alt="업데이트 탭"> |

> 위 이미지는 게임에서 직접 캡처한 실제 스크린샷입니다(패널은 버전 0.4.9의 것이며, 이후 버전도 레이아웃은 같고 오른쪽 위 버전 표시만 설치된 버전을 따릅니다). 아래 이미지는 플러그인 자체 렌더링 코드로 모의 게임 화면과 예시 번역을 사용해 생성한 **데모 이미지이며 실제 게임 스크린샷이 아닙니다**.

## 번역 출처

**간체 중국어 번역은 이 프로젝트의 창작물이 아닙니다.** 오픈소스 커뮤니티 프로젝트 **LocalizationPlus**([Veyra-LocalizationPlus](https://github.com/liusihang/Veyra-LocalizationPlus), [GTAVI-LocalizationPlus-Translations](https://github.com/liusihang/GTAVI-LocalizationPlus-Translations))에서 가져왔습니다. 이 릴리스는 업스트림 커밋 `f202392936c87b61f980f1346de8f85219060a0e`(팩 리비전 `2026.12.27-f2023929`)를 사용하며, 이 프로젝트는 색인으로 패키징만 할 뿐 번역문을 고치지 않습니다.

번역 데이터는 **CC BY-SA 4.0**([`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md))입니다. 재배포·각색 시 **LocalizationPlus translation contributors** 표시와 동일 라이선스가 필요합니다. 게임 대사·가사·이름 등 제3자 원문은 Rockstar Games / Take-Two Interactive 등 권리자에게 귀속됩니다.

## 기여자·참고 라이브러리·라이선스

- 기여자: [`CONTRIBUTORS.md`](CONTRIBUTORS.md)(작성자·유지관리자 任由天明 `@renyoutianming`, LocalizationPlus 번역 기여자, 아래 서드파티 작성자).
- 호출·참고 라이브러리: [`docs/REFERENCES.md`](docs/REFERENCES.md)(VISE C ABI／MIT, MinHook／BSD 2-Clause, GtaSub.asi·AudioProbe v2／GPL-3.0, Python 3.12 embeddable／PSF, Win32·GDI+).
- 프로젝트 코드 및 문서: **GNU GPL v3.0-only**([`LICENSE`](LICENSE)). 서드파티는 각자의 라이선스를 따릅니다([`NOTICE.txt`](NOTICE.txt)).

런처 호환 표와 자동 감지 설명은 [`docs/COMPATIBILITY.md`](docs/COMPATIBILITY.md), 모든 설정 키·로그 해석·프로필·소스 빌드는 간체 중국어 상세 매뉴얼 [`docs/MANUAL.zh-Hans.md`](docs/MANUAL.zh-Hans.md)에 있습니다.

> Rockstar Games / Take-Two Interactive와 무관한 싱글 플레이 전용 텍스트 치환 모드입니다. 게임 파일이나 안티치트 우회 코드를 포함하지 않으며, 멀티플레이·안티치트 환경에서는 사용하지 마세요.
