# 개발 이력

## 2026-12-06 — 베타4 보존 및 베타5 안정성
- 베타4 실제 아미보 인식 성공 보고. stable-beta4 브랜치 61f6f21363b7e0bb2c2137ade0a03762f1013bf6.
- PROJECT.ko.md에 확정 명세 기록. 최근 사용/자가진단 UI/단축키 변경/동숲 전용 분류 제외.
- 코드 결함: WorkerThread의 지역 callback/인자 참조 캡처 및 수명 종료, 자기 handle 해제와 owner join 경합. Initial GPU text buffer 작업/렌더 스레드 경합. AmiiboSelection 작업 스레드 sprite sheet 해제와 렌더 경합. Toggle 진입만으로 rename, 실패 무시. 실제 먹통의 직접 원인은 아직 미확정.
- 변경: WorkerThread 소유권/값 캡처, Initial 메인 스레드 text, AmiiboSelection 메인 스레드 단일 이미지 및 생성, 좌우 14개 페이지/반복 버튼, Toggle 명시 A 변경/B 복귀/자동 재부팅 없음, 불필요한 네트워크/GDB/PM 초기화 제거, GPU/romfs 정리, Helper ELF/map 보존. CXI 소스 변경 없음.
- 검증: CI 및 실기 확인 전. 정상 베타4 파일 보존.
- 다음: CI, START/HOME/재실행 실기, CIA 패키징, 자동 등록/검색/DB/업데이트.
