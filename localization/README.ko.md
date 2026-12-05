# Wumiibo 한국어판 개발 브랜치 (실험용)

원본: https://github.com/hax0kartik/wumiibo (GPL-3.0). 원본 master는 수정하지 않습니다.

## 이번 작업
- Helper 메뉴 번역 및 한국어 시스템 폰트 선택.
- 게임 이름은 SMDH 한국어 슬롯(7)의 원문을 우선 사용하며 없는 경우 영문/일문을 표시합니다.
- 동물의 숲 주민 후보 381개 ID를 원본 아미보 ID와 연계했습니다. 그중 81개는 한국닌텐도의 제1탄 카드 표기 및 ACNHAPI 다국어 이름을 대조해 적용합니다. 나머지는 검수 대기입니다. 정발 튀동숲 실기 이름과의 재대조, 카드별 ID/번호 대조, 특수 NPC 및 다른 시리즈 검수는 미완료입니다.
- 이름만 변경하고 아미보 ID는 변경하지 않습니다. 기존 SD 데이터가 있어도 매핑을 적용합니다.
- 게임 내 모듈의 한글 파일명/렌더링이 완료되기 전에는 이 브랜치의 Helper를 설치하지 마세요. 빌드 및 실기 테스트가 필요합니다.
- Helper의 원본 다운로드 기능은 아직 upstream을 설치하므로 한국어판 배포에 사용하지 마세요.

## 이름 자료
- 한국닌텐도 제1탄 공식 카드 표: https://assets.ctfassets.net/sjvy5j5nlcjk/1lyhVKS3vuZa3YhvcKWYcp/1b29ed06dcc1d309203656a32787f0e2/76e0f2416e708aaccf6eb85423ed94fd.pdf
- ACNHAPI villagers.json: https://github.com/alexislours/ACNHAPI/blob/master/villagers.json (데이터 CC BY 4.0, https://creativecommons.org/licenses/by/4.0/; ACNHAPI 기여자, 이름 매핑으로 재구성). 모여봐요 동물의 숲 자료이므로 튀어나와요 동물의 숲 정발 명칭의 최종 확인 자료로 단독 사용하지 않습니다.
- 미검증 이름은 임의 번역하지 않고 영어 원문을 유지합니다. 검토 후보는 animal-crossing-review.json에 기록합니다.

## 상태
개발 중. 정식 배포 파일 없음. 구형 3DS 실기 테스트 미실시.
