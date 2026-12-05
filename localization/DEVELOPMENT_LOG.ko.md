# 개발 이력

## 2026-12-06 — 베타4 보존 및 베타5 안정성
- 베타4 실제 아미보 인식 성공 보고. stable-beta4 브랜치 61f6f21363b7e0bb2c2137ade0a03762f1013bf6.
- PROJECT.ko.md에 확정 명세 기록. 최근 사용/자가진단 UI/단축키 변경/동숲 전용 분류 제외.
- 코드 결함: WorkerThread의 지역 callback/인자 참조 캡처 및 수명 종료, 자기 handle 해제와 owner join 경합. Initial GPU text buffer 작업/렌더 스레드 경합. AmiiboSelection 작업 스레드 sprite sheet 해제와 렌더 경합. Toggle 진입만으로 rename, 실패 무시. 실제 먹통의 직접 원인은 아직 미확정.
- 변경: WorkerThread 소유권/값 캡처, Initial 메인 스레드 text, AmiiboSelection 메인 스레드 단일 이미지 및 생성, 좌우 14개 페이지/반복 버튼, Toggle 명시 A 변경/B 복귀/자동 재부팅 없음, 불필요한 네트워크/GDB/PM 초기화 제거, GPU/romfs 정리, Helper ELF/map 보존. CXI 소스 변경 없음.
- 검증: CI 및 실기 확인 전. 정상 베타4 파일 보존.
- 다음: CI, START/HOME/재실행 실기, CIA 패키징, 자동 등록/검색/DB/업데이트.

## 베타5 첫 빌드
- 커밋 48104df5bf97061a6a85d0451d4f0022b6f75afb.
- CI 47537831291: 데이터 검사, CXI/3DSX 빌드 및 업로드 성공. 설치 artifact 15940107673, debug artifact 15940003116. 실기 검증 없음.

## CIA 패키징 개발
- 기존 원본 CIA RSF/배너 및 아이콘을 재사용해 동일 Helper ELF를 CIA로 패키징하도록 CI 추가.
- Title ID 0004000000DF1100 유지(원본 CIA와 동시 설치 불가, 중복 방지). 0.5.0 버전. 3DSX는 유지. 홈 화면 표시 및 HOME/START 종료는 실기 검증 전.
- 도구 버전 bannertool 1.2.3 / 3dstool 1.2.6 고정, CIA 정보/파일 SHA256 기록. CIA 빌드 결과는 후속 기록 확인.

## 자동 등록 구현 (개발 중)
- AutoRegister.hpp/.cpp: 540-byte decrypted BIN ID(0x1DC) 기준 하위 폴더까지 검색. 이름 수정/중복/기존 UID를 보존. 동일 이름 다른 ID면 식별 접미사; 임시 파일 exclusive 생성, close/재읽기 검증 후 rename. 읽기 오류는 전체 빈 폴더로 취급하지 않는다. 실패 시 기존 BIN 무수정. 취소 가능.
- Initial에서 설치된 호환 게임 자동 등록; 게임 목록 저장 완료/등록 수 표기. 기존 수동 A 생성 제거, 읽기 전용 목록 유지(검증용). 전체 479개가 현재 CXI 512 슬롯 내에 있으나 사용자 중복 파일/추가 DB는 이후 폴더 분류 및 상한 개선 필요.
- scripts/test_registry.cpp로 호스트 CI: ID 중복, 이름 충돌, 기존 UID 및 원본 바이트, 하위 폴더/이름 변경, 증분 등록, 재실행, 취소, 잘못된 ID 검증.
- 실제 FAT SD의 파일 처리/중단 시 복구 및 GUI 반응은 실기 미검증. 기존 정상 베타4 CXI는 변경하지 않는다.

## CIA packaging failure and correction
- Run 47538057196: CXI and 3DSX built successfully, CIA stage failed because bannertool 1.2.3 needs GLIBC 2.38 / GLIBCXX 3.4.32, unavailable in devkitARM container. No install artifact from that run. Exact helper debug artifact 15940626148.
- Move CIA packaging to Ubuntu host, reuse pinned makerom/ctrtool copied from container and exact compiled ELF/SMDH/ROMFS; no recompilation. CI must confirm package.

## 자동 등록 빌드 및 CIA 검증 단계 수정
- 47538336617: 호스트 자동 등록 단위 테스트 및 3DSX 컴파일 성공. 이전 컨테이너 bannertool 문제로 CIA 실패.
- 47538421058: 호스트 단위 테스트/3DSX/CXI 컴파일 및 Ubuntu host의 bannertool/3dstool/makerom 실행, CIA 파일 생성 성공(파일 크기 test 통과). Docker가 만든 debug-symbols 디렉터리 root 소유라 ctrtool 정보 파일 리다이렉션 단계 Permission denied. CIA 업로드 및 ctrtool 검증 미완료.
- 출력 두 디렉터리의 소유권을 GitHub Actions runner로 복구한 뒤 패키징을 진행하도록 변경. 다음 CI에서 전체 검증.

## 베타5 통합 CI 성공 — 실기 테스트 대기
- 빌드 커밋 2c6f91b7294bcc15ccf2d5f40bfefa0f3739ec43; CI 47538579676 전체 성공(호스트 자동등록 테스트, 한글 데이터 검사, CXI/3DSX 컴파일, CIA 생성 및 ctrtool 검사, artifact 업로드).
- 설치 artifact 15940805597: https://github.com/Propeex/wumiibo/actions/runs/47538579676/artifacts/15940805597
- 진단 artifact 15940441726: https://github.com/Propeex/wumiibo/actions/runs/47538579676/artifacts/15940441726
- ZIP 무결성과 3개 바이너리 SHA256 모두 실제 검증. CIA Title ID 0004000000DF1100, TMD version 0.5.0(v80), 1 content. CIA 실기 설치 미검증.
- 베타4 실기 성공 CXI와 이번 CXI는 SHA256이 완전히 동일(4676def1c5f1cb1c5748e714d85d4e45c1a04a2f5491564297e03367593efda7). CXI 교체 불필요.
- Helper 3DSX SHA256 9680f200040c9137a986c3e19120629684a07b3f6b3c47ee5cbb4a599405792f
- CIA SHA256 36ba0fdc3e6ecf815a659d7fea164c4f31917f61a4cc22f490c6aff4ab260590
- 다음 실기: 기존 /wumiibo/ 백업, 새 3DSX로 자동등록/재실행/START 및 HOME 검증, CIA 독립 실행. 기존 CXI 보존. 다음 기능 계획 NEXT_FEATURES.ko.md. 프로그램/DB GitHub 업데이트, 즐겨찾기/검색/폴더 분류, DB 전수 검수는 아직 구현/완료 전.

## 2026-12-06 — 자동 등록 진행 표시 추가 요청
- 사용자 베타5 실기 테스트 중 자동 등록이 오래 걸리나 남은 작업량을 확인할 수 없다고 보고. 자동 등록 완료 여부/정확한 소요 시간은 미확인.
- 진행 바, 퍼센트, 예상 남은 시간 추가를 확정 명세에 반영. 상세 설계 NEXT_FEATURES.ko.md 참조. 기존 개발 순서 유지. 이번 커밋은 문서만 변경하며 코드/빌드/배포는 변경하지 않음.

## 2026-12-06 — 자동 등록 실기 결과 및 재실행 성능
- 사용자: 최초 실행 후 저장 완료 표시 확인. 재실행이 최초보다 빠르지만 여전히 오래 걸림. 진행도 없음 문제 재확인. 실제 중복/바이트 보존 여부, START/HOME, CIA, 신규 BIN 게임 인식 결과는 아직 확인되지 않음.
- 소스 확인: Initial.cpp는 매 시작 호환 게임마다 RegisterGameAmiibos 호출. AutoRegister.cpp Scan은 전체 폴더와 모든 BIN을 stat 및 파일 열기/읽기/닫기로 검사. 등록 완료 캐시가 없어 신규 생성이 없더라도 SD I/O 반복. 사용자의 기존 요구사항에 맞추어 완료 캐시, 게임별 ID 집합 변경 감지 및 빠른 건너뛰기를 추가할 필요가 있음.
- PROJECT.ko.md 및 NEXT_FEATURES.ko.md에 최적화와 검증 조건 추가. 이번 커밋은 문서만 변경, 현재 실기 테스트 빌드는 유지.

