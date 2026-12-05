# Wumiibo 한국어판 개발 브랜치 (실험용)
원본: https://github.com/hax0kartik/wumiibo (GPL-3.0). 원본 master 보존.

## 구현 상태
- Helper 메뉴 및 게임 내 메뉴 한글화, 한국어 시스템 폰트 및 별도 GNU Unifont 한글 렌더러(완성형 11,172자, 호환 자모).
- UTF-8 파일명과 UTF-16 FS 경로, 한글 우선 가나다순 정렬, 512개 목록 슬롯(상위 폴더 포함).
- 게임 제목은 SMDH의 한국어 슬롯을 우선 사용하고 없으면 영문/일문을 표시합니다.
- 한국닌텐도 카드 번호 및 내부 모델 번호를 대조하여 동물의 숲 및 공식 명칭을 확인한 타 시리즈 아미보 463개 ID에 한국어 이름을 적용했습니다. 원본 New Leaf 목록은 459/479개 매핑되었습니다. 카드 목록 전사 및 실제 튀동숲 인게임 명칭은 추가 실기 검증이 필요합니다.
- 아직 미대조인 ID는 untranslated-amiibos.json에 기록하고 영어 원문을 유지합니다. 정발되지 않은 게임/캐릭터에 가짜 한국어 이름을 만들지 않습니다.
- 배포 전 빌드 및 구형 3DS 실기 테스트가 필요합니다. 설치용 바이너리를 검증하지 않았습니다.

## 카드 자료 및 대조 방법
1. 제1탄: https://assets.ctfassets.net/sjvy5j5nlcjk/1lyhVKS3vuZa3YhvcKWYcp/1b29ed06dcc1d309203656a32787f0e2/76e0f2416e708aaccf6eb85423ed94fd.pdf
2. 제2탄: https://www.nintendo.com/kr/front_images/amibo/lineup/179/4a30f16b036ab69d09b7c7e2e305ee65.pdf
3. 제3탄: https://www.nintendo.com/kr/front_images/amibo/lineup/167/0aa9c4c25c372b5d46b47f2a5384680e.pdf
4. 제4탄: https://www.nintendo.com/kr/front_images/amibo/lineup/168/e9076e992a1a95131f230e5f49cba232.pdf
5. amiibo+: https://www.nintendo.com/kr/front_images/amibo/lineup/180/494fa6db848889ffc65c21c41162a608.pdf
6. 산리오: https://www.nintendo.com/kr/front_images/amibo/lineup/221/4a39e2cfd85ffc5042dff36ff477c183.pdf
7. 피규어: https://www.nintendo.com/kr/amiibo/game/52
8. ACNHAPI villagers.json: https://github.com/alexislours/ACNHAPI/blob/master/villagers.json (CC BY 4.0, https://creativecommons.org/licenses/by/4.0/; ACNHAPI 기여자, 교차검증용 이름 매핑). 모동숲 자료를 튀동숲 공식 명칭의 단독 근거로 삼지 않습니다.
9. 내부 모델 번호: 원본 jsons/amiibos.json의 ID. 카드 1~400번은 0x44~0x1d3, amiibo+ 1~50번은 0x2e7~0x318, 산리오 S1~S6은 0x319~0x31e 범위로 대조했습니다. 주요 기준 카드(히죽, 귀오미, 쭈니, 부케 등) 일치 검사 완료. 각 항목은 후속 검수 가능합니다.

## 설치 안전
개발용 브랜치입니다. 기존 영문 워미보 설치를 덮어쓰지 마세요. Helper가 upstream을 다운로드하지 않도록 설치 화면은 수동 설치 안내로 제한했습니다. 한국어 빌드 배포 전에는 설치하지 마세요.

- 원본 Teddy ID의 중복 0x 접두사를 수정하고 카드 161번 병태로 교정했습니다. ID 형식, 중복 및 전체 데이터 커버리지를 정적으로 검증했습니다. 총 594개 ID 중 463개 한국어 매핑, 131개 원문 유지.

## 추가 공식 명칭 검수 (2026-12-05)
- 전체 594개 중 561개 매핑, 33개 미확인. 튀동숲 474/479개.
- 공식 상품명 우선, 공식 한국어 게임 캐릭터명 차선. 상품명과 캐릭터명은 동일한 것으로 가정하지 않으며, 확인하지 못한 판본은 영어를 유지합니다.
- 새 매핑 98개에는 한국닌텐도/공식 스매시 사이트의 확인 URL을 개별 기록했습니다. 아름, 러플레, 블랙피트, 피크민&올리마 등 정식 명칭 적용. K.K. 피규어의 T.K. 표기 및 제4탄 314번 죠니를 재검수했습니다.
- 스플래툰 2016 색상 변경판과 2017 스플래툰 2 네온판은 다른 상품이므로 혼동하지 않습니다. 국내 상품명이 확인되지 않은 판본은 그대로 남겼습니다.
- 개발판이며 컴파일 및 실기 테스트 완료 전 배포하지 않습니다.

## 후속 검수 및 빌드 수정
- 581/594개 한국어 표시명 (직전 561개 + 20개 구분용 이름). 영어 원문 13개. 튀동숲 479/479개 표시명 적용(그중 5개는 상품명이 아닌 게임 명칭 기반 구분용 이름).
- 2016년 몬스터헌터 스토리즈는 2024년 재발매판에서 한국어가 추가됨: https://www.playstation.com/ko-kr/games/monster-hunter-stories/. 몬스터 및 인물 명칭은 재발매판 자료를 인용하는 위키에서 대조함. 공식 아미보 상품명으로 단정하지 않음.
- 마리오 스포츠, Mii, 옥토링 및 일부 판본 표시명 역시 별도 상태(derived-korean-display-label)와 product_name_verified:false로 기록. 영어명과 ID는 그대로 보존.
- 첫 CI(47523489463)는 데이터 검사와 CXI 컴파일 성공, Helper는 libctru NS_RebootToTitle 인자 추가로 실패. 기본 appmemtype 0으로 API를 수정함. 새 CI 및 실기 검증 필요.

## 현재 통합 베타7
최신 상태는 PROJECT.ko.md 및 DEVELOPMENT_LOG.ko.md를 우선한다. 위 초기 수치는 역사적 기록. 현재 581/594 한국어 표시명, 479/479 New Leaf 표시명, 13개 미확인 원문 유지. 별도 database.json, 프로그램/DB 업데이트 및 Recovery 설계는 UPDATES.ko.md 참조. 실기 검증 전 자동 업데이트 공개 금지.
