# GitHub 릴리스 및 복구 절차 (베타7)

## 채널과 파일
- 저장소 Propeex/wumiibo의 korean-localization 브랜치만 신뢰 대상으로 사용. 업데이트는 사용자가 메뉴에서 실행할 때만 다운로드함.
- updates/program.json 및 updates/database.json: schema=1, kind, version, 파일별 size 및 sha256. 버전 0은 배포 안 함. 프로그램 버전은 CIA TMD 숫자(0.7.0=112), DB 버전은 독립 숫자.
- 프로그램 release tag `program-v<version>`: wumiibohelper.cia, 0004013000004002.cxi, wumiibohelper.3dsx. 채널 manifest는 CI artifact program-manifest.json을 사용. 별도 Recovery CIA는 프로토콜 호환 시 유지하고 필요 시 수동 갱신. `min_recovery` 필수.
- DB tag `database-v<version>`: database.json. CI artifact database-manifest.json을 채널에 반영. `min_app` 필수. DB 소스 수정 시 updates/database-version.json을 증가시키고 scripts/generate_database.py/호스트 테스트 실행.
- 실제 release assets가 존재하고 SHA256 검증 및 실기 검증이 끝나기 전에는 채널 버전을 올리지 않음. CI artifact는 자동 업데이트에서 사용하지 않음. GitHub HTTPS와 SHA256 검증은 전송/무결성 보장용이며 별도 오프라인 서명 키는 아직 구현하지 않음.

## 프로그램 복구
1. 초기 수동 설치 시 SD:/cias/wumiibohelper.cia와 program-manifest.json을 같은 버전 그대로 보존. Recovery CIA도 FBI 설치(TitleID 0004000000DF1200). 주 앱 0004000000DF1100.
2. 주 앱에서 프로그램 업데이트 확인/다운로드, 검증 완료 시 앱 종료. 홈 메뉴의 Wumiibo-KR Recovery 실행, A 설치. 프로그램이 현재 실행 중인 주 앱을 덮어쓰지 않도록 분리.
3. 이전 설치 버전 확인 및 기존 CIA/모듈/선택적 3DSX 백업, journal 후 교체. 활성/비활성 상태 유지. 성공 후 재부팅. 중단 journal이 남으면 Recovery 재실행/A로 이전 버전 복원. 실패 시 SD:/3ds/wumiibo/update/rollback/wumiibohelper.cia를 FBI로 수동 설치, 백업 CXI를 이전 활성 상태의 정확한 경로에 복사. 임의로 활성/비활성 CXI 두 개를 두지 않음. 기존 BIN/UID/DB는 변경하지 않음.
4. 전원 차단 또는 AM이 이전 버전 재설치를 거부할 때 자동 복구를 보장하지 못함. 외부 PC 백업을 권장. 최초 배포 전 실제 기기 업데이트 및 실패 복원 검증 필요.

