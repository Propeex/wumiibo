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

## 추가 사용자 요구사항 (2026-12-06, 베타5 실기 테스트 중)
- 자동 아미보 등록 화면에 진행률 표시 추가: 진행 바, 퍼센트, 남은 예상 시간, 처리 수/전체 수(현재 게임 및 전체 게임), 현재 게임 이름. 기존 개발 순서를 유지하고 자동 등록 안정성 검증 후 개선한다.
- 게임/기존 파일 검색 단계와 실제 생성 단계를 구별하며, 총량 또는 속도를 아직 알 수 없을 때는 추정 중으로 표시. 완료된 기존 ID와 새 ID를 구분하며, 실패/취소를 성공으로 표시하지 않는다.
- 사용자 실기 관찰: 첫 자동 등록에 시간이 오래 걸리고 현재 화면에는 남은 작업량을 알 수 있는 정보가 부족함. 실제 소요 시간과 등록 성공 여부는 아직 미확인.

## 자동 등록 재실행 성능 (실기 피드백)
- 베타5 실기에서 사용자가 저장 완료 표시를 확인함. 재실행은 최초 등록보다 빠르지만 여전히 오래 걸린다고 보고. 정확한 시간, 파일 개수/중복 여부, HOME/START 및 게임 내 신규 BIN 인식은 미검증.
- 현재 AutoRegister::Scan은 매 실행마다 모든 하위 폴더를 순회하며 각 BIN에 stat/fopen/fread/fclose를 수행. 원래 요구사항인 '등록 완료 게임은 DB에 신규 아미보가 추가되지 않으면 등록 작업을 반복하지 않음'을 충족하기 위해 등록 완료 캐시/빠른 경로를 추가해야 함. 진행 표시와 함께 자동 등록 안정화 단계에서 처리. 캐시는 아직 미구현.

## 재실행 최적화 확정 (사용자 결정, 2026-12-06)
- 베타5 재실행 완료 확인. 최초보다 빠르지만 사용자가 여전히 너무 느리다고 보고. 정확한 소요시간과 중복/파일 무결성은 미확인.
- 일반 실행에서 SD카드 외부 수동 삭제/이동을 감지할 필요 없음. 등록 완료 캐시와 동일 게임 ID 집합이면 파일 본문 및 폴더 검사 없이 즉시 건너뜀. DB에 신규 ID가 추가되면 차분 등록. 캐시 누락/손상/등록 실패/취소는 안전 복구 경로.
- 파일 삭제/손상/누락 검사는 사용자가 명시적으로 실행할 때만 수행하는 아미보 파일 검사/누락 복구 기능으로 제한. 시작 시 자동 전수 검사 금지. 별도 시스템 자가진단 UI는 여전히 제외.

## 베타5 CIA 실기 검증 (2026-12-06)
- 사용자 보고 7/7 성공: 홈 화면 아이콘 표시, 독립 실행, 한글 출력, 설치 게임 인식, 아미보 저장 완료 표시, HOME 종료, 독립 앱 재실행. CIA 독립 실행 목표 실기 통과.
- 베타5 3DSX 최초 등록 및 재실행 완료도 보고됨. 홈브루 HOME/START 개별 종료 결과는 명시 확인되지 않음. 자동 생성 BIN의 실제 게임 인식 및 중복/데이터 무결성 검증이 남아 있음.
- 다음: 기존 베타4 CXI로 자동 등록된 신규 BIN 실제 인식 확인. 이후 등록 완료 캐시/수동 검사/진행률 단계. CIA 검증 성공은 업데이트·검색 등 미구현 기능의 검증을 뜻하지 않음.

