# Wumiibo-KR 개발 인수인계 (필독)

- 저장소: https://github.com/Propeex/wumiibo
- 개발 브랜치: korean-localization. 원본 master 보존.
- 안정 기준: stable-beta4, commit 61f6f21363b7e0bb2c2137ade0a03762f1013bf6.
- 목적: 구형 Nintendo 3DS에서도 외부 NFC 리더 없이 사용 가능한 한국어 Wumiibo 개선판. GPL-3.0, 원저작자 hax0kartik 및 포함 라이선스 유지.
- 대상 실기: Old 3DS, Luma3DS 13.5, 한국판 튀동숲 SD 설치 0004000000086500 + amiibo 업데이트.
- 새 대화에서는 이 문서와 개발 이력부터 읽고 git head와 Actions를 확인. 기존 작업을 초기화하거나 master를 수정하지 않는다.

## 사용자 확정 명세 (2026-12-06)
| 항목 | 결정 |
|---|---|
| 안정성 | 홈브루 실행/종료 먹통 우선 해결. 재현 조건/덤프 아직 미확인. |
| 독립 앱 | CIA 홈 화면 실행. 3DSX는 복구용 유지. |
| 자동 등록 | 감지된 호환 게임의 아미보 전부 자동 등록. ID 기반 중복 방지, 새 데이터/누락분만 생성, 기존 UID/내부 데이터 보존. 안정화 뒤 수동 생성 메뉴 폐지 가능. |
| 검색 | 길게 누르기, 좌우 페이지, 터치 스크롤 검토, 한글/초성 검색. 특히 게임 내 커맨드 메뉴 조작성 우선. |
| 즐겨찾기 | 찬성. 기본 커맨드 메뉴 조작을 방해하지 않는 별도 단일 입력/필터 검토. |
| 최근 사용 | 제외. |
| 분류 | 기존 amiibo 시리즈/형식(카드/피규어 등) 기반 폴더만 검토. 동숲 종족/성격 등 전용 분류 금지. 불명확하면 생략. |
| 호출 키 | L + 십자키 아래 + START 유지. 변경 UI 제외. |
| 업데이트 | 프로그램/DB 독립 버전, 둘 모두 Propeex/wumiibo GitHub 관리. upstream 자동 다운로드 금지. 사전 검증, 임시 파일, 실패 시 시도 직전 정상 버전 복구. |
| 상태 표시 | 검색한 게임/아미보 저장 완료 정도. 별도 자가진단 UI 제외. 개발자 로그 유지. |
| UI | 자신 있는 범위만 개선. 구형 3DS 성능/안정성 우선. |
| 한국어 DB | 공식 한국어 명칭 우선, 미확인 원문 보존 및 명시. 게임 ID/게임명/아미보 이름/형식 전수 재검토. |
| 기록 | 변경, 테스트, 미해결, 빌드 링크, 다음 작업을 GitHub에 계속 기록. |

## 베타4 실기 결과 (사용자 보고)
Helper 실행, 한국어 메뉴/제목/이미지, 튀동숲 479개, BIN 생성, 게임 내 메뉴 호출 및 실제 아미보 인식 성공. 이후 HOME/Homebrew 실행 먹통 보고, 재현 조건과 덤프는 아직 없음. wumiibo.cxi만 남은 비활성 상태를 0004013000004002.cxi로 복구하니 실제 인식 성공. 파일명 변경 시점 미확정.
CI 47528670345, 설치 artifact 15936685610, debug artifact 15936496575 (보존 기간 제한). stable-beta4는 소스 기준점; 설치 바이너리 별도 로컬 백업 권장.
베타1/2 크래시 분석은 first-hardware-crash.md. 베타3/4 CXI 실기 성공. 추가 CXI 기능은 별도 검증 필요.

