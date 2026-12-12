# Peel 3DS v0.1.1 · Peel r22.1 GLES

2026-12-12 · RG DS Plus의 BananaOS 0.7.0용 독립 앱입니다. PeeledOS v8.6의 r20과 r21 코어 패치를 바탕으로 합니다.

## 사용 방법

세이브와 설정을 백업하고 기기를 끈 뒤 설치 ZIP의 `store/`를 첫 번째 SD 카드의 데이터 파티션에 병합하세요. 다른 앱과 기존 세이브를 유지하세요. 게임 목록에서 **X → L**을 누르면 게임 중과 같은 그래픽 및 모드 설정을 열 수 있습니다. 목록의 이동·선택·뒤로 가기 효과음은 BananaOS의 메뉴 소리 설정을 따릅니다.

게임 중 F를 짧게 눌러 일시정지한 다음 **X**를 누르세요. 고해상도 메뉴에서는 상단 제목 줄을 눌러도 전환됩니다. 방향키 좌우나 A로 변경하고 B로 돌아갑니다. 변경 사항은 **게임을 종료한 후 다음 실행부터** 적용됩니다. 그래픽 옵션은 모든 게임에 공통이며 모드 선택은 타이틀별입니다.

| 항목 | 기본값 | 동작과 범위 |
| --- | --- | --- |
| 정점 셰이더 중복 제거 | 켬 | 실행 경로에 있는 명령과 참조한 피연산자만으로 키를 만듭니다. 기존 GLSL 소스 캐시도 유지합니다. |
| W 버퍼 최적화 | 켬 | 정점에서 깊이를 계산해 원근 보간합니다. Z 버퍼 및 뷰포트 깊이 경로는 유지합니다. 깊이 경계에 이상이 보이면 끄고 비교하세요. |
| 하단 해상도 | 기본 | 공통 설정을 따르거나 0.75×(320×240 → 240×180), 1×, 1.25×, 1.5×, 2×로 설정합니다. 하단 LCD 전체로 보내는 전송에서 출력과 이후의 전용 색상·깊이 대상을 식별합니다. 공용 버퍼, 미확인 경로, MSAA 등은 별도 내부 배율이 적용되지 않을 수 있습니다. 패널 크기와 터치 영역은 그대로입니다. |
| 하단 화면 재사용 | 켬 | 스레드 합성 버퍼 3개에서 하단 텍스처와 수정 시점, 표시 영역, 설정이 일치할 때 하단 합성을 생략합니다. 양 화면이 겹치거나 반투명·스테레오·화면 교환·메모리 직접 로드 상태면 다시 그립니다. 게임 내부의 하단 그리기 명령은 계속 실행합니다. |
| 셰이더 측정 로그 | 끔 | 정상 종료 시 셰이더 대기와 하단 재사용 횟수를 기록합니다. |
| 게임별 모드 | 끔 | 저장된 선택이 없으면 모드를 불러오지 않습니다. 기존 모드 또는 사용자 프로필을 선택할 수 있습니다. |

게임 목록의 그래픽 설정에서 **정밀 곱셈(Accurate multiplication)**은 기본적으로 꺼집니다. 별도로 저장한 전체 및 게임별 설정은 유지됩니다. 그래픽 오류가 생기면 해당 게임에서만 켤 수 있습니다.

**셰이더 캐시 한도**는 기본 2GB입니다. Mesa 드라이버가 공유하는 디스크 캐시의 상한입니다. 512MB 또는 1GB로 직접 설정한 경우 그 값을 사용합니다.

일시정지 메뉴의 그래픽 설정 파일은 `$PEEL_SAVE/peel-gles.cfg`입니다. 일반적으로 `PEEL_SAVE`는 `/data/peel/save`이며, 기존 `/data/3ds-dev/save`가 있으면 해당 폴더를 사용합니다. 환경 변수로 지정한 값이 우선합니다. 위 표 순서대로 `PEEL_GL_REACHABLE_VS`, `PEEL_GL_VERTEX_W`, `PEEL_BOTTOM_SCALE`, `PEEL_GL_BOTTOM_REUSE`, `PEEL_GL_METRICS`입니다. 켬과 끔은 1과 0입니다. 배율은 0(기본), 0.75, 1, 1.25, 1.5, 2를 지원합니다.