## 베타6 개발 시작
- 사용자 보고: 베타5 게임 내 L+DOWN+START 메뉴 정상 호출. 신규 자동 생성 BIN을 실제 읽혔다는 보고는 아직 없음. CIA 7/7 실기 통과.
- 등록 완료 캐시/차분 등록 및 명시 검사 백엔드 코드 구현. CI 및 실기 검증 필요. 캐시 파일 SD:/wumiibo/<Title ID>/.kr-registry-v1. 정상 캐시가 있으면 BIN/폴더 검사 없음. 베타5에서 최초 마이그레이션 한 번 검사 필요.

## 베타6 UI 연동
- 등록 완료 캐시/차분 생성, 자동 등록 화면 진행률 바(현재 및 전체), 게임/처리 수, 기존/신규/실패, 경과 및 현재 게임 ETA(표본 부족 시 계산 중), 기존 파일 탐색은 총량을 모르므로 확인 개수 표시.
- 게임 목록 X 버튼: 선택 게임 아미보 파일 검사(읽기 전용). 검사 결과의 누락 수와 비정상 형식 수를 구별(손상 파일 자동 삭제/덮어쓰기 금지). A 명시 복구, B 돌아가기. 검사와 복구는 worker 수행. 캐시 유지, 수동 검사만으로 파일 수정 없음.
- CIA 버전 0.6.0(동일 Title ID), 3DSX 0.6.0-beta. CXI/DB 소스 변경 없음. 실기/CI 검증 전.