## 2026-12-06 — 재실행 정책 확정
- 사용자 베타5 재실행 완료 확인. 최초보다 빠르나 여전히 느림. 외부 SD카드 수동 삭제 자동 감지는 제외하고, 필요시 사용자가 직접 검사하는 기능으로 요청.
- 동일 완료 ID 집합에서 디렉터리 및 BIN 검사 없는 빠른 경로, 신규 ID 차분 등록, 수동 아미보 파일 검사/누락 복구 정책을 PROJECT/NEXT_FEATURES에 기록. 이번 변경은 문서뿐이며 구현 및 실기 검증 전. HOME/START 종료, CIA 독립 실행 및 자동 생성 BIN 게임 내 인식은 별도 확인 필요.

## 2026-12-06 — 베타5 CIA 실기 통과
- 사용자 체크리스트 7/7 성공: 홈 아이콘, 독립 실행, 한글 출력, 게임 검색, 저장 완료, HOME 종료, 독립 앱 재실행. 기존 정상 CXI 유지.
- 자동 생성 BIN 실제 인식 및 데이터 무결성은 미확인, 3DSX HOME/START 개별 결과 미확인. 다음 실기 검증 후 완료 캐시/진행 표시 개선. 문서만 변경.

## 2026-12-06 — Beta 6 registry backend
- 사용자 게임 내 커맨드 메뉴 호출 정상 확인; 실제 신규 BIN 읽기 결과는 미확인.
- 버전/타이틀/정렬 ID/체크섬 캐시, 기존 완료 ID만 신뢰하는 차분, 파일 생성 전 캐시 무효화, 성공 후 검증한 임시 캐시 rename. 중단 시 다음 실행 안전 검사. 명시 검사 백엔드는 읽기 전용, forceScan 복구는 기존 BIN 보호. 캐시가 SD 외부 변경을 자동 검출하지 않음(사용자 결정).
- PC 단위 테스트 확장: 캐시 hit 시 scan 0, 이름만 수정, 신규 ID, 외부 삭제 무시/수동 검사/복구, 캐시 손상, 차분 중단 후 중복 방지. CI/실기 아직 미검증. 다음: 진행 UI 및 수동 검사 화면 연동.

## 베타6 진행 UI 및 수동 검사
- RegistryProgressView: worker가 잠금으로 스냅샷 전달, main C2D 렌더. 150ms UI 갱신 제한, 두 진행 바, 신규/기존/실패, 경과, 현재 게임 ETA(신규 쓰기 표본 기반). 탐색 중에는 알 수 없는 총량 대신 확인 개수.
- RegistryCheck 상태 추가, GameSelection X로 명시 검사, 결과 확인 후 A 누락 복구, B 취소/복귀. 형식 검사 수준이며 암호화 원본/다른 형식은 비정상으로 집계, 임의 삭제 금지. 캐시 hit 상태 표시, 일반 시작 검사 없음.
- CIA/3DSX 버전 0.6.0. 베타5 1회 마이그레이션 검사 필요. CI/실기 미검증.

## 베타6 통합 CI 성공
- 빌드 a638fcf0180fac3f45f0b43d6794a1ff9f8c691e / run 47541829799: 데이터 검사, 확장 registry 호스트 테스트, CXI/3DSX 컴파일, CIA 패키징, artifact 성공.
- 설치 artifact 15942265808 (50609857 bytes) https://github.com/Propeex/wumiibo/actions/runs/47541829799/artifacts/15942265808 ; debug 15942176055.
- ZIP CRC 및 SHA256 직접 확인: CXI 4676def1c5f1cb1c5748e714d85d4e45c1a04a2f5491564297e03367593efda7 (베타4/5 동일), 3DSX ca7e34cab7468086d0377be2efe16f25b1587778d22ae1ef065f71e89ef81111, CIA a1fbbd531a97d5f1ed698b14b5fcffbed3985f900a338e439c01e08934f4381c.
- 호스트 검사 통과: 동일 DB/이름 변경/외부 삭제 후 cacheHit 및 scanned=0, 추가 ID만 생성, 명시 검사로 누락 발견/복구, 캐시 손상 안전 스캔, 중단 후 재개 중복 방지. 실기 미확인.
- 테스트: 기존 CXI/DB/BIN 보존, CIA 교체 및 3DSX 복구용 교체. 첫 실행 마이그레이션 검사 진행도, 두 번째 실행 속도, 게임 목록 X 검사와 A 명시 복구, 실제 신규 BIN 인식. 전체 ETA는 아직 미구현, 현재 게임 ETA만 표시.

## 2026-12-06 — 베타6 CIA 실기 9/9 통과
- 사용자 보고 전 항목 성공: CIA 설치/실행, 진행률 바/퍼센트/처리 개수/ETA 표시, 최초 등록 완료, 재실행 속도 개선, X 수동 검사, 결과 표시. 사용자가 CIA 중심 테스트에 동의, 3DSX는 복구용 유지.
- 누락 복구 실제 실행, 정량 속도/ETA 정확도, 자동 생성 BIN 실제 인식은 미확인. CI 단위 테스트로 검증한 부분과 구별. 기존 CXI 동일.
- 이후 개발은 NEXT_FEATURES.ko.md 및 PROJECT.ko.md 기준. 이번 커밋은 기록만 변경.

## 통합 개발 — 게임 내 목록 조작 (CI/실기 전)
- stable-beta6 브랜치 a638fcf0180fac3f45f0b43d6794a1ff9f8c691e 보존. 사용자 요청에 따라 중간 실기 테스트를 묶어 통합 검증 예정.
- DirectoryLister: 방향키 300ms 후 반복 및 가속, 좌우 10개 페이지(두 줄 안내를 위해 11에서 10으로), SELECT 초성/영문 자체 입력, X 즐겨찾기 등록/해제, Y 현재 폴더 즐겨찾기 필터, L 종류/시리즈 가상 필터, 터치 드래그/관성 샘플링. 분류와 즐겨찾기는 명시 시 파일 ID를 읽으며 기존 BIN을 이동/복제하지 않음. 폴더는 항상 탐색 가능. 현재 폴더 한정 필터; 게임 일시정지 중 닌텐도 키보드 applet 호출 안 함. 즐겨찾기는 게임 루트 .kr-favorites-0/1 교대 저장, 체크섬/읽기 검증. 루트 /wumiibo fallback 저장 제한. 터치 입력 및 구형 3DS 메모리/실기 미검증.
- KoreanSearch.h: 완성형/초성 혼합 및 ASCII case-insensitive 부분 문자열 비교, 호스트 테스트. AmiiboFile: 정확한 540바이트/읽기 수 확인, 두 marker 검사 OR 수정. 기존 CXI와 달라지므로 최종 통합 실기 검증 필수.

## 통합 개발 — CIA 목록 조작성
- AmiiboSelection을 검색/종류(L)/시리즈(R) 필터 및 SELECT 닌텐도 SWKBD 검색, X 초기화, B 복귀, 12행 페이지/반복키/터치 관성 스크롤로 교체. 결과 없음에서도 두 화면 렌더링 유지. 이미지 교체는 스크롤 정지 후 디바운스, C3D sync 후 해제. 한국어 입력 제공 여부는 본체 SWKBD 언어에 의존하며 실기 검증 전. 게임 내 자체 초성 입력과 구분.
- GameSelection 동시 키 입력 인덱스 범위 검증 및 반복키, 버전 0.7.0 CIA. CI 및 실제 구형 3DS 성능 미확인.

## 통합 개발 — DB 묶음 및 GitHub 업데이트 기반
- database.json 스키마 1 버전 1: 46 게임 그룹/160 ID 및 594 amiibo ID, 581 한국어 표시명, 기존 확인된 한국어 게임 제목 16개. 기존 미검증 13개는 영어 유지. SMDH fallback 및 16개 제목 override를 적용. 기존 개별 SD JSON 캐시 대신 번들/검증된 DB 슬롯 사용(구형 캐시는 삭제하지 않지만 읽지 않음).
- 독립 DB GitHub 채널(버전 0, 아직 공개 릴리스 없음), TLS 검증/CA bundle, 제한 다운로드/해시/스키마 검증, 비활성 슬롯 쓰기 후 활성 선택(높은 유효 버전), 기존 슬롯 유지. 프로그램 업데이트는 버전별 검증 staging 및 pending 준비까지만 이 커밋에 포함. 실기/CI 미확인.