## 베타8 단일 CIA 배포 정책 (이전 Recovery CIA 설명보다 우선)
- 빌드 0.8.0(v128), 홈 화면 Wumiibo-KR 단일 CIA. wumiiborecovery.cia 생성 폐기. 별도 Title ID 0004000000DF1200을 신규 설치하지 않는다. 이전 시험용 Recovery CIA가 설치되어 있으면 본체 데이터 관리에서 해당 Recovery 앱만 삭제할 수 있다.
- DB 업데이트는 주 앱에 유지. GitHub 채널 version 0이면 배포 없음으로 명시. 프로그램 업데이트는 기존 CIA 실행 중 자체 덮어쓰기를 하지 않으며, 검증된 다운로드 준비만 한다. 선택적 SD:/3ds/wumiibohelper/wumiibohelper.3dsx를 Homebrew Launcher에서 실행하고 pending/journal이 있는 경우 복구/설치 모드에 진입. envIsHomebrew 및 실제 실행 title이 주 CIA가 아닌지 확인한다. HBL AM 권한 미확인, 실패 시 변경 전 중단 또는 기존 복원 시도. 이 흐름은 주 CIA 안에서 완료되는 완전 자동 설치는 아님. 기존 요구에 맞는 단일 CIA 완전 자동 업데이트는 미완성. 채널은 계속 비활성.
- 실행 중일 수 있는 선택적 복구 3DSX는 프로그램 설치 거래에서 자동 교체하지 않으며, 복구 도구 버전이 부족할 경우 수동 교체 필요. 이전 CIA/활성 또는 비활성 CXI 검증 백업 필수, SD:/cias/wumiibohelper.cia와 program-manifest.json 유지. 자동 복구를 보장하지 않음. 프로그램/DB 실제 다운로드/설치는 새 배포가 없는 상태에서는 실기 검증 불가.
- UI는 시리즈별 가상 폴더, 오른쪽 세로 한 열(한글 14개/A–M/N–Z+#) 전환, 선택 글자로 이동. 관성 없음. 게임 내 이름만 표시. 기존 실제 파일은 그대로 유지. NFC 태그 수명 수정 및 ETA 평활화 포함. CI 및 실기 검증 후 배포.

## 베타8 설치 단순화 — 수동 manifest 폐기
- 사용자 요청: SD:/cias/program-manifest.json 수동 복사/보관 불필요. 메인 앱 일반 실행 및 DB 업데이트에 원래 필요 없음. 프로그램 업데이트 전 현재 설치 TMD 버전을 확인하고 동일 버전 GitHub release의 program-manifest.json 및 이전 CIA를 SD:/3ds/wumiibo/update/program-<TMD버전>/에 자동 준비. 이전 CIA 설치 파일이 SD:/cias/wumiibohelper.cia에 남아 있으면 공개 해시 검증 후 재사용하고 없으면 GitHub에서 다운로드. 복구 정보나 이전 버전 asset이 없으면 설치 준비를 중단. 동일 버전 번호로 다른 빌드를 배포하지 않는 것이 전제이며 설치 콘텐츠 전체의 해시 대조는 아직 구현하지 않음. GitHub release에는 앞으로 program-manifest.json asset을 포함해야 함. 기존 수동 /cias manifest 요구 제거. 사용자는 CIA와 CXI만 복사, 3DSX는 선택. 새 버전 자동 설치 및 복구는 실제 릴리스/권한 검증 전 비활성.
- 세로 목차 실제 정렬은 한글 그룹 -> A-Z -> 기타, 게임 내 헤더가 목차와 겹치지 않게 제한, CIA에서 같은 목차를 누르고 있을 때 이미지 로딩 타이머 불필요 초기화 방지.

## 업데이트 우선 실기 테스트 — 사용자 요청
- UI 검증보다 실제 업데이트 검증이 시급하다는 피드백. 기존 version 0 채널에서 최신으로 표시되던 문제는 배포 데이터 부재였음. 실제 다운로드 가능하도록 테스트 prerelease만 명시적으로 준비한다. 일반 CI 자동 배포 금지 유지.
- 최초 정상 배포 기준은 이미 생성한 베타8 CIA 0.8.0(v128), artifact 15945536565 / run 47549979308. 동일 버전 재빌드 금지. 그 정확한 파일을 program-v128에 게시하고, 새 시험 버전 0.8.1(v129)/DB v2(내용 동일, 버전만 증가)를 만들어 program-v129/database-v2에 게시한다. 모든 release asset 재다운로드 비교 후에만 채널 전환. GitHub Actions permissions/게시 성공 여부는 CI 확인 필요.
- 베타7에서는 DB v2 업데이트만 직접 시험 가능; 프로그램 v129는 min_recovery 128로 인해 베타7에서 설치 거부. 베타8은 프로그램 다운로드/검증/이전 패키지 자동 준비까지, 실제 설치는 선택적 3DSX(HBL) 경유 구조. 단일 CIA 내 자체 설치 및 실패 자동 복구는 미완성, 실기 확인 전 안전하다고 단정하지 않는다. 새 테스트 빌드에는 UI 변경 없음.

## 업데이트 테스트 릴리스 게시 권한 오류 (2026-12-06)
- CI 47550765366 (10f64afb90e422030037720c0b459bdab49b69ad): 빌드, 자동등록/ETA/목차/NFC/검색/DB 단위테스트 및 CIA 0.8.1(v129), DB v2 artifact 15945737692 정상. 게시 작업 145769985741에서 v128 원본 및 v129 후보의 SHA256/manifest 검증 모두 통과. GitHub Releases API POST가 HTTP 403 Resource not accessible by integration을 반환. job 로그상 GITHUB_TOKEN Contents: write 및 Actions: read 명시되었으나 거부됨. Releases API 조회 결과 릴리스 0개. 채널 두 파일은 version0 유지, 실제 업데이트 아직 불가능.
- 일반 CI에서 게시 작업을 분리하여 .github/workflows/publish-update-test.yml에 고정된 원본 128 및 후보129 artifact를 재사용하는 재시도 워크플로 생성. 별도 사용자 승인 범위의 GitHub repository secret WUMIIBO_RELEASE_TOKEN(해당 repo Contents read/write, Actions read)이 없으면 변경 없이 중단. 사용자가 GitHub UI에서 직접 설정하며 토큰 값은 대화에 공유하지 않음. 새 토큰으로도 권한 오류가 나면 수동 release 필요. 이전 베타7에서 DB 업데이트만 가능하며 베타8→8.0.1 프로그램은 다운로드 후 선택적 HBL 설치, 단일 CIA 자체 설치/복원 미완성.

## 0.8.2 — 단일 CIA 자체 업데이트 설치 경로 (실기 검증 전)
- 사용자 요청으로 업데이트 최우선. 베타8 NFC 및 UI 코드는 이 커밋에서 건드리지 않음. 기존 0.8.0/0.8.1 릴리스 후보는 동일 버전 재빌드/게시 금지.
- FBI source/fbi/action/installcias.c의 자체 업데이트 예외 참고: 실행 중인 자기 TitleID를 AM_DeleteTitle/AM_DeleteTicket로 지우지 않고 AM_StartCiaInstall/AM_FinishCiaInstall 사용. 우리 코드는 SD의 고정 TitleID 0004000000DF1100만 허용, APT 실행 ID 및 매체 확인. 기존 CIA/CXI 백업+검증 journal 후 모듈 교체/설치. 파일 전체 SHA256, 설치 스트림 SHA256/길이, SD 여유 공간, AM 결과 및 설치 버전 재검증. Finish 직전에 commit marker 작성. 권한/버전/백업 실패 시 설치하지 않음.
- 프로그램 메뉴 A 다운로드/검증, 다시 A 설치 명시 확인. 설치 작업 동안 HOME/START/B 및 슬립 방지, 완료 후 B 종료 및 본체 재부팅. 신규 CIA의 정상 초기화 후 후보 버전/모듈 일치 확인 시에만 journal 완료 처리. 미완료 journal은 다음 실행 시 복구 화면; 오류 발생 즉시 rollback 시도. 이전 백업 파일 보존. 실패 복원 AM 다운그레이드 가능성/실제 장치 권한/전원 중단/부팅 실패는 호스트 테스트만으로 보장하지 못함. 새 실행 파일 자체가 구동 불가하면 선택적 3DSX/FBI 수동 복구 필요. 임의로 기존 title/ticket 삭제하지 않음.
- ProgramTransaction.hpp 및 scripts/test_update_transaction.cpp: 백업/모듈/설치/검증 단계별 실패와 복원 실패, 다음 부팅 승인 조건 호스트 테스트. 실제 AM/FS는 별개 실기 검증 필요.
- 0.8.2(v130) 최초 자체 설치 지원 기준은 0.8.3 이상의 별도 release를 통해 시험해야 함. 기존 beta8(0.8.0)에서 자체 설치를 실행할 수 있는 것으로 오해하지 않도록 기록. GitHub Releases 403 미해결, 채널 미활성. 기존 DB v2 업데이트 후보는 그대로. 전체 프로그램 자체 업데이트 성공은 실기/배포 성공 전 선언 금지.

## 업데이트 게시 재시도 대상 교체
- 자체 설치 코드가 들어간 최초 기준 0.8.2 / 시험 대상 0.8.3을 게시하도록 기존 명시적 release workflow 수정. 0.8.2 artifact는 47552245387, 0.8.3은 47552436980에서 가져온다. DB v3은 0.8.3의 검증된 database.json. 프로그램 v130/v131 및 DB v3 파일을 각각 게시·재다운로드 비교한 이후에만 두 channel을 갱신한다. 비밀값이 없는 경우 중단하며, GitHub가 이전 GITHUB_TOKEN 요청을 거부한 상태이므로 사용자 직접 저장소 secret 설정이 필요. 이 커밋은 일반 빌드를 시작할 수 있으나 기존 버전의 재빌드 결과를 릴리스 파일로 사용하지 않는다.