## 게임별 모드

기본 저장 경로에서 다음 구조로 사용자가 준비한 파일을 놓습니다. 메뉴의 게임별 모드 도움말에 표시되는 16자리 타이틀 ID를 사용하세요. 업데이트 타이틀은 본편 ID를 공유합니다.

```text
$PEEL_SAVE/Azahar/load/mods/<16자리 ID>/peel/
  한국어/romfs/...
  패치A/code.ips
  패치B/exefs/code.bps
  조합/romfs_ext/...
  조합/code.ips
```

- 프로필당 `romfs/`, `romfs_ext/`와 최대 한 개의 `code.ips` 또는 `code.bps`를 지원합니다. 패치는 프로필 루트나 `exefs/`에 둡니다. 중복 패치가 있는 프로필은 목록에서 제외합니다. 모드 파일 자체는 제공하지 않습니다.
- 저장된 선택이 없을 때는 끔입니다. ‘기존 모드’를 선택하면 기존 Azahar 검색 순서를 사용합니다. 끔은 이 타이틀의 NCCH 코드 패치와 ExeFS·ExHeader·RomFS 교체를 건너뜁니다. 프로필을 선택하면 그 폴더의 코드 패치와 RomFS만 사용합니다. 여러 프로필 동시 적용, 내장 FPS 패치, 게임 도중 즉시 교체는 지원하지 않습니다.
- `peel/.active`에 선택이 저장됩니다. 선택한 폴더가 사라지면 꺼짐으로 처리합니다. 잘못된 패치로 부팅이 안 될 경우 게임을 종료하고 파일에 `.off` 한 줄을 저장합니다. `.default`는 ‘기존 모드’를 뜻합니다. r22에서 명시적으로 저장한 선택은 유지됩니다. 실제 게임 버전과 호환되는 신뢰할 수 있는 파일을 사용하세요.

## 첫 방문 검증

소스 묶음의 `checks/gles.log`에서 ARM64 QEMU로 도달 불가능한 코드와 미사용 스위즐만 달리한 256개 상태를 비교했습니다. GLSL 생성은 256회에서 1회로 줄었고 고유 소스는 양쪽 모두 1개입니다. 이 결과로 기기에서의 컴파일 횟수나 프레임 정지 시간 감소를 판단할 수 없습니다.

Mesa llvmpipe의 ES 3.2 컨텍스트에서 GLSL ES 3.10 및 3.20 각각 12쌍의 생성 셰이더를 연결하고 원근 삼각형을 그렸습니다. 깊이를 색상 채널로 읽은 2,048픽셀의 최대 차이는 8비트 기준 W 1, Z 0이었습니다. 실제 24비트 깊이 일치나 모든 게임의 정확성을 보장하는 결과는 아닙니다. 소스 묶음의 `checks/reg.log`는 소프트웨어 렌더러에서 홈브루의 40·56·72프레임 해시를 r20과 비교한 결과입니다.

실기 비교 시 대기 모드(2)에서 측정 로그를 켜고 동일 게임, 저장 지점, 경로, 시간과 전력 설정을 유지합니다. 각 실행은 셰이더 캐시와 Mesa 캐시가 동일하게 비어 있는 별도 테스트 환경에서 시작합니다. 기존 사용자 캐시는 보존하세요. W 설정은 고정하고 중복 제거만 껐다 켭니다. 매번 정상 종료 직후 다음 실행 전에 `$PEEL_SAVE/peel-gles.log`를 따로 보관하고 `python3 compare.py off.log on.log`로 비교합니다. 캐시 상태는 도구가 자동 판별하지 않습니다.