## 통합 개발 — 업데이트 설치/복구 화면
- MainMenu 프로그램/DB 업데이트 분리, 명시 A로 다운로드 시작/B 취소, 메인 스레드 렌더링. 0.7.0 복구 CIA(Title ID 0004000000DF1200, 기존 주 앱 0004000000DF1100과 별개) 생성. 프로그램 설치는 복구 앱의 실제 실행 Title ID 확인 후에만 진행.
- 현재 설치 CIA의 버전/TitleID/manifest 해시 일치한 패키지 필수. 초기에는 SD:/cias/wumiibohelper.cia 및 program-manifest.json 유지, 이후 설치 버전별 staging에 보존. 활성/비활성 CXI 및 선택적 기존 3DSX 백업. 검증 백업+체크섬 journal 작성 후 교체/AM 설치. 오류 시 기존 파일/버전 복구 시도, 실패 시 journal/백업 유지. 전원 차단/AM 다운그레이드 실패 또는 설치 앱 자체 실행 불가 시 수동 FBI 복구 필요; 완전 롤백 보장 아님. 아직 CI/실기 전.
- CI candidate manifests 생성. GitHub 채널 version 0 유지(미검증 빌드 자동 배포하지 않음). 프로그램/DB 각각 versioned release 관리. 복구 CIA 최초 설치 필요. Native applet 언어/네트워크/TLS/AM 권한 실기 검증 필수.

## 통합 개발 — 검증 보완
- 47544254549는 소스 컴파일 전 GNU Unifont 외부 서버 연결 timeout으로 실패. 폰트 다운로드 재시도 및 CI cache 추가. DB 검증 C++ 코드를 분리하고 실제 bundle/불량 schema/중복 TitleID/잘못된 ID/잘린 JSON 호스트 테스트 추가. TLS 옵션 실패 시 연결하지 않고 채널 redirect 비허용, 호환 버전 필수. CIA 설치 시도 마커를 기록해 이전 버전 복구에서도 정확한 이전 CIA 재설치 시도(AM 실패 가능성은 남음).

## 통합 CI 오류 수정 및 문서화
- 47544498984: 프로그램/DB 업데이트 및 Recovery CIA 최초 통합 빌드 성공. 후속 47544661200: 호스트 DB 검증이 원본 word-puzzles-by-powgi의 빈 배열을 거부하여 실패. 빈 호환 배열 허용하되 해당 게임 등록/표시는 제외하는 기존 동작 유지. 보안 미검증 원본 upstream DownloadManager 제거. 배포/복구 절차 UPDATES.ko.md 작성. 이후 CI 확인 필요.

## 즐겨찾기 속도 보완
- 즐겨찾기 ID와 경로 힌트(32-bit hash)를 함께 저장, 일반 목록 별표 및 Y 필터에서 매번 모든 BIN을 열지 않도록 변경. 후보 파일만 실제 ID 확인. 외부 파일명 변경은 자동 검출하지 않으므로 힌트가 오래되면 사용자가 해당 항목을 다시 설정해야 함. 분류 필터 최초 ID 읽기에는 16개 간격 진행 개수 표시. 저장 포맷 magic v2(베타7 실기 배포 전 변경). CI/실기 검증 필요.

## 베타7 통합 CI 전체 성공 (실기 미확인)
- 47545015686 commit 4fc5dc260ae112bbf1ba67613863b98dca29a30f; 한글 데이터, 자동등록 host, 초성 검색 host, 실제 DB 스키마와 불량 DB host, CXI/3DSX/두 CIA 컴파일 및 업로드 성공. 설치 15943262280 / debug 15942643998.
- ZIP testzip 성공, SHA256SUMS.txt의 전 파일 해시 일치 및 2 manifest의 size/hash 일치. ctrtool 주 0004000000DF1100 / recovery 0004000000DF1200, 각각 v112(0.7.0) content 1.
- CXI 75d310878430b079211ed0c9619ab380f285a2fcce6e4c2afc4b2f88c99d3eae; 3DSX daf49c65d1e987c7aa2463098df44804007e755a412b6f9ff30d44910e6b6943; CIA 48ec3370d7f71177caaf1f2645d229362b7345c05423dd8acc3bbc64b09ad1c0; Recovery CIA f0a57c32438e0a6007f4f0e30e3544186d2538e8e3ee46e6a4b0843fac30e7b3; DB 1545c8e39976dbed08c00ac981952563f8d49b96cf39a55efb9321c9903099bf.
- 신규 CXI 교체 필수. 실기 통합 시험 전 공개 업데이트 채널 비활성. TLS/AM 실제 기기 호환 및 실패 시 정확한 복원 검증 전. 외부 파일명을 변경한 즐겨찾기 힌트는 자동 복구하지 않음. 기존 BIN 이름은 DB 이름 수정 시 변경하지 않음. 미확인 공식 한국어 상품명 13개 유지.

## 2026-12-06 — 베타7 단일 CIA 클린 실기 및 차기 설계 확정
- 사용자 보고: 36개 항목 중 성공 24, 실패 3, 미확인 9. 기본 9/10(ETA 실패), CIA 목록 6/10(관성/종류/시리즈/초기화 미확인), 게임 내 9/13(재인식 실패, 관성/분류/즐겨찾기 지속성 미확인), 업데이트 0/3(DB 실패 표기, 프로그램/오프라인 미확인). DB 업데이트는 사용자의 추가 설명상 '업데이트 없음' 확인만 했으며 실제 다운로드/설치 실패가 확인된 것은 아님. 채널 version 0이므로 새 버전 테스트는 보류. 즐겨찾기 재실행 지속성은 사용자 의도상 생략, 통과 처리하지 않음.
- 가장 중요한 결함: 튀어나와요 동물의 숲 amiibo 카메라에서 첫 선택 후 다음 읽기 절차에서도 이전 amiibo가 자동 인식됨. IPC StopTagScanning/Finalize/StopCommunication에서 parsed 상태와 이벤트를 초기화하지 않고, StartTagScanning과 GetTagState에서 이전 데이터를 다시 내보내는 코드가 존재. 실제 첫 읽기 자체는 된 것으로 보고됨. 3dbrew NFC:GetTagState/ResetTagScanState 및 게임 별 실제 호출 흐름을 기준으로 태그 세션 종료/재시작을 보완하고, 정상 쓰기 완료 전에 태그를 없애지 않음. 기존 BIN/UID 보존.
- UI 확정: 관성 스크롤 CIA/CXI 양쪽 삭제. 우측 가나다/ABC 인덱스 터치 이동(목록에 존재하는 초성/영문 그룹 기준; 좁은 화면에서 그룹을 나눠 표시). 게임 -> amiibo 시리즈 -> 해당 시리즈 목록의 가상 폴더 방식. 종류/시리즈 버튼 순환 및 타입 필터는 폐기. 기존 물리 BIN/UID 이동/복제 금지. 즐겨찾기 유지; 별도 폴더/보기에서 탐색. 호출 커맨드 그대로, 즉시 아미보 선택 목록으로 진입. 에뮬레이션 중지/UID 수동 변경 메뉴 제거, 파일명 확장자 .bin 및 내부 충돌용 접미사 숨김(실제 파일명 변경 금지).
- ETA: 현재 시간이 표본 갱신 사이에도 증가하는 계산 방식을 수정. 실제 작업 완료 시점 기반 평활화, 신규 쓰기/탐색 분리, 표본 부족 시 계산 중, 전체 진행률 및 경과 시간 유지. 실제 속도가 느려질 경우 추정치가 조정될 수 있으므로 가짜로 감소만 강제하지 않음.
- 배포 정책 확정: 상시 Recovery CIA(두 번째 홈 아이콘) 폐기, 주 CIA 1개만 설치. 별도 복구 3DSX는 선택. 주 앱에서 프로그램/DB 업데이트 관리, 프로그램 설치 전 이전 CIA 및 CXI 검증 백업. 안전한 자체 CIA 설치 방식/권한/실패 복원 실기 검증 전에는 프로그램 자동 설치 활성화 금지. 베타7 Recovery 방식은 최종 설계로 사용하지 않음.
- 다음 작업은 위 버그/UI/단일 CIA 개선을 묶어 통합 CI 검증하고 사용자에게 한 번의 체크리스트 제공. 13개 공식 명칭 미확인은 기존대로 유지. 이 커밋은 사용자 요구/결과 기록만 수행하며 새 수정 빌드를 배포하지 않음.