## 정확한 SD 경로 (매번 안내)
- SD:/luma/sysmodules/0004013000004002.cxi 활성 모듈
- SD:/luma/sysmodules/wumiibo.cxi 비활성 파일; 두 파일 동시에 있을 때 덮어쓰기 금지
- SD:/3ds/wumiibohelper/wumiibohelper.3dsx 복구 앱
- SD:/3ds/wumiibo/gameids.json, amiibos.json 외부 DB 캐시, 없으면 romfs
- SD:/wumiibo/<16자리 Title ID>/*.bin 540바이트 저장 파일; 사용자 데이터 보존
- SD:/wumiibo.ini 선택 설정; 없으면 기본 단축키
- Rosalina L+DOWN+SELECT -> Process list -> wumiibo 확인

## 개발 순서
1. Beta5 안정성: worker 수명/스레드 경합, 명시적 켜기/끄기, 네트워크/GDB 초기화 제거. 첫 3DSX CI 성공(47537831291), 통합 베타5 CI 47538579676 전체 성공, 실기 미검증. 수동 생성 유지, CXI 코드 보존.
2. CIA: 기존 RSF/배너와 동일 ELF 사용. CI CIA 패키징 성공(47538579676), ctrtool Title ID 및 버전 확인. Title ID 0004000000DF1100(원본 Helper와 동일, 기존 CIA와 공존하지 않음), 시험 버전 0.5.0. 설치 실기 미검증. 업데이트/롤백 정책은 별도 단계.
3. 자동 등록: AutoRegister 모듈/초기 실행 연동 및 호스트 단위 테스트 및 통합 CI 통과(47538579676). ID(0x1DC) 기준, 하위 폴더 검색, 기존 파일 무수정, 신규/누락만 생성, 충돌 안전 이름 및 임시 파일 검증 후 rename. 수동 생성 대신 읽기 전용 목록. 구형 3DS 479개 일괄/재실행/전원 손실/기존 데이터 보존 실기 시험 필요.
4. 검색: 게임 내 페이지/가속/즐겨찾기/초성. Nintendo SWKBD 안전 호출 미검증, 필요 시 자체 입력. 분류 기존 amiibo 시리즈/형식 제한.
5. DB: 581/594 한국어 표시명, 13 미번역. 튀동숲 479/479 표시명(일부 파생). 46 게임 그룹/160 ID, 실기 일부. audit JSON 참조.
6. GitHub 업데이트: manifest/해시/HTTPS 검증, 프로그램/DB 분리, 전원 손실/실패 복구, 실기 검증 전 자동 배포 금지.
7. UI/회귀 테스트 후 정식 릴리스.

## 참고
[개발 이력](DEVELOPMENT_LOG.ko.md), [기존 한글화 자료](README.ko.md), [게임 ID](korean-game-id-audit.json), [게임 탐색 진단](title-discovery-diagnostics.md), [초기 크래시](first-hardware-crash.md), [미번역 목록](untranslated-amiibos.json), [동숲 검토](animal-crossing-review.json).

작은 단위 커밋, CI와 실기 결과 분리 기록. 정상 설치 덮어쓰기는 검증 후에만 안내.

[업데이트·게임 내 조작 설계 및 실기 검증 체크리스트](NEXT_FEATURES.ko.md)

## 현재 검증된 빌드
베타5 빌드 커밋 2c6f91b7294bcc15ccf2d5f40bfefa0f3739ec43, [Actions 47538579676](https://github.com/Propeex/wumiibo/actions/runs/47538579676), [설치 artifact 15940805597](https://github.com/Propeex/wumiibo/actions/runs/47538579676/artifacts/15940805597). CIA/3DSX/해시 확인 완료. 실기 미검증. CXI는 베타4와 바이트 동일. 우선 3DSX/CIA 자동등록 및 실행/종료를 사용자 실기로 검증하고, CXI 검색 기능과 GitHub 업데이트 등은 이후 검증 단계로 진행. 최신 데이터와 코드 상태를 추측하지 말고 이 문서 및 개발 이력 확인.