`vs_keys`는 비동기 경로의 새 정점 키, `vs_sources`는 새 GLSL 소스 수입니다. `blocked_us`와 `max_us`는 프로그램을 기다리고 결과를 가져온 누적·최장 시간입니다. `over16ms`는 16,667μs 이상인 개별 대기 횟수이며 프레임 수와 다릅니다. `skipped_draws`가 있는 결과는 비교에서 제외합니다. `bottom_checks`와 `bottom_reused`는 하단 재사용 가능 조건을 만족한 횟수와 실제 생략 횟수입니다.

## 출처와 빌드

- [Azahar RF 기준 커밋](https://github.com/rfandango/azahar-rf/tree/249b6c58e719dddc5a4aad1b5d2d432047e42320)에서 갈라진 Peel에 [RF 정점 식별 패치](https://github.com/rfandango/azahar-rf/commit/5fc2a8a3322c7ec23bc0670575b52579e3102288)와 [RF W 버퍼 패치](https://github.com/rfandango/azahar-rf/commit/f708dbf09b93a729e93661dc4fc88e0458bd6953)의 GLSL 관련 코드를 이식·수정했습니다. 기존 Peel 옵션과 캐시 분기를 유지합니다.
- 하단 전송 추적, 합성 버퍼 재사용, 측정, 프로필 선택과 메뉴 연동은 이번 Peel 코드입니다. [RF 모드 관리자](https://github.com/rfandango/azahar-rf/commit/19994baa14639c14492835c72a918df89d46738f)와 기능상 공통점이 있습니다. 기존 Azahar의 패치 리더와 LayeredFS를 사용합니다.
- 소스 묶음의 `changes/README.md`에 r21의 출처와 패치 목록이 있습니다. 코어는 GPLv3이며 파일별 GPL-2.0-or-later, GPL-3.0-or-later 및 의존성의 기존 라이선스와 저작권 고지를 유지합니다. 실행기와 Zest는 PeeledOS 출처입니다. `licenses/`, `core/LICENSE.txt`, `core/externals/`를 참고하세요.

독립 앱의 메뉴와 런처는 [Peel 3DS](https://github.com/ievy3/Peel-3DS)의 `test-device` 기반입니다. `07-standalone.patch`는 r22.1 초기 설정과 런처 변경을 담았습니다. 추가된 목록 설정 페이지와 효과음 소스는 `standalone/`에 포함했습니다. 전체 묶음의 `standalone`과 `banana`에 빌드에 필요한 소스와 고지를 포함했습니다.

Ubuntu 24.04에서 소스 묶음을 풀고 루트에서 실행합니다. CMake, Ninja, GCC 13 AArch64 크로스 도구, libdrm, ALSA, FreeType 헤더, Mesa GLES 헤더와 v8.6용 ARM64 Mesa 라이브러리가 필요합니다. 테스트는 QEMU user static 및 호스트 EGL/GLES를 사용합니다.

```sh
python3 r22/build.py --check-only
python3 r22/build.py -j 9
bash r22/build-front.sh /path/to/mesa-src /usr/include /path/to/v8.6/mesa
bash r22/build-library.sh banana build/library
bash r22/test-launcher.sh
bash r22/test.sh /path/to/mesa-src /usr/include
bash changes/test.sh
```

결과는 `build/bin/Release/azahar_libretro.so`, `build/peel`, `build/library`입니다. 라이브러리 메뉴 빌드에는 ARM64용 libpng, FreeType, libdrm, ALSA, zstd 개발 패키지와 pkg-config가 필요합니다. 패치만 사용하는 경우 `python3 test-device/r22/build.py --stage /path/to/r21/core /path/to/v8.6/frontend-changed-files /path/to/zest /path/to/new-dir --check-only`로 별도 복사본을 만든 뒤 그 디렉터리에서 빌드합니다. Zest에는 `light/`와 `framegen.h`가 필요합니다. `05-gles-mods.patch`와 `06-menu.patch`는 각각 코어와 실행기용입니다. 전체 소스 묶음에는 이미 적용되어 있습니다.