## 베타8 개발 — NFC 세션 수명 및 커맨드 간소화
- ScanLifecycle: 사용자가 선택한 태그는 한 번만 알림, 다음 스캔/Stop/Finalize/Reset/IPC 세션 종료에서 이전 태그 제거. 기존 4초 비활성 OutOfRange 신호는 한 번만 전달하고 명시적 세션 종료까지 쓰기 데이터 보존. 구형 event thread가 게임의 in-range event를 직접 소비하는 무한 wait 제거. 정상 API 흐름과 쓰기 지속성은 실기 검증 필요. 3dbrew NFC:GetTagState 및 ResetTagScanState 참조(Reset은 원래 코드 OutOfRange 동작을 유지하며 선택을 해제, 게임별 차이 검증 필요).
- LightLock으로 NFC IPC/태그 선택/이벤트 처리 보호. 파일 탐색 경로와 실제 선택한 BIN 쓰기 경로 분리. 유효한 태그 없이 데이터/쓰기 IPC 호출 시 에러, appdata 길이 체크, 새 태그 파싱 시 이전 구조 초기화. 직접 아미보 목록 진입, 기존 중지/UID 변경 메뉴 제거. 호출 단축키 유지. 호스트 selection lifecycle 테스트 추가; CIA/CXI 통합 배포 전 CI 및 실기 필요.

## 베타8 개발 — ETA 수정 및 NFC 종료 경계 보완
- StopTagScanning에서도 반드시 EndScan 호출. ResetTagScanState는 기존 OutOfRange 의미 유지하되 현재 세션 최종 쓰기용 데이터 보존, 다음 Start/Stop에서 이전 선택 소비. 초기화 구조 요청 0x19는 태그 guard에서 제외. 실기별 호출 순서 확인 필요.
- RegistrationEta: 렌더링 프레임의 경과 시간으로 처리 속도를 계속 재계산하던 방식 제거, 완료 개수 증가 시점의 측정값만 EWMA로 평활화. 표시 시에는 해당 표본으로부터 경과를 차감, 작업이 실제 완료되기 전 0초 표시 안 함. 표본 3개 이상 후 표시. 실제 쓰기 속도 변화 시 ETA가 다시 증가할 수 있으며 정확한 시간 보장하지 않음. 호스트 ETA 테스트 추가.

## 베타8 — 게임 내 시리즈 폴더 및 세로 목차
- 사용자 요청으로 목차는 오른쪽 한 열만 사용. 320×240 화면의 13픽셀 간격, 한글 14개 그룹(쌍자음은 기본 자음 그룹), A–M/N–Z 전환 3페이지, 기타 #. 상단 터치로 전환, 글자 터치 또는 인덱스 내 이동만 반응하며 관성 스크롤 제거.
- 커맨드 진입 시 시리즈 가상 폴더 목록(즐겨찾기 포함), A 열기/B 복귀. 타입 버튼 필터 제거. 파일 이름에서 .bin 및 자동생성 충돌용 16hex 접미사만 숨기고 실제 경로 유지. 기존 BIN을 옮기지 않음. 최초 분류 시 BIN ID 확인, 같은 경로 재진입은 메모리 내 이름 해시/ID 재사용. 외부 파일 수동 교체는 재부팅/다른 폴더 진입 전까지 인덱스가 낡을 수 있음. 호스트 인덱스 테스트 추가. CI/실기 미확인.

## 베타8 — CIA 시리즈 탐색 및 세로 인덱스
- CIA 게임별 목록에서 종류/시리즈 순환 버튼 폐기, A 시리즈 폴더 진입/B 시리즈 목록 복귀. DB ID 기준 실제 보유 그룹만 표시. 닌텐도 키보드 검색 유지, X 검색 초기화. 이름 목록 우측 40px 한 열 가나다/A–M/N–Z 인덱스, 상단 전환, 비어 있는 그룹 비활성 색, 직접 터치 이동만 사용. 관성/드래그 목록 스크롤 제거. 기존 BIN 이동 없음. CI 및 실기 검증 필요.

