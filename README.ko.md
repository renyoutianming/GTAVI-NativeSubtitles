# GtaNativeSub

[简体中文](README.md) · [English](README.en.md) · [繁體中文](README.zh-Hant.md) · [日本語](README.ja.md) · **한국어** · [Русский](README.ru.md)

*Grand Theft Auto VI*(Scarlett, `game_scarlett_master.exe`, PE 타임스탬프 `0x6AF783D4`)의 **네이티브 대사 자막**을 HUD를 위에 덧그리는 대신 게임이 직접 그리는 텍스트 자체를 번역으로 바꾸는 ASI 플러그인입니다.

현재 버전: **v0.4.9** → [릴리스 다운로드](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest)

> 싱글 플레이 전용 텍스트 치환 모드입니다. Rockstar Games / Take-Two Interactive와 무관하며 게임 실행 파일이나 게임 리소스를 포함하지 않습니다. 멀티플레이·안티치트 환경에서는 사용하지 마세요.

## 업데이트 확인

**업데이트** 탭에서 본 Mod와 번역 데이터 버전을 **수동으로** 확인할 수 있습니다(시작 시 자동 접속 없음).

| 확인 대상 | 로컬 버전 | 원격 버전 | 설치 내용 |
| --- | --- | --- | --- |
| 본 Mod | `GtaNativeSub\NOTICE.txt` 버전 | 이 저장소 `releases/latest`(zip + SHA256) | `GtaNativeSub.asi` 등 교체, 사용자 `config.ini` 유지 |
| 번역 데이터 | `data\<locale>.nsr`의 `source_commit` / `subtitle_revision` | LocalizationPlus `releases/latest`의 `pack.<locale>.zip` | `data\<locale>.nsr` 재생성(zh-Hans는 오디오 자막 팩도 재생성) |

