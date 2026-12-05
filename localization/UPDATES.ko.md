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