## 베타8 단일 CIA 배포 정책 (이전 Recovery CIA 설명보다 우선)
- 빌드 0.8.0(v128), 홈 화면 Wumiibo-KR 단일 CIA. wumiiborecovery.cia 생성 폐기. 별도 Title ID 0004000000DF1200을 신규 설치하지 않는다. 이전 시험용 Recovery CIA가 설치되어 있으면 본체 데이터 관리에서 해당 Recovery 앱만 삭제할 수 있다.
- DB 업데이트는 주 앱에 유지. GitHub 채널 version 0이면 배포 없음으로 명시. 프로그램 업데이트는 기존 CIA 실행 중 자체 덮어쓰기를 하지 않으며, 검증된 다운로드 준비만 한다. 선택적 SD:/3ds/wumiibohelper/wumiibohelper.3dsx를 Homebrew Launcher에서 실행하고 pending/journal이 있는 경우 복구/설치 모드에 진입. envIsHomebrew 및 실제 실행 title이 주 CIA가 아닌지 확인한다. HBL AM 권한 미확인, 실패 시 변경 전 중단 또는 기존 복원 시도. 이 흐름은 주 CIA 안에서 완료되는 완전 자동 설치는 아님. 기존 요구에 맞는 단일 CIA 완전 자동 업데이트는 미완성. 채널은 계속 비활성.
- 실행 중일 수 있는 선택적 복구 3DSX는 프로그램 설치 거래에서 자동 교체하지 않으며, 복구 도구 버전이 부족할 경우 수동 교체 필요. 이전 CIA/활성 또는 비활성 CXI 검증 백업 필수, SD:/cias/wumiibohelper.cia와 program-manifest.json 유지. 자동 복구를 보장하지 않음. 프로그램/DB 실제 다운로드/설치는 새 배포가 없는 상태에서는 실기 검증 불가.
- UI는 시리즈별 가상 폴더, 오른쪽 세로 한 열(한글 14개/A–M/N–Z+#) 전환, 선택 글자로 이동. 관성 없음. 게임 내 이름만 표시. 기존 실제 파일은 그대로 유지. NFC 태그 수명 수정 및 ETA 평활화 포함. CI 및 실기 검증 후 배포.

- CI 47549704317: 복구 안내 번역 중 C++ 식별자 IsRecovery까지 바뀐 컴파일 오류. 식별자 복원. 호스트 테스트 전부 통과했으며 수정 후 재빌드.

## 베타8 설치 단순화 — 수동 manifest 폐기
- 사용자 요청: SD:/cias/program-manifest.json 수동 복사/보관 불필요. 메인 앱 일반 실행 및 DB 업데이트에 원래 필요 없음. 프로그램 업데이트 전 현재 설치 TMD 버전을 확인하고 동일 버전 GitHub release의 program-manifest.json 및 이전 CIA를 SD:/3ds/wumiibo/update/program-<TMD버전>/에 자동 준비. 이전 CIA 설치 파일이 SD:/cias/wumiibohelper.cia에 남아 있으면 공개 해시 검증 후 재사용하고 없으면 GitHub에서 다운로드. 복구 정보나 이전 버전 asset이 없으면 설치 준비를 중단. 동일 버전 번호로 다른 빌드를 배포하지 않는 것이 전제이며 설치 콘텐츠 전체의 해시 대조는 아직 구현하지 않음. GitHub release에는 앞으로 program-manifest.json asset을 포함해야 함. 기존 수동 /cias manifest 요구 제거. 사용자는 CIA와 CXI만 복사, 3DSX는 선택. 새 버전 자동 설치 및 복구는 실제 릴리스/권한 검증 전 비활성.
- 세로 목차 실제 정렬은 한글 그룹 -> A-Z -> 기타, 게임 내 헤더가 목차와 겹치지 않게 제한, CIA에서 같은 목차를 누르고 있을 때 이미지 로딩 타이머 불필요 초기화 방지.

## 베타8 통합 CI 성공 — 실기 테스트 대기
- 빌드 a1e7909578fa928916ef3af5e6e1675cae025d1d / [CI 47549979308](https://github.com/Propeex/wumiibo/actions/runs/47549979308). 설치 [artifact 15945536565](https://github.com/Propeex/wumiibo/actions/runs/47549979308/artifacts/15945536565) 51,893,231 bytes, debug 15945586527. 한글/등록/ETA/세로 목차 및 이름/NFC 선택 수명/초성 검색/DB 검증, CXI/3DSX/단일 CIA 빌드 전체 통과. 다운로드 ZIP CRC, 6 SHA256 및 두 manifest 검증 성공. Recovery CIA 없음.
- SHA256 CXI a130ee98b2f3c4a4240e385073233f5c79b2e01b955078f2475ad8ee1562c02a; CIA 6222e208a90f4e33f61b76e6567b99812af0cb0f27c9ef4c28c50d7fd15515c1; 3DSX 7ae211a7b070bdb4907611e75af853d7acae1f76891242b9fe9505fa39634283. 버전 0.8.0(v128). 설치는 SD:/luma/sysmodules/0004013000004002.cxi, SD:/cias/wumiibohelper.cia를 교체하고 FBI 설치/재부팅. manifest 수동 복사 불필요, 기존 SD:/cias/program-manifest.json 제거 가능. SD:/cias/wumiibohelper.cia 설치 후 삭제해도 일반 사용에 문제 없음. 3DSX 선택, DB/manifest 배포 관리용.
- 실기 집중: (1) 첫 읽기 성공, 다음 읽기에는 이전 아미보 자동 인식 없음, 다른 아미보/동일 아미보 명시 선택, 메뉴 취소 후 읽기 대기, 게임 정상 복귀 (2) CIA/CXI 실제 시리즈 탐색/이름만 표시/우측 1열 한글/A–M/N–Z 터치/검색/즐겨찾기 (3) ETA 새로 등록할 때 안정성, (4) 단일 CIA와 재실행. 최초 시리즈 분류는 BIN을 읽어 지연 가능하며 동일 경로 메모리 캐시는 재부팅 시 사라짐. CI만 검증, 실기 미검증.
- 프로그램 및 DB 채널 여전히 미게시(버전0). 자동 manifest/이전 CIA 준비 구현했지만 실제 다운로드/복원/AM 권한 검증 안 됨. 선택적 HBL 복구 모드 방식으로 상시 두 번째 CIA를 없앴으나 단일 CIA 내 완전 자동 설치는 미완성. 배포/실기 결과 구분.

## 업데이트 우선 실기 테스트 — 사용자 요청
- UI 검증보다 실제 업데이트 검증이 시급하다는 피드백. 기존 version 0 채널에서 최신으로 표시되던 문제는 배포 데이터 부재였음. 실제 다운로드 가능하도록 테스트 prerelease만 명시적으로 준비한다. 일반 CI 자동 배포 금지 유지.
- 최초 정상 배포 기준은 이미 생성한 베타8 CIA 0.8.0(v128), artifact 15945536565 / run 47549979308. 동일 버전 재빌드 금지. 그 정확한 파일을 program-v128에 게시하고, 새 시험 버전 0.8.1(v129)/DB v2(내용 동일, 버전만 증가)를 만들어 program-v129/database-v2에 게시한다. 모든 release asset 재다운로드 비교 후에만 채널 전환. GitHub Actions permissions/게시 성공 여부는 CI 확인 필요.
- 베타7에서는 DB v2 업데이트만 직접 시험 가능; 프로그램 v129는 min_recovery 128로 인해 베타7에서 설치 거부. 베타8은 프로그램 다운로드/검증/이전 패키지 자동 준비까지, 실제 설치는 선택적 3DSX(HBL) 경유 구조. 단일 CIA 내 자체 설치 및 실패 자동 복구는 미완성, 실기 확인 전 안전하다고 단정하지 않는다. 새 테스트 빌드에는 UI 변경 없음.

## 업데이트 테스트 릴리스 게시 권한 오류 (2026-12-06)
- CI 47550765366 (10f64afb90e422030037720c0b459bdab49b69ad): 빌드, 자동등록/ETA/목차/NFC/검색/DB 단위테스트 및 CIA 0.8.1(v129), DB v2 artifact 15945737692 정상. 게시 작업 145769985741에서 v128 원본 및 v129 후보의 SHA256/manifest 검증 모두 통과. GitHub Releases API POST가 HTTP 403 Resource not accessible by integration을 반환. job 로그상 GITHUB_TOKEN Contents: write 및 Actions: read 명시되었으나 거부됨. Releases API 조회 결과 릴리스 0개. 채널 두 파일은 version0 유지, 실제 업데이트 아직 불가능.
- 일반 CI에서 게시 작업을 분리하여 .github/workflows/publish-update-test.yml에 고정된 원본 128 및 후보129 artifact를 재사용하는 재시도 워크플로 생성. 별도 사용자 승인 범위의 GitHub repository secret WUMIIBO_RELEASE_TOKEN(해당 repo Contents read/write, Actions read)이 없으면 변경 없이 중단. 사용자가 GitHub UI에서 직접 설정하며 토큰 값은 대화에 공유하지 않음. 새 토큰으로도 권한 오류가 나면 수동 release 필요. 이전 베타7에서 DB 업데이트만 가능하며 베타8→8.0.1 프로그램은 다운로드 후 선택적 HBL 설치, 단일 CIA 자체 설치/복원 미완성.

## 2026-12-06 — 베타8 0.8.0 실기 결과 (16/18 통과)
- 사용자 보고 기본 2/2: 본체/단일 CIA 정상, ETA 개선. CIA 목록 5/5: 시리즈 폴더/복귀, 가나다 및 영문 목차 전환/이동, 검색, 관성 제거 모두 정상. 게임 내 4/6: 시리즈 폴더, 확장자 없는 이름, 즐겨찾기 추가/해제, 초성 검색 정상. 직접 시리즈 진입 및 우측 목차 실패. 한글 목차 깨짐 사진은 후속 제공 예정, 아직 확인하지 않음.
- 핵심 NFC 5/5 통과: 첫 선택 인식, 다음 읽기에 이전 자동 인식 없음, 다른 아미보/동일 아미보 명시 선택 인식, 메뉴 취소 후 게임 정상. 이 정상 상태와 원본 beta8 artifact 15945536565 보존. 다른 게임 모든 NFC 쓰기 동작까지 검증되었다는 의미는 아님.
- 게임 첫 호출 지연은 source/DirectoryLister.cpp IndexEntries()에서 목록 내 BIN을 직접 열어 ID를 읽는 설계가 원인 후보로 확인됨. 메모리 캐시만 존재. 사용자 요구: 게임 도중 분류 작업 금지. 개선 방향: CIA 최초 등록/DB 변경에 따른 신규 생성/명시 수동 검사 시 실제 파일 경로와 ID/시리즈를 담은 검증된 영속 목록을 자동 작성하고, CXI는 목록을 읽어서 바로 시리즈 폴더 표시. 일반 CIA 재실행 시 기존 유효 캐시 재사용, 대량 BIN 재검사 금지. 기존 사용자 BIN/UID 변경 금지. 인덱스 부재/손상 시 게임 내 대량 스캔 대신 기존 파일의 제한적 평면 탐색 또는 CIA 실행 안내. 경로 및 포맷은 구현 시 확정. 사용자의 수동 인덱스 복사 요구 없음.
- 목차 화면 깨짐은 첨부 이미지 확인 후 정확한 증상과 렌더링 수정 결정. 현재 사진 대기 상태이며 이 커밋은 기록만 변경. 새 테스트 빌드는 아직 없음. 업데이트 실제 배포/복원 검증이 최우선이라는 기존 요구 유지; 0.8.1/DB v2 배포 권한 403 문제 별도 미해결.

## 0.8.2 — 단일 CIA 자체 업데이트 설치 경로 (실기 검증 전)
- 사용자 요청으로 업데이트 최우선. 베타8 NFC 및 UI 코드는 이 커밋에서 건드리지 않음. 기존 0.8.0/0.8.1 릴리스 후보는 동일 버전 재빌드/게시 금지.
- FBI source/fbi/action/installcias.c의 자체 업데이트 예외 참고: 실행 중인 자기 TitleID를 AM_DeleteTitle/AM_DeleteTicket로 지우지 않고 AM_StartCiaInstall/AM_FinishCiaInstall 사용. 우리 코드는 SD의 고정 TitleID 0004000000DF1100만 허용, APT 실행 ID 및 매체 확인. 기존 CIA/CXI 백업+검증 journal 후 모듈 교체/설치. 파일 전체 SHA256, 설치 스트림 SHA256/길이, SD 여유 공간, AM 결과 및 설치 버전 재검증. Finish 직전에 commit marker 작성. 권한/버전/백업 실패 시 설치하지 않음.
- 프로그램 메뉴 A 다운로드/검증, 다시 A 설치 명시 확인. 설치 작업 동안 HOME/START/B 및 슬립 방지, 완료 후 B 종료 및 본체 재부팅. 신규 CIA의 정상 초기화 후 후보 버전/모듈 일치 확인 시에만 journal 완료 처리. 미완료 journal은 다음 실행 시 복구 화면; 오류 발생 즉시 rollback 시도. 이전 백업 파일 보존. 실패 복원 AM 다운그레이드 가능성/실제 장치 권한/전원 중단/부팅 실패는 호스트 테스트만으로 보장하지 못함. 새 실행 파일 자체가 구동 불가하면 선택적 3DSX/FBI 수동 복구 필요. 임의로 기존 title/ticket 삭제하지 않음.
- ProgramTransaction.hpp 및 scripts/test_update_transaction.cpp: 백업/모듈/설치/검증 단계별 실패와 복원 실패, 다음 부팅 승인 조건 호스트 테스트. 실제 AM/FS는 별개 실기 검증 필요.
- 0.8.2(v130) 최초 자체 설치 지원 기준은 0.8.3 이상의 별도 release를 통해 시험해야 함. 기존 beta8(0.8.0)에서 자체 설치를 실행할 수 있는 것으로 오해하지 않도록 기록. GitHub Releases 403 미해결, 채널 미활성. 기존 DB v2 업데이트 후보는 그대로. 전체 프로그램 자체 업데이트 성공은 실기/배포 성공 전 선언 금지.

## 자체 업데이트 실기 테스트 기준/대상
- 0.8.2(v130) CI [47552245387](https://github.com/Propeex/wumiibo/actions/runs/47552245387) 모든 호스트/빌드/패키지 검사 통과. 커밋 688d1e0fd98ed007bd105ba1c425b0b116713283, 설치 artifact 15945917988, debug 15946460709. 이 정확한 파일을 자체 업데이트 최초 기준으로 보존. 기존 0.8.0은 다운로드 준비만 지원하므로 자체 설치 구현이 있는 0.8.2를 한 번 수동 설치해야 함.
- 0.8.3(v131) 시험 후보는 프로그램 버전만 상승하고 DB v3을 내장(동일 데이터, 독립 업데이트 검증용 번호 증가), min_recovery=130. 0.8.2에서 DB v2→v3을 먼저 시험한 뒤 프로그램 130→131을 시험한다. NFC/UI 변경 없음. 기존 0.8.0 실기 통과 기준/파일과 분리. 새 CI 확인 필요.
- GitHub 릴리스 권한 403 및 secret 미설정은 남아 있음. 배포 채널을 실제로 올리기 전 프로그램/DB 다운로드 가능하다고 안내하지 않음.

## 업데이트 게시 재시도 대상 교체
- 자체 설치 코드가 들어간 최초 기준 0.8.2 / 시험 대상 0.8.3을 게시하도록 기존 명시적 release workflow 수정. 0.8.2 artifact는 47552245387, 0.8.3은 47552436980에서 가져온다. DB v3은 0.8.3의 검증된 database.json. 프로그램 v130/v131 및 DB v3 파일을 각각 게시·재다운로드 비교한 이후에만 두 channel을 갱신한다. 비밀값이 없는 경우 중단하며, GitHub가 이전 GITHUB_TOKEN 요청을 거부한 상태이므로 사용자 직접 저장소 secret 설정이 필요. 이 커밋은 일반 빌드를 시작할 수 있으나 기존 버전의 재빌드 결과를 릴리스 파일로 사용하지 않는다.

## 2026-12-06 — PAT 등록 후 재시도 결과
- 사용자 WUMIIBO_RELEASE_TOKEN 등록 완료. 기존 게시 workflow 47552497465 attempt 2: secret 확인/checkout/130·131 artifact 다운로드 및 SHA256·manifest 전부 성공. POST releases API가 HTTP 403 Resource not accessible by personal access token을 반환. 릴리스 목록은 비어 있고 프로그램/DB 채널은 활성화하지 않음. 토큰 권한을 무작정 확대하지 않고 웹 UI 수동 게시로 전환. 정확한 원본 artifact 15945917988(v130/DB2), 15946287222(v131/DB3). 사용자가 program-v130, program-v131, database-v3 prerelease에 정확한 파일을 업로드하면 공개 URL과 manifest를 확인한 후 기존 채널 파일 2개를 커넥터로 갱신. 새 빌드 불필요. 실제 기기 테스트는 0.8.2 한 번 수동 설치 이후 DB2→3, 프로그램130→131 순서. 원본 0.8.0 정상 NFC 보존. PAT 값을 요청하거나 로그에 노출하지 않음.


## 0.8.4 개발 — CIA 영속 시리즈 인덱스 (CI/실기 미검증)
- 0.8.2→0.8.3 테스트 릴리스는 아직 0개이며 채널 version 0 유지. 기존 정확한 v130/v131 artifact를 변경하거나 재빌드하지 않는다. 현재 GitHub 연결에는 릴리스 생성/바이너리 첨부 기능이 없어 수동 게시 필요. 다음 개발 작업은 별도 버전 132로 진행.
- SeriesCatalog.h: 게임 루트별 .kr-series-v1, 타이틀 ID/고정 크기 UTF-8 파일명/ID/체크섬 검증. CIA 최초 등록/기존 캐시 마이그레이션/수동 복구에서 생성, 기존 유효 캐시 재사용, DB 신규 등록 때는 추가된 항목만 반영. 게임 중 CXI는 목록 파일만 청크 단위로 읽고 분류용 BIN 대량 읽기를 제거. 최대 511개 루트 파일을 기록하며 초과/외부 변경/하위 폴더/미등록 파일 및 손상/부재 목록은 기타 파일에서 탐색 가능. 외부 변경은 명시 검사/복구 전까지 자동 추적하지 않음. 즐겨찾기 토글 시에는 선택한 파일만 다시 읽음. 기존 BIN/UID/NFC 코드 변경 없음.
- 호스트 등록 테스트에 인덱스 형식/체크섬/손상 재생성 및 빠른 재실행 검사 추가. 구형 기기 메모리/목차 렌더링 및 실제 시리즈 탐색은 미검증. 목차 깨짐은 사진 확인 후 별도 수정.


## 2026-12-06 — 업데이트 테스트 자동 배포 성공
- 사용자가 PAT의 Workflows 권한을 수정한 후 [게시 CI 47554369232](https://github.com/Propeex/wumiibo/actions/runs/47554369232) 성공. 두 원본 artifact SHA256 및 manifest 검증, 3개 prerelease 생성, 10개 release asset 재다운로드 및 원본 byte 비교, 채널 활성화 push까지 전부 완료. 원인은 Workflows 권한 부족으로 추정되며 권한 수정 후 성공 확인.
- [program-v130](https://github.com/Propeex/wumiibo/releases/tag/program-v130), [program-v131](https://github.com/Propeex/wumiibo/releases/tag/program-v131), [database-v3](https://github.com/Propeex/wumiibo/releases/tag/database-v3). 채널 활성 커밋 d02bd0a3635833f250c185d29f285cf4057a7142, program 131 / DB 3. 공개 asset 크기/해시와 채널 manifest 일치. 실기 미검증 시험 배포이며 안정 릴리스 아님.
- 실기 순서: 기존 SD 백업 후 v130 CIA/CXI를 수동 설치하고 재부팅, DB 2→3 확인/재실행 확인, 프로그램 업데이트 A 다운로드 및 검증→A 설치→B 종료→본체 재부팅→v0.8.3-beta 및 정상 실행 확인. 오류 시 메시지 기록, 기존 백업 보존, 전원 차단 강제 시험 금지. 롤백 성공은 아직 미확인. 기존 DB v3가 이미 설치된 기기는 DB 신규 업데이트 시험을 별도로 구분.
- 0.8.4 분류 인덱스 커밋 57b2c3189ecdb3562461841fe20815d8f4617c90의 [CI 47553952928](https://github.com/Propeex/wumiibo/actions/runs/47553952928) 전 단계 성공. v132는 별도 개발 후보로 보존하고 업데이트 채널을 132로 올리지 않음. 게임 내 한글 목차 및 실제 인덱스 성능은 실기 미확인. 원본 master 변경 없음.


## 0.8.5 — 업데이트 진행량 및 ETA (실기 미확인)
- 사용자 실기 보고: v130 설치/본체 및 앱 정상 실행, 프로그램 업데이트 메뉴 진입 성공. 이전 CIA 복구 파일 준비가 오래 걸려 진행량/남은 시간 요청. 실제 프로그램/DB 업데이트 완료 여부는 아직 보고되지 않음.
- 다운로드, 기존/복구 CIA SHA256 검증, 복사, 준비 파일 검증, 백업 및 CIA 설치에 단계별 바이트/퍼센트/예상 남은 시간/경과 시간 표시. 750ms 갱신 제한, 완료량 표본 EWMA, 표본 부족/5초 진행 정체 시 계산 중/처리 대기 표시. 전체 ETA가 아닌 현재 단계 예상치. 파일별 크기 확인 및 기존 검증/롤백 안전 절차 유지. ETA 호스트 테스트 추가. 실제 3DS 네트워크/SD 성능과 표시 검증 필요.
- 기존 v132 빌드를 덮어쓰지 않고 0.8.5(v133) 후보로 변경. 공개 테스트 채널 v131/DB3 유지, 현재 사용자 업데이트 거래에 영향 없음.


## 0.8.6 — 이전 CIA 준비 시간 최적화 (실기 미확인)
- 사용자 보고: v130의 이전 CIA 복구 준비가 장시간 지속. 정확한 경과 시간/SD 파일 유무/실제 멈춘 원인은 미확인. 기존 v130은 정상 복구 CIA 재사용 시 원본 SHA256, 복사, 복사본 SHA256, rename 후 재검사로 약 5회 파일 크기만큼 입출력 발생 가능. 네트워크 fallback의 경우 개별 다운로드 timeout 300초.
- 0.8.6: 64KiB heap 버퍼(할당 실패 시 4KiB)로 순차 복사/해시, 기존 파일의 크기를 먼저 확인. 원본을 임시 파일로 복사한 뒤 실제 SD 파일을 공개 SHA256과 대조하여 복사 전 별도 원본 해시 생략. 검증된 동일 디렉터리 임시 파일 rename 뒤 크기 확인으로 중복 해시 제거. 약 5회→3회 파일 크기 입출력(기존 정상 CIA 재사용 조건). 설치 직전 Snapshot의 독립 검증, 백업 읽기 검증, journal, AM 설치 스트림 해시 및 롤백 조건은 유지. 준비 단계의 읽기/복사/검증에 취소 확인 추가. 현재 진행 중인 v130은 변경하지 않음. 실제 속도 향상 및 취소 반응은 실기 측정 필요.
- v133 후보와 같은 버전 재빌드 금지, v134 별도 후보. 공개 테스트 채널 v131/DB3 유지.


## 0.8.7 — 대용량 다운로드 오류 진단 및 실기 결과
- 사용자 보고: 0.8.2 프로그램 업데이트는 이전 CIA 준비 약 5분 이상 후 실패, 기존 프로그램 유지 문구. DB 업데이트 v2→v3 완료 및 빠른 처리 보고. DB 연결 경로 정상 동작을 시사하나 대용량 timeout/로컬 CIA 누락·해시/SD 문제의 정확한 원인은 미확인. AM 설치 및 롤백 미시험.
- 4MiB 초과 다운로드에만 최대 1800초 적용(기존 300초), 연결 15초/저속 64B/s 25초 중단 정책 유지. 이전 CIA/후보 파일 다운로드 실패에 CURL/HTTP/수신량, 로컬 파일 크기/검증 및 SD 실패 단계 표시. 실패 진단을 /3ds/wumiibo/update/last-error.txt에도 기록. 무결성 및 기존 프로그램 유지 조건 변경 없음. 기존 v134 후보와 구분하여 v135. 채널 v131 및 DB3 유지, 실기 전 추가 배포 금지.


## 0.8.8 — 삭제된 CIA 환경을 기본으로 한 재시도 가능 업데이트 기준판
- 사용자는 FBI CIA 설치 후 원본 삭제가 정상 사용 방식임을 확인. 기존 0.8.2에서는 복구 CIA 다운로드 실패, DB3 성공. 다음 수동 기준판은 v136, 공개 업데이트 채널은 기존 v131 유지(실기 검증 전 자동 전환 금지).
- 버전별 .part 파일을 보존하여 다음 시도에서 HTTPS Range 이어받기. 206 및 정확한 Content-Range 시작/끝/전체 크기 확인 후에만 이어쓰기, 완성된 실제 SD 파일의 SHA256 및 크기 재검증. 서버가 Range를 무시하면 partial 삭제 후 다음 시도 처음부터, 실패 원인과 수신량 표시. 로컬 CIA 복사와 partial 다운로드 파일 분리.
- 실제 트랜잭션 대상 CIA/CXI만 내려받아 설치 준비 검증. 선택적 복구용 3DSX는 릴리스에 유지하되 자체 업데이트에서 다운로드/교체하지 않음. 공개 manifest 세 파일 규격 및 기존 복구/백업 안전장치 유지. 기존 다운로드량 약 87MB→58MB(이전 CIA 없는 최초 업데이트), 이후 이전 CIA가 준비된 경우 약 29MB. 새 기준판의 실기 미검증, 이어받기 및 설치 성공/롤백 확인 필요.


## 0.8.9 — 마지막 수동 기준판 이후 인터넷 업데이트 검증
- v136(0.8.8)은 수동 설치용 기준판, v137(0.8.9)은 실제 인터넷 자체 업데이트 대상. 기존 v136의 정확한 CI run 47555937531 / commit 8ff36422d0c8f4de48aac7c34f80c1d66da38909 를 사용하며 재빌드하지 않음. v137은 이어받기 시작 오프셋을 속도 계산에서 제외하고 처리 속도 KB/s 표시, host ETA 테스트 추가. v137 manifest min_recovery=136으로 이전 실패 버전의 무리한 설치 방지.
- 두 정확한 빌드 모두 성공 후에만 program-v136, program-v137 prerelease 게시, 원본/manifest/공개 파일 재다운로드 비교, 프로그램 채널 137 갱신. DB 채널 v3 그대로. 실기 설치 및 롤백 성공은 아직 미검증. CIA 삭제를 기본으로 시험하며 이전 버전 파일을 남기거나 manifest를 SD에 복사할 필요 없음.


## 2026-12-06 — v136/v137 이어받기 시험 배포 완료
- 기준판 CI [47555937531](https://github.com/Propeex/wumiibo/actions/runs/47555937531), 대상판 CI [47556098271](https://github.com/Propeex/wumiibo/actions/runs/47556098271), [게시 CI 47556098333](https://github.com/Propeex/wumiibo/actions/runs/47556098333) 전부 success. 원본 SHA256/manifest 및 공개 URL 8개 asset byte 비교 완료. [program-v136](https://github.com/Propeex/wumiibo/releases/tag/program-v136), [program-v137](https://github.com/Propeex/wumiibo/releases/tag/program-v137) 공개 prerelease. 프로그램 채널 137/min_recovery 136, DB 채널 3 유지, 활성 커밋 6bd0c62d0cff4264766095f37f78768b26555fb3. master 변경 없음.
- 사용자 실기 순서: SD 백업, v136 CIA/CXI만 한 번 수동 설치, FBI Install and delete CIA 허용, 재부팅 후 프로그램 업데이트 A 다운로드·검증→A 설치→B 종료 및 본체 재부팅→0.8.9-beta 및 게임 정상 작동 확인. 실패하면 오류 문구와 last-error.txt 기록, B 취소 및 재시도 시 partial 재사용. 전원 강제 차단 금지. 자체 설치 성공/롤백/이어받기 실기 검증 전 안정판으로 표기 금지.


## 0.9.0 통합 개선 — 사용자 0.8.9 자체 설치 성공 보고
- 실기에서 v136→v137 인터넷 자체 설치 및 0.8.9 표시 성공. 실제 롤백/이어받기 검증은 별도 미확인. 다음 버전은 수동 설치 없이 소용량 CIA/CXI 업데이트를 목표로 한다.
- 827개 t3x(27,303,755 bytes)를 프로그램 패키지에서 제외. CI에서 실제 공개 v137 CIA의 고정 SHA256 검증 및 각 이미지의 정확한 바이트 오프셋/크기/SHA256 카탈로그 생성. 기존 program-137 CIA(또는 rollback CIA)에서 첫 실행 시 SD 이미지 자동 추출, 원본 삭제 없음, 네트워크 사용 없음. 원본이 없는 경우 명시적 프로그램/DB 업데이트에서 누락 이미지만 다운로드. 이미지 manifest 및 검증 영수증(크기/수정시각/기대 해시), 이미지 SD 경로 /3ds/wumiibo/images. 동일 크기/수정시각 외부 변조는 캐시 한계. 앱 시작 시 반복 전체 검사 없음. 이미지 목록 경로와 파일명 엄격 검증. CIA 크기 CI 상한 3MB, 실제 수치는 빌드 결과 확인. v144 TMD(0.9.0) 및 min_recovery=137.
- 게임 내 시리즈가 하나로 확인되면 직접 목록으로 진입, B로 기존 즐겨찾기/시리즈 선택 복귀. 영속 인덱스 경로 매칭 이진 탐색, 미등록 항목 즐겨찾기 힌트 보조, 수동 검사 시 BIN/UID 변경 없이 파생 목록 갱신. 목차 작은 글꼴에서 가로 16픽셀 유지, 축소 행 합성으로 가는 획 유실 방지, R 버튼 목차 페이지 전환 보조. 사진이 없어 실제 깨짐 원인 및 터치 문제는 실기 재확인 필요. NFC 세션은 변경하지 않음. 채널 137 유지, CI 및 실제 배포 검증 후 전환.

- 0.9.0 첫 CI 47558665206 호스트 테스트 모두 통과, Docker의 Git 소유권 검사에서 이미지 카탈로그 생성 전에 실패. 해당 checkout만 safe.directory 지정, 미게시 v144 빌드 재검증. 기존 채널 유지, 성공한 정확한 CI만 게시.


## 2026-12-06 — 0.9.0 통합 경량판 게시 완료
- 사용자 원칙: 용량 자체를 무조건 줄이기보다 이미 보유한 정상 리소스를 재사용하고 필요한 것만 전송한다. 이미지 표시 기능 및 기존 아미보 BIN/UID/즐겨찾기 유지. 사용자 v137 자체 설치 및 버전 표시 성공 보고.
- 최종 CI [47558832970](https://github.com/Propeex/wumiibo/actions/runs/47558832970), 게시 [47558832978](https://github.com/Propeex/wumiibo/actions/runs/47558832978) 성공. 정확한 소스 cbbdecf2a7676e71b26853d33a557c9aa31c6b49. [program-v144](https://github.com/Propeex/wumiibo/releases/tag/program-v144), [images-v1](https://github.com/Propeex/wumiibo/releases/tag/images-v1) prerelease, 채널 144/min_recovery 137, images v1, DB3 유지. 채널 커밋 3861c957f674c150af8c126e714795f8d8cca361. 원본 및 공개 다운로드 파일 바이트 검증 완료.
- CIA 1,672,128 bytes, CXI 144,384 bytes, 선택적 3DSX 2,199,968 bytes, images.tsv 83,316 bytes. v137의 저장된 CIA 재사용 조건에서 자체 업데이트 새 파일 총 1,816,512 bytes(소량 manifest 제외). v144 첫 실행에서 기존 CIA의 827개 이미지를 SD에 추출/검증하는 로컬 I/O가 필요하며 네트워크 전송은 불필요. 저장된 CIA 삭제/손상 시 대용량 복구 다운로드가 발생할 수 있다. 이미지 누락 시 명시적 프로그램/DB 업데이트로 복구. 추출 및 실제 게임 UI/롤백은 실기 미검증. 사용자에게 수동 설치 요구하지 않음. 기존 v137, v136 릴리스 보존.


## 0.9.1 — 구형 기기 반복 I/O 최적화
- 사용자 v144 설치 성공, 이미지 확인 장시간 보고. 아미보 기능은 만족, NFC/UI 변경 요구 없음. 새 기능보다 불필요한 SD/네트워크 작업 제거 우선.
- 이미지: 일반 시작 기존 migration marker 재사용. 명시 업데이트에서 1회 디렉터리 순회로 유효한 t3x 이름/개수 확인. 동일 카탈로그+정상 전체 이름은 827개 개별 stat/open/hash 및 영수증 재기록 0회. 최초 v145 확인은 기존 v144 영수증 해시와 이름만 대조, 누락/변경/미검증만 검증·추출·다운로드. 같은 개수라도 이름 불일치 감지, 여분 이미지 보존. 동일 이름 내부 손상은 자동 검사 대상 아님(사용자 승인 빠른 정책). 동일 카탈로그는 번들에서 사용하므로 images.tsv 재다운로드 0, 이미지 v1/DB3 채널 유지. 채널 확인 실패 시 이미지 덮어쓰기 금지, 첫 네트워크 이미지 오류 뒤 반복 연결 중지. 완료 마커는 전부 성공 시 기록.
- CIA: 기존 캐시 크기 확인 후 실제 복구 백업 복사본의 SHA256/타이틀 확인으로 설치 전 무결성 확보(준비 단계와 백업 전 원본 중복 검사 삭제). 실패 시 원본 검사 및 손상본만 제거하여 재시도 시 복구 다운로드. 이미 검증된 복사본에 다시 전체 해시하지 않고 저널 저장, 정상 부팅 시 저널/대상 모듈 검증만; 실제 롤백 시 전체 백업 검증 유지. 설치 스트림 SHA256 및 AM commit 전 검증 유지, 설치 직전 별도 동일 CIA 읽기 삭제. 모듈 교체는 검증된 임시 파일 rename 후 크기 확인, 부팅 때 활성 파일 SHA256 확인. 동일 CXI는 다운로드 대신 로컬 검증 재사용. v144에서 v145로 처음 설치할 때는 v144 업데이터가 동작하므로 새 최적화는 v145 실행 이후 적용. 실제 시간/롤백 실기 미확인.
- 고정 용량 제한은 제거하고 실제 필요한 데이터 기준으로 판단. v145 min_recovery=144. CI에서는 기존 이미지 카탈로그 고정 SHA256과 827개 소스 파일 해시 일치 검증. 호스트 테스트에 이름/개수 비교 사례 추가. 원본 master/NFC/아미보 BIN/UID/즐겨찾기 변경 없음.


## 0.9.1 최적화 시험 배포 완료
- 최종 [CI 47560006887](https://github.com/Propeex/wumiibo/actions/runs/47560006887), [게시 47560006718](https://github.com/Propeex/wumiibo/actions/runs/47560006718) 성공. 프로그램 채널 145/min_recovery 144, CIA 1,672,128 bytes SHA256 e8b62ad85bd4e3f7c82ce5fde485d4f591f511108a0631c0a19fcfd5f3ba864c. CXI v144와 SHA256 동일(fc5b9bb4ec0736dab7e2df03835492e05c17f194e272a3ecad76ab9c2bd0ee1a). 이미지 v1/DB3 변경 없음. 실기 미검증.
- 사용자 0.9.0 이미지 확인 중 400개 이후 약 5초/개 보고. 초기 추출/재검증/다운로드 중 어느 경로인지는 아직 미확인. v144에서 v145 설치하는 동안에는 기존 v144 검사 로직이 계속 사용됨. 새 최적화는 v145 실행 이후 적용. 다음 실기에서는 같은 카탈로그에서 디렉터리 목록 1회 및 개별 검사 0회인지, 신규/누락만 처리하는지 확인. 설치 진행 중 전원 차단 금지.