- Enter로 «업데이트 확인»을 누르면 Mod와 번역 각각에 «예, 다운로드 / 아니요, 취소» 확인 화면이 표시됩니다(Esc 취소).
- GitHub HTTPS만 허용하며 SHA256을 검증합니다. 게임 실행 중 파일을 덮어쓰지 않고 `updates\downloads`에 보관한 뒤 **게임 종료 후 자동 설치**합니다(기존 파일은 `updates\backup`에 백업).
- 번역문은 [LocalizationPlus](#번역-출처) 커뮤니티 번역(CC BY-SA 4.0, 서명 LocalizationPlus translation contributors)입니다. 오프라인 오류는 상태 줄에만 표시되며 설치 파일은 그대로 유지됩니다.

## 스크린샷

| 자체 렌더링 오디오 자막 (모의 화면) | 설정 패널 · 일반 탭 |
| --- | --- |
| <img src="docs/images/demo-overlay-captions.png" width="440" alt="오디오 자막 예시: 상단 라디오, 좌우 경찰 무전, 하단 네이티브 대사 자막"> | <img src="docs/images/panel-general.png" width="440" alt="설정 패널 일반 탭(중국어 간체)"> |
| **분류 탭**: 6개 분류의 스위치와 "위치 · 글자 크기" 요약 | **스타일 화면**: 표시·위치·글자 크기·화자/본문/외곽선 3색 |
| <img src="docs/images/panel-categories.png" width="440" alt="설정 패널 분류 탭"> | <img src="docs/images/panel-style.png" width="440" alt="분류 스타일 화면(영문 UI)"> |
| **업데이트 탭**: 두 버전, 확인 버튼 및 상태 | **확인 화면**: 다운로드 전 예 / 아니요 선택 |
| <img src="docs/images/panel-update.png" width="440" alt="업데이트 탭"> | <img src="docs/images/panel-update-confirm.png" width="440" alt="업데이트 확인 화면"> |

> 위 이미지는 플러그인 자체 렌더링 코드(`src/overlay.cpp`)를 오프라인 미리보기 하네스에서 모의 게임 화면과 예시 번역으로 생성한 **데모 이미지이며 실제 게임 스크린샷이 아닙니다**. 배지 버전 0.4.9, UI는 중국어 간체와 영어로 표시됩니다(`menu_language`는 12개 언어 지원).

## 번역 출처

**중국어 간체 번역은 이 프로젝트의 창작물이 아닙니다.** 오픈소스 커뮤니티 프로젝트 **LocalizationPlus**에서 가져왔습니다.

| 프로젝트 | URL |
| --- | --- |
| Veyra-LocalizationPlus | <https://github.com/liusihang/Veyra-LocalizationPlus> |
| GTAVI-LocalizationPlus-Translations | <https://github.com/liusihang/GTAVI-LocalizationPlus-Translations> |

- **출처 리비전**: 업스트림 커밋 `f202392936c87b61f980f1346de8f85219060a0e`(짧은 해시 `f2023929`), 팩 리비전 `2026.12.27-f2023929`.
- **이 프로젝트의 가공**: `tools/build_translation_map.py`가 업스트림 번역을 읽기 전용 인덱스 `data/zh-Hans.nsr`(승인된 중국어 간체 1,266,671건)로 묶습니다. `worker_assets/`의 오디오 캡션 큐 데이터도 동일한 번역 출처에서 파생되었습니다. 번역문 자체는 LocalizationPlus 기여자가 번역·교정한 것이며 이 프로젝트는 내용을 고치지 않습니다.
- **라이선스와 표시**: 번역 데이터는 **CC BY-SA 4.0**([`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)). 재배포·각색 시 **LocalizationPlus translation contributors** 표시와 동일 라이선스가 필요합니다. 기여자는 자신이 권리를 가진 창작 부분에 한해 허락합니다.
- **허락 범위 밖**: 게임 대사·가사·이름 등 제3자 원문은 Rockstar Games / Take-Two Interactive 등 권리자에게 있으며 이 프로젝트의 GPL / CC 허락에 포함되지 않습니다.
- **기타 언어**: 이 저장소는 중국어 간체(`zh-Hans.nsr`) 외의 번역 라이브러리를 배포하지 않습니다. 패널의 "번역 언어" 행은 `data\*.nsr`에 실제로 있는 파일만 나열합니다.

## 용도와 동작 방식

VISE 호환 호스트(Vodka 계열 러너의 `plugins\`, 또는 ViceHook / LARP의 `mods\`)가 로드하는 ASI 플러그인으로 두 부분으로 구성됩니다.

1. **네이티브 자막 치환**: 게임의 자막 텍스트 함수를 후킹해 번역 인덱스(`data\*.nsr`)에 일치하는 항목이 있으면 반환값 또는 세 번째 인자를 번역으로 바꿉니다. 일치하지 않거나 빌드·프로필이 다르면 원문을 그대로 반환하므로 게임 기본 폰트, 외곽선, 표시 시간, "화자: 텍스트" 형식이 그대로 유지됩니다.
2. **오디오 캡션 브리지**: 라디오 진행자, 노래 가사, 주변 행인 잡담, 경찰 무전에는 대사 자막이 없습니다. 동봉된 포터블 Python 워커(`tools\native_subtitles_worker.py`)가 수정되지 않은 `GtaSub.asi` 오디오 프로브가 작성한 `AudioProbe.state / .speech / .lookups`를 읽고 `worker_assets\`의 큐 데이터로 자막을 만듭니다. 기본값(`caption_render=overlay`)에서는 플러그인이 네이티브 대사 스타일(굵은 글씨, 두꺼운 외곽선, 부드러운 그림자, 배경 막대 없음, 화자 이름 별도 색상)로 직접 그리며, `caption_render=native`는 게임의 `subtitle_add`와 자막 매니저 큐로 넘깁니다.

모든 설정은 게임 안에서 즉시 적용되고 `config.ini`에 저장됩니다. **F8**(변경 가능)을 누르거나 일시정지 메뉴의 **GtaNativeSub 字幕设置** 항목으로 엽니다.

## 기능

- **텍스트 치환**: HUD 중첩이나 중복 자막 없이 네이티브 타이포그래피 유지.
- **6개 자막 분류**(번역 라이브러리 구분과 대응): 라디오·팟캐스트, 음악·가사, NPC 대화, 경찰 무전, 마일 제로(기지·군용 무전), 경찰 보도 보충.
- **분류별 개별 설정**: 표시 스위치, 위치(`bottom` 네이티브 위치 / `top` / `left` / `right` 측면 열), 글자 크기(60–180%), 화자·본문·외곽선 3색.
- **위치 범위 조정**: `top_y`, `bottom_y`, `side_y`, `side_width`, `side_inset`(창 크기 대비 %).
- **화자 접두사**: 라디오는 현재 방송국 이름, 경찰은 调度员 / 空中调度 / 警员(번역 라이브러리 기준). 가사와 행인 잡담에는 붙지 않습니다.
- **자체 렌더링 설정 패널**(GDI+ 레이어드 윈도우), UI **12개 언어** 지원(zh-Hans / zh-Hant / en / ja / ko / ru / es / pt / fr / de / it / pl). `menu_language=auto`는 현재 번역 라이브러리의 로케일을 따르며 표시 언어와 번역 언어는 독립적입니다.
- **번역 라이브러리 실시간 전환**: 패널의 "번역 언어" 행에서 `data\*.nsr`의 모든 라이브러리를 순환하며 즉시 적용하고 `locale` / `database`를 기록합니다.
- **핫키 변경**: 기본 **F8**. 패널이 열려 있는 동안 저수준 키보드 후크(`WH_KEYBOARD_LL`)를 설치해 **패널이 사용하는 키만**(방향키, Enter, Esc, Backspace, Tab, 현재 핫키; 새 핫키 캡처 중에는 모든 키) 소비합니다. WASD·타이핑 등은 게임에 그대로 전달되며, 길게 눌러 조정할 때 **키를 떼면 즉시 멈춥니다**.
- **안전한 폴백**: 빌드 불일치, 첫 바이트 검증 실패, 파싱 실패, 미번역 시 원문을 표시하고 로그에 이유를 남깁니다.
- **검증된 설치 스크립트**: 설치/제거/재설치 모두 기본이 드라이런이며 파일별 SHA-256 검증, 제거는 휴지통으로 이동합니다.

## 요구 사항

| 항목 | 요구 사항 |
| --- | --- |
| 운영체제 | Windows 10/11 x64 |
| 로더 | VISE 호환 호스트(Vodka 계열 러너 `plugins\`) 또는 ViceHook / LARP 네이티브 `mods\`(`-LoaderDirectory mods`) |
| 게임 | `<게임>\game\game_scarlett_master.exe`, PE 타임스탬프가 번들 프로필과 일치해야 함 |
| 호스트 기능 | `hooks`(치환 필수), `keyboard`·`pause_menu`(패널·일시정지 메뉴 항목). 패널과 기본 오디오 자막은 플러그인이 직접 그리므로 호스트 `overlay_draw`에 의존하지 않음 |
| 폰트 | 게임에 중국어 글리프가 있어야 하며, 없으면 □로 표시됨 |

## 설치

[Releases](https://github.com/renyoutianming/GTAVI-NativeSubtitles/releases/latest)에서 `GtaNativeSub-0.4.9-scarlett-6AF783D4.zip`을 받아 압축을 푼 뒤 실행합니다.

```powershell
# 먼저 드라이런: 로더, 게임 빌드, 패키지 무결성을 검증하고 기록될 경로를 출력
.\installer\install.ps1 -RunnerPath "<runner 폴더>" -GamePath "<게임 폴더>" -DryRun

# VISE 러너 plugins\ 에 설치
.\installer\install.ps1 -RunnerPath "<runner 폴더>" -GamePath "<게임 폴더>"

# ViceHook / LARP mods\ 에 설치
.\installer\install.ps1 -RunnerPath "<runner 폴더>" -GamePath "<게임 폴더>" -LoaderDirectory mods
```

설치 후 구조(로더 폴더 기준):

```text
<loader>\
  GtaNativeSub.asi
  GtaSub.asi                      오디오 프로브 (AudioProbe.* 기록)
  GtaNativeSub\
    config.ini  NOTICE.txt  LICENSE  LICENSE-TRANSLATIONS.md
    data\zh-Hans.nsr              번역 인덱스 (약 275 MB)
    profiles\*.ini                게임 빌드 프로필
    runtime\                      포터블 Python 3.12 런타임
    tools\native_subtitles_worker.py
    gamesub\probe_*.py
    worker_assets\                gtasub_subs.pack.sqlite / catalog.vsc / probe_map.sqlite / radio_stations.json
```

플러그인은 ASI 폴더를 기준으로 설정·번역·프로필·`AudioProbe.*`를 찾으므로 이 구조는 바꿀 수 없고, `GtaSub.asi`는 `GtaNativeSub.asi`와 같은 폴더에 있어야 합니다.

제거: `.\installer\uninstall.ps1 -RunnerPath "<runner>"`(미리보기), `-Execute`를 붙이면 백업 검증 후 휴지통으로 이동합니다. 업그레이드: `.\installer\reinstall.ps1 -RunnerPath "<runner>" -GamePath "<게임>" -Execute`.

## 게임 내 패널 조작

| 키 | 동작 |
| --- | --- |
| `Tab` / `Shift+Tab` | 4개 탭 전환: 일반 → 분류 → 위치 → 패널(탭별 커서 위치 기억) |
| `↑` / `↓` | 항목 선택(순환) |
| `←` / `→` | 값 조정·스위치 전환, 분류 행에서 위치 순환, 스타일 화면에서 위치·글자 크기·3색 조정. 길게 누르면 연속 조정, 떼면 즉시 정지 |
| `Enter` | 확인/실행. 분류 행에서 스타일 화면(표시 스위치·위치·글자 크기·화자/본문/외곽선 색)을 열고, 핫키 행에서 키 캡처 시작 |
| `Esc` / `Backspace` | 스타일 화면에서 분류 목록으로 복귀, 캡처 중 취소, 최상위 탭에서 패널 닫고 후크 해제 |
| 현재 핫키(기본 `F8`) | 패널 열기/닫기 |

분류 행에는 "위치 · 글자 크기" 요약(예 `顶部 · 100%`)이 표시되고, 색상 행에는 색상 견본이 붙습니다.

## 설정

`<loader>\GtaNativeSub\config.ini`. 모든 키 설명·문제 해결·테스트는 중국어 전체 매뉴얼 [`README.md`](README.md)에 있습니다. 주요 키:

- 전역: `enabled`, `fuzzy`, `fuzzy_threshold`, `fuzzy_margin`, `allow_any_caller`, `log_matches`, `bridge`, `caption_render`, `locale`, `database`, `menu_language`, `menu_hotkey`
- 분류별(`radio` / `music` / `npc` / `police` / `military` / `police_report`): `show_<cat>`, `pos_<cat>`, `scale_<cat>`, `speaker_color_<cat>`, `text_color_<cat>`, `outline_color_<cat>`
- 위치 범위: `top_y`, `bottom_y`, `side_y`, `side_width`, `side_inset`

## 소스에서 빌드

Visual Studio C++ x64 도구 체인이 필요합니다(`vswhere`가 `vcvars64.bat`을 찾을 수 있어야 함). 저장소에는 소스·스크립트·테스트·문서·소형 서드파티 소스만 포함되며, 대용량 데이터와 런타임(`data\*.nsr` 약 275 MB, `worker_assets\` 약 290 MB, `runtime\` 약 22 MB)은 릴리스 ZIP에만 들어 있습니다. 빌드 전에 릴리스 ZIP에서 같은 경로로 복사하거나 `tools\build_translation_map.py`로 번역 인덱스를 다시 생성하세요.

```powershell
.\build.ps1 -Test          # 빌드 + 단위 테스트 + 8개 통합 테스트 그룹
.\build.ps1                # 빌드만
.\build.ps1 -TestOnly      # 테스트만
.\installer\package.ps1    # dist\GtaNativeSub-<version>-scarlett-6AF783D4.zip 생성
.\runtime\python.exe tests\test_bridge.py   # 오디오 브리지 워커 테스트
```

컴파일 옵션 `/std:c++17 /O2 /MT /W4`, CRT 정적 링크.

## 호출·참고하는 라이브러리

링크와 라이선스가 포함된 전체 표는 [`docs/REFERENCES.md`](docs/REFERENCES.md)에 있습니다.

| 구성 요소 | 작성자 / 출처 | 라이선스 | 용도 |
| --- | --- | --- | --- |
| VISE 공개 C ABI(`vise.h`, ABI 1.8) | letilav0 | MIT | 호스트 기능 테이블: `hooks`, `keyboard`, `pause_menu`, 로그 |
| MinHook | Tsuda Kageyu 및 기여자 | BSD 2-Clause | ViceHook 경로의 명령 재배치 후크 |
| GtaSub.asi(AudioProbe v2, GtaSub-Native) | k1447266100-alt 및 기여자 | GPL-3.0 | 수정 없이 동봉하는 오디오 프로브이자 ASI 로딩 방식 참고 |
| Python 3.12 embeddable 런타임 | Python Software Foundation | PSF License | 오디오 캡션 워커 실행(sqlite3 내장) |
| 번역 데이터 | LocalizationPlus 번역 기여자(liusihang/Veyra-LocalizationPlus, liusihang/GTAVI-LocalizationPlus-Translations) | CC BY-SA 4.0 | 중국어 간체 번역 및 파생 큐 데이터 |
| Win32 / GDI+ | Microsoft | 시스템 구성 요소 | 저수준 키보드 후크, 레이어드 윈도우, GDI+ 그리기, 파일 매핑, 프로세스 관리 |
| MSVC C++ 도구 체인 | Microsoft | — | 빌드 |

## 기여자

전체 목록은 [`CONTRIBUTORS.md`](CONTRIBUTORS.md)를 참고하세요.

- **任由天明([@renyoutianming](https://github.com/renyoutianming))**: 작성자·유지관리자. 플러그인 구현, 빌드/설치/패키징 스크립트, 테스트, 문서, 릴리스.
- **WorkBuddy(TeleAgent)**: AI 코딩 어시스턴트. 0.4.x 패널과 키보드 후크, 통합 테스트, 패키징, 다국어 문서 공동 작업.
- **LocalizationPlus 번역 기여자**: 중국어 간체 번역 데이터(CC BY-SA 4.0).
- **k1447266100-alt(GtaSub-Native)**, **Tsuda Kageyu(MinHook)**, **letilav0(VISE ABI 헤더)**, **Python Software Foundation**: 위 서드파티 구성 요소.

## 라이선스

- 프로젝트 코드 및 문서: **GNU GPL v3.0-only** — [`LICENSE`](LICENSE)
- 커뮤니티 번역 데이터: **CC BY-SA 4.0** — [`LICENSE-TRANSLATIONS.md`](LICENSE-TRANSLATIONS.md)
- 서드파티 구성 요소는 각자의 라이선스를 따릅니다 — [`NOTICE.txt`](NOTICE.txt), [`docs/REFERENCES.md`](docs/REFERENCES.md)

## 알려진 제한(요약)

- 네이티브 **대사** 자막의 위치와 글자 크기는 게임이 제어하며, 조정 가능한 것은 오디오 자막뿐입니다.
- 오디오 브리지는 `GtaSub.asi`가 `GtaNativeSub.asi`와 같은 폴더에서 실행 중이어야 합니다.
- 사용자 지정 핫키는 조합키를 지원하지 않으며 방향키·Enter·Esc·Backspace·Tab은 패널 예약 키입니다.
- 저수준 키보드 후크가 보안 소프트웨어에 차단되면 패널은 작동하지만 키가 게임에도 전달됩니다. 이 경우 일시정지 메뉴에서 여세요.
- 현재 자막 팩은 `radio` / `music` / `npc` / `police` 4종만 생성하며 `military`·`police_report` 설정은 준비만 되어 있습니다.