## 베타6 통합 빌드 성공 (실기 테스트 대기)
- 빌드 커밋 a638fcf0180fac3f45f0b43d6794a1ff9f8c691e, [CI 47541829799](https://github.com/Propeex/wumiibo/actions/runs/47541829799) 전체 통과. [설치 artifact 15942265808](https://github.com/Propeex/wumiibo/actions/runs/47541829799/artifacts/15942265808), debug 15942176055. ZIP 및 SHA256 직접 확인. CXI 해시 베타4/5와 동일, 교체 불필요.
- 베타6 최초 실행에서 베타5 생성 파일을 한 번 검사하고 완료 캐시 생성. 동일 DB 두 번째 실행은 BIN/폴더 스캔 없이 캐시만 읽음(게임 탐색/DB/아이콘 로딩 시간은 남음). 캐시 경로 SD:/wumiibo/<16자리 Title ID>/.kr-registry-v1. 수동 X 검사, A 누락 복구, B 돌아가기. 캐시 누락/손상/등록 중단 시 안전 스캔.
- 실기: FBI로 SD:/cias/wumiibohelper.cia 설치(기존 CIA 업데이트, 0.6.0). 복구용 SD:/3ds/wumiibohelper/wumiibohelper.3dsx 교체. SD:/luma/sysmodules/0004013000004002.cxi, SD:/3ds/wumiibo/ DB, SD:/wumiibo/ 기존 BIN 유지. 최초 검사/진행 표시, 두 번째 실행 속도, X 수동 검사 검증. 사용자 실기 보고 전까지 실기 성공으로 표기 금지. 게임 내 메뉴 호출은 베타5에서 확인; 신규 생성 BIN 실제 인식은 미확인.
- ETA는 현재 게임의 신규 처리 속도 기반이며 탐색 중은 계산 중 표시. 전체 퍼센트는 표시하지만 전체 남은 시간 예측은 아직 구현하지 않음. 단위 테스트 및 CI는 통과하였으나 구형 3DS UI/캐시 FAT 동작, 실제 속도 미검증.

## 베타6 CIA 실기 검증 (2026-12-06)
- 사용자 체크리스트 9/9 성공: CIA 설치/실행, 자동 등록 진행 바, 퍼센트, 처리 개수, 예상 남은 시간, 최초 실행 완료, 재실행 속도 개선, 게임 목록 X 수동 검사, 검사 결과 정상 출력.
- 앞으로 CIA를 주 실기 테스트 대상으로 사용(사용자 요청), 3DSX는 복구용으로 빌드 유지. 기존 CXI는 필요 시에만 교체.
- 최초/재실행 정확한 소요시간과 ETA 정확도, 실제 캐시의 I/O 수, 누락 파일 복구 A 및 신규 BIN의 게임 내 인식은 실기 별도 확인되지 않음. 호스트 단위 테스트 결과와 실기 보고 구분.
- 다음 단계: 게임 내 메뉴 조작/검색/즐겨찾기 및 기존 amiibo 분류 기반 설계, 독립 프로그램/DB GitHub 업데이트와 한국어 데이터 검수. 기존 승인 범위 유지.

## 통합 베타7 구현 상태 및 설치/검증 계획
- 사용자 요청: 기능별 중간 실기 테스트를 반복하지 말고 가능한 범위를 통합 빌드로 검증. stable-beta6 브랜치로 정상 상태 보존. master 무변경.
- CXI 목록: 10행 페이지, 방향키 가속, 터치 관성, SELECT 자체 초성/영문 검색, X 즐겨찾기/Y 필터, L 종류/시리즈 가상 분류. 기존 BIN 이동·복제·삭제 없음. 현재 폴더 기준 검색/필터, 폴더는 탐색 가능. 닌텐도 applet은 일시정지 게임에서 호출하지 않으며 CIA에서만 사용. 저장 경로 SD:/wumiibo/<Title ID>/.kr-favorites-0 및 -1.
- CIA 목록: native SWKBD SELECT, 초성/완성형/영문 검색, X 초기화, L 종류, R 시리즈, 터치 관성, 12행 페이지. 기존 자동 등록/수동 검사/캐시 유지.
- 데이터: database.json 스키마1 버전1, 46 그룹, 160 base ID, 594 고유 아미보, 581 한국어 표시명, 13 미확인 유지, 16 제목 override. 기존 KoreanNames.hpp는 검수 기준이며 runtime은 독립 DB 사용. 구형 SD:/3ds/wumiibo/gameids.json 및 amiibos.json은 더 이상 읽지 않음(삭제 불필요). DB 슬롯 SD:/3ds/wumiibo/update/db-0.slot, db-1.slot, 검증 후 비활성 슬롯에 쓰고 더 높은 유효 버전 로드. Word Puzzles by POWGI 호환 목록은 원본에서 빈 배열: 게임 DB에는 남기고 등록/표시하지 않음.
- 프로그램 업데이트: 본 앱의 TLS 다운로드/해시 검증/staging, 독립 Recovery CIA(0004000000DF1200)를 통해 이전 CIA/활성 또는 비활성 CXI/선택적 3DSX 백업, journal, AM 설치, 실패 복원 시도. exact backup 필요: SD:/cias/wumiibohelper.cia 및 SD:/cias/program-manifest.json을 남긴다. Recovery 앱 설치 경로 SD:/cias/wumiiborecovery.cia. 복구 경로 SD:/3ds/wumiibo/update/rollback/ 및 rollback.json. CXI 활성 파일 SD:/luma/sysmodules/0004013000004002.cxi, 비활성 wumiibo.cxi. SD:/3ds/wumiibohelper/wumiibohelper.3dsx는 선택적 복구용, 없으면 설치하지 않음.
- GitHub 채널 updates/program.json, updates/database.json은 0(게시된 버전 없음). 버전별 release asset과 CI 생성 manifest를 실기 검증 후 게시한다. 미검증 자동 설치 대상으로 게시하지 않음. TLS/AM/전원차단 및 실제 업데이트 성공/복원은 아직 실기 검증되지 않음. 정전 및 AM 다운그레이드 실패에는 수동 FBI 백업 설치 필요. 프로그램과 DB 업데이트는 독립.
- 기존 데이터와 UI 검증 기록을 보존하고, 실제 CI/실기 확인과 미확인 기능을 구별한다.

## 베타7 통합 실기 테스트 대기 (최종 CI 성공)
- 빌드 4fc5dc260ae112bbf1ba67613863b98dca29a30f / [CI 47545015686](https://github.com/Propeex/wumiibo/actions/runs/47545015686), 설치 artifact [15943262280](https://github.com/Propeex/wumiibo/actions/runs/47545015686/artifacts/15943262280), debug 15942643998. ZIP 77,911,404 bytes 및 SHA256 7개/두 release manifest 검증. ctrtool 주 CIA 0004000000DF1100, Recovery CIA 0004000000DF1200, 둘 다 0.7.0(v112).
- 기존 beta6 파일과 /wumiibo/ 백업 후 SD:/luma/sysmodules/0004013000004002.cxi 교체, SD:/cias/wumiibohelper.cia와 SD:/cias/wumiiborecovery.cia FBI 설치, SD:/cias/program-manifest.json 및 주 CIA 보존(Install CIA 선택, 삭제하지 않음). 3DSX는 필요 시 SD:/3ds/wumiibohelper/wumiibohelper.3dsx. 기존 BIN/캐시/DB 불필요 삭제 금지. 기존 파일명은 DB 이름 수정만으로 변경하지 않음. 재부팅.
- 통합 실기 체크: CIA 구동/한글/게임 및 기존 캐시/등록, 방향키/좌우/터치, SELECT 키보드 완성형 및 초성, 필터; 게임 내 L+DOWN+START/실제 amiibo 인식, 방향키/페이지/터치/SELECT 자체 초성 검색/L 분류/X 즐겨찾기/Y 필터/재실행 저장 유지. DB/프로그램 GitHub 확인(현재 버전 0 채널)/오프라인 실패 기존 유지, Recovery 실행 및 대기 없음. 실제 신규 릴리스 다운로드/설치/복구는 채널 미게시로 아직 검증할 수 없음. 기존 베타6 실기 통과, beta7 실기 미확인.

## 2026-12-06 — 베타7 단일 CIA 클린 실기 및 차기 설계 확정
- 사용자 보고: 36개 항목 중 성공 24, 실패 3, 미확인 9. 기본 9/10(ETA 실패), CIA 목록 6/10(관성/종류/시리즈/초기화 미확인), 게임 내 9/13(재인식 실패, 관성/분류/즐겨찾기 지속성 미확인), 업데이트 0/3(DB 실패 표기, 프로그램/오프라인 미확인). DB 업데이트는 사용자의 추가 설명상 '업데이트 없음' 확인만 했으며 실제 다운로드/설치 실패가 확인된 것은 아님. 채널 version 0이므로 새 버전 테스트는 보류. 즐겨찾기 재실행 지속성은 사용자 의도상 생략, 통과 처리하지 않음.
- 가장 중요한 결함: 튀어나와요 동물의 숲 amiibo 카메라에서 첫 선택 후 다음 읽기 절차에서도 이전 amiibo가 자동 인식됨. IPC StopTagScanning/Finalize/StopCommunication에서 parsed 상태와 이벤트를 초기화하지 않고, StartTagScanning과 GetTagState에서 이전 데이터를 다시 내보내는 코드가 존재. 실제 첫 읽기 자체는 된 것으로 보고됨. 3dbrew NFC:GetTagState/ResetTagScanState 및 게임 별 실제 호출 흐름을 기준으로 태그 세션 종료/재시작을 보완하고, 정상 쓰기 완료 전에 태그를 없애지 않음. 기존 BIN/UID 보존.
- UI 확정: 관성 스크롤 CIA/CXI 양쪽 삭제. 우측 가나다/ABC 인덱스 터치 이동(목록에 존재하는 초성/영문 그룹 기준; 좁은 화면에서 그룹을 나눠 표시). 게임 -> amiibo 시리즈 -> 해당 시리즈 목록의 가상 폴더 방식. 종류/시리즈 버튼 순환 및 타입 필터는 폐기. 기존 물리 BIN/UID 이동/복제 금지. 즐겨찾기 유지; 별도 폴더/보기에서 탐색. 호출 커맨드 그대로, 즉시 아미보 선택 목록으로 진입. 에뮬레이션 중지/UID 수동 변경 메뉴 제거, 파일명 확장자 .bin 및 내부 충돌용 접미사 숨김(실제 파일명 변경 금지).
- ETA: 현재 시간이 표본 갱신 사이에도 증가하는 계산 방식을 수정. 실제 작업 완료 시점 기반 평활화, 신규 쓰기/탐색 분리, 표본 부족 시 계산 중, 전체 진행률 및 경과 시간 유지. 실제 속도가 느려질 경우 추정치가 조정될 수 있으므로 가짜로 감소만 강제하지 않음.
- 배포 정책 확정: 상시 Recovery CIA(두 번째 홈 아이콘) 폐기, 주 CIA 1개만 설치. 별도 복구 3DSX는 선택. 주 앱에서 프로그램/DB 업데이트 관리, 프로그램 설치 전 이전 CIA 및 CXI 검증 백업. 안전한 자체 CIA 설치 방식/권한/실패 복원 실기 검증 전에는 프로그램 자동 설치 활성화 금지. 베타7 Recovery 방식은 최종 설계로 사용하지 않음.
- 다음 작업은 위 버그/UI/단일 CIA 개선을 묶어 통합 CI 검증하고 사용자에게 한 번의 체크리스트 제공. 13개 공식 명칭 미확인은 기존대로 유지. 이 커밋은 사용자 요구/결과 기록만 수행하며 새 수정 빌드를 배포하지 않음.

## 베타8 단일 CIA 배포 정책 (이전 Recovery CIA 설명보다 우선)
- 빌드 0.8.0(v128), 홈 화면 Wumiibo-KR 단일 CIA. wumiiborecovery.cia 생성 폐기. 별도 Title ID 0004000000DF1200을 신규 설치하지 않는다. 이전 시험용 Recovery CIA가 설치되어 있으면 본체 데이터 관리에서 해당 Recovery 앱만 삭제할 수 있다.
- DB 업데이트는 주 앱에 유지. GitHub 채널 version 0이면 배포 없음으로 명시. 프로그램 업데이트는 기존 CIA 실행 중 자체 덮어쓰기를 하지 않으며, 검증된 다운로드 준비만 한다. 선택적 SD:/3ds/wumiibohelper/wumiibohelper.3dsx를 Homebrew Launcher에서 실행하고 pending/journal이 있는 경우 복구/설치 모드에 진입. envIsHomebrew 및 실제 실행 title이 주 CIA가 아닌지 확인한다. HBL AM 권한 미확인, 실패 시 변경 전 중단 또는 기존 복원 시도. 이 흐름은 주 CIA 안에서 완료되는 완전 자동 설치는 아님. 기존 요구에 맞는 단일 CIA 완전 자동 업데이트는 미완성. 채널은 계속 비활성.
- 실행 중일 수 있는 선택적 복구 3DSX는 프로그램 설치 거래에서 자동 교체하지 않으며, 복구 도구 버전이 부족할 경우 수동 교체 필요. 이전 CIA/활성 또는 비활성 CXI 검증 백업 필수, SD:/cias/wumiibohelper.cia와 program-manifest.json 유지. 자동 복구를 보장하지 않음. 프로그램/DB 실제 다운로드/설치는 새 배포가 없는 상태에서는 실기 검증 불가.
- UI는 시리즈별 가상 폴더, 오른쪽 세로 한 열(한글 14개/A–M/N–Z+#) 전환, 선택 글자로 이동. 관성 없음. 게임 내 이름만 표시. 기존 실제 파일은 그대로 유지. NFC 태그 수명 수정 및 ETA 평활화 포함. CI 및 실기 검증 후 배포.

## 베타8 설치 단순화 — 수동 manifest 폐기
- 사용자 요청: SD:/cias/program-manifest.json 수동 복사/보관 불필요. 메인 앱 일반 실행 및 DB 업데이트에 원래 필요 없음. 프로그램 업데이트 전 현재 설치 TMD 버전을 확인하고 동일 버전 GitHub release의 program-manifest.json 및 이전 CIA를 SD:/3ds/wumiibo/update/program-<TMD버전>/에 자동 준비. 이전 CIA 설치 파일이 SD:/cias/wumiibohelper.cia에 남아 있으면 공개 해시 검증 후 재사용하고 없으면 GitHub에서 다운로드. 복구 정보나 이전 버전 asset이 없으면 설치 준비를 중단. 동일 버전 번호로 다른 빌드를 배포하지 않는 것이 전제이며 설치 콘텐츠 전체의 해시 대조는 아직 구현하지 않음. GitHub release에는 앞으로 program-manifest.json asset을 포함해야 함. 기존 수동 /cias manifest 요구 제거. 사용자는 CIA와 CXI만 복사, 3DSX는 선택. 새 버전 자동 설치 및 복구는 실제 릴리스/권한 검증 전 비활성.
- 세로 목차 실제 정렬은 한글 그룹 -> A-Z -> 기타, 게임 내 헤더가 목차와 겹치지 않게 제한, CIA에서 같은 목차를 누르고 있을 때 이미지 로딩 타이머 불필요 초기화 방지.

## 베타8 통합 CI 성공 — 실기 테스트 대기
- 빌드 a1e7909578fa928916ef3af5e6e1675cae025d1d / [CI 47549979308](https://github.com/Propeex/wumiibo/actions/runs/47549979308). 설치 [artifact 15945536565](https://github.com/Propeex/wumiibo/actions/runs/47549979308/artifacts/15945536565) 51,893,231 bytes, debug 15945586527. 한글/등록/ETA/세로 목차 및 이름/NFC 선택 수명/초성 검색/DB 검증, CXI/3DSX/단일 CIA 빌드 전체 통과. 다운로드 ZIP CRC, 6 SHA256 및 두 manifest 검증 성공. Recovery CIA 없음.
- SHA256 CXI a130ee98b2f3c4a4240e385073233f5c79b2e01b955078f2475ad8ee1562c02a; CIA 6222e208a90f4e33f61b76e6567b99812af0cb0f27c9ef4c28c50d7fd15515c1; 3DSX 7ae211a7b070bdb4907611e75af853d7acae1f76891242b9fe9505fa39634283. 버전 0.8.0(v128). 설치는 SD:/luma/sysmodules/0004013000004002.cxi, SD:/cias/wumiibohelper.cia를 교체하고 FBI 설치/재부팅. manifest 수동 복사 불필요, 기존 SD:/cias/program-manifest.json 제거 가능. SD:/cias/wumiibohelper.cia 설치 후 삭제해도 일반 사용에 문제 없음. 3DSX 선택, DB/manifest 배포 관리용.
- 실기 집중: (1) 첫 읽기 성공, 다음 읽기에는 이전 아미보 자동 인식 없음, 다른 아미보/동일 아미보 명시 선택, 메뉴 취소 후 읽기 대기, 게임 정상 복귀 (2) CIA/CXI 실제 시리즈 탐색/이름만 표시/우측 1열 한글/A–M/N–Z 터치/검색/즐겨찾기 (3) ETA 새로 등록할 때 안정성, (4) 단일 CIA와 재실행. 최초 시리즈 분류는 BIN을 읽어 지연 가능하며 동일 경로 메모리 캐시는 재부팅 시 사라짐. CI만 검증, 실기 미검증.
- 프로그램 및 DB 채널 여전히 미게시(버전0). 자동 manifest/이전 CIA 준비 구현했지만 실제 다운로드/복원/AM 권한 검증 안 됨. 선택적 HBL 복구 모드 방식으로 상시 두 번째 CIA를 없앴으나 단일 CIA 내 완전 자동 설치는 미완성. 배포/실기 결과 구분.
