# Terminology: Korean (ko)

The Korean translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form.

## Style rules

- Address the user formally (합쇼체): messages end in "-합니다", "-했습니다", "-하십시오"; questions end in "-하시겠습니까?"
  (e.g. "정말로 종료하시겠습니까?"). Do not use the informal "-해요" / "-할까요?" forms.
- Buttons, menu items and labels use the plain noun form without "-하기": "추가", "제거", "저장", "열기", "불러오기".
  Do not write "추가하기", "제거하기", "삭제하기".
- Korean has no letter case; keep format specifiers (`%s`, `%d`), `\n`, markup and trailing punctuation as in the source.
  Take the ellipsis from the source: it is the character `…` there, not three dots, and so it is in the translation;
  a trailing colon stays a colon.
- The standard macOS menu items take Apple's wording, also where it differs from the terms below: "Show Toolbar" -
  "도구 막대 보기", "Hide Sidebar" - "사이드바 가리기". Exception: a window is always "창" ("창 닫기"), not "윈도우".
- Mnemonics follow the GNOME convention: put the source letter in parentheses, e.g. `_File` - `파일(_F)`.
- Error messages "Failed to ..." are translated as "... 하지 못했습니다" ("레이아웃을 불러오지 못했습니다"); for a state
  without a verb use "... 실패".
- Use "활성화 / 비활성화" for enable / disable.
- Use "폴더" for a folder (not "디렉터리" or "디렉토리").
- Use "제거" when an item is only taken out of a list, and "삭제" when data is destroyed (from disk, widgets, commands).
- Use "선택" for choosing from a dialog or a list and for the selection of tracks in a playlist ("모두 선택",
  "선택 반전"); use "선택 해제" for deselecting.
- Use the loanword spellings of the standard orthography: "라이선스", "스레드", "플러그인", "장르", "콘텐츠".
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.
  Do not write ReplayGain as "리플레이게인".
- Plural markers like "(s)" are dropped: "Open File(s)" - "파일 열기".

## Player and playback

| English | 한국어 | Notes |
|---|---|---|
| playback | 재생 | |
| play | 재생 | |
| pause | 일시정지 | one word; state: "일시정지됨" |
| stop | 중지 | state: "중지됨"; not "멈춤", "정지" |
| previous | 이전 | |
| next | 다음 | |
| shuffle | 셔플 | mode name; not "순서섞기" |
| random | 무작위 | mode name |
| repeat | 반복 | mode name; not "반복듣기" |
| playback queue | 재생 대기열 | "Play Next" - "다음에 재생", "Play Later" - "나중에 재생" |
| seek | 탐색 | |
| seekbar | 탐색 막대 | not "진행막대" |
| volume | 음량 | |
| volume bar | 음량 막대 | |
| playing | 재생 중 | "Playing Track" - "재생 중인 곡" |
| current | 현재 | |
| player | 재생기 | |
| equalizer | 이퀄라이저 | |
| preamp | 프리앰프 | |
| band | 밴드 | an EQ band; "Zero Bands" - "밴드 0으로" |
| gain | 게인 | |
| spectrum | 스펙트럼 | |
| oscilloscope | 오실로스코프 | |
| visualization | 시각화 | "Spectrogram" - "스펙트로그램", "Vectorscope" - "벡터스코프", its "Persistence" - "잔상" |

## Media and metadata

| English | 한국어 | Notes |
|---|---|---|
| track | 곡 | not "트랙", "노래"; "song" in the source is also "곡" |
| album | 앨범 | |
| artist | 아티스트 | |
| album artist | 앨범 아티스트 | |
| title | 제목 | "제목 표시줄" for a window title bar |
| track number | 곡 번호 | |
| disc number | 디스크 번호 | |
| year | 연도 | |
| date | 날짜 | |
| genre | 장르 | not "쟝르" |
| composer | 작곡가 | not "작곡자" |
| comment | 코멘트 | |
| duration | 재생 시간 | the length of a track as a column |
| length | 길이 | "Buffer length", "Max song length"; use "재생 시간" when it is the track's duration |
| bitrate | 비트레이트 | |
| sample rate | 샘플레이트 | not "샘플링 속도", "샘플 레이트" |
| bit depth | 비트 깊이 | |
| channels | 채널 | |
| codec | 코덱 | |
| album art | 앨범 아트 | "Cover art" - "표지"; "artwork" - "아트워크" |
| tag | 태그 | |
| metadata | 메타데이터 | not "메타정보" |
| field | 필드 | |
| value | 값 | |
| properties | 속성 | |
| ReplayGain | ReplayGain | not translated |
| scan | 스캔 | not "검색" (that is search) |

## Playlist and files

| English | 한국어 | Notes |
|---|---|---|
| playlist | 재생목록 | one word, no space; not "재생 목록", "플레이리스트" |
| playlist tabs | 재생목록 탭 | |
| file | 파일 | |
| CUE sheet | CUE 시트 | not "큐시트" |
| folder | 폴더 | |
| location | 위치 | a URL is "URL" |
| add | 추가 | |
| remove | 제거 | out of a list |
| delete | 삭제 | from disk; "Delete from Disk" - "디스크에서 삭제" |
| clear | 지우기 | |
| open | 열기 | |
| load | 불러오기 | |
| save | 저장 | |
| rename | 이름 바꾸기 | |
| new | 새 | "새 재생목록" |
| edit | 편집 | |
| copy | 복사 | |
| cut | 잘라내기 | |
| paste | 붙여넣기 | |
| crop | 선택 항목만 남기기 | not "자르기" (that would clash with cut) |
| select | 선택 | choosing from a dialog or a list |
| selection | 선택 | tracks in a playlist |
| select all | 모두 선택 | |
| deselect all | 모두 선택 해제 | not "선택 취소" |
| invert selection | 선택 반전 | |
| sort | 정렬 | |
| group by | 그룹 기준 | |
| ascending | 오름차순 | |
| descending | 내림차순 | |
| search | 검색 | |
| find | 찾기 | |
| import | 가져오기 | |
| export | 내보내기 | |
| media library | 미디어 라이브러리 | |
| supported formats | 지원하는 형식 | |
| symlink | 심볼릭 링크 | not "바로가기" |

## Settings and dialogs

| English | 한국어 | Notes |
|---|---|---|
| preferences | 기본 설정 | the main window and menu item in GTKUI |
| settings | 설정 | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | 구성 | "Configure %s" - "%s 구성" |
| configuration | 구성 | |
| default | 기본 | "기본값" for a value |
| reset to defaults | 기본값으로 되돌리기 | |
| preset | 프리셋 | |
| plugin | 플러그인 | |
| output | 출력 | "Output plugin" - "출력 플러그인" |
| input | 입력 | |
| device | 장치 | not "디바이스" |
| enable | 활성화 | |
| disable | 비활성화 | |
| disabled | 비활성화됨 | |
| on | 켜기 | |
| off | 끄기 | |
| custom | 사용자 지정 | not "사용자 정의" |
| built-in | 내장 | |
| override | 재정의 | not "덮어쓰기" (that is overwrite) |
| apply | 적용 | |
| ok | 확인 | |
| cancel | 취소 | |
| close | 닫기 | |
| quit | 종료 | |
| help | 도움말 | |
| about | 정보 | "About DeaDBeeF %s" - "DeaDBeeF %s 정보"; menu item "프로그램 정보" |
| changelog | 변경 로그 | |
| license | 라이선스 | not "라이센스" |
| translators | 번역자 | |
| language | 언어 | |
| appearance | 모양 | not "모양새" |
| color | 색상 | |
| font | 글꼴 | |
| size | 크기 | |
| bold | 굵게 | |
| italic | 기울임꼴 | |
| alignment | 정렬 | not for sorting (that is "정렬" too; context decides) |
| left | 왼쪽 | |
| right | 오른쪽 | |
| center | 가운데 | |
| icon | 아이콘 | |
| label | 레이블 | |
| name | 이름 | |
| type | 유형 | |
| format | 형식 | |
| hotkeys | 단축키 | |
| key combination | 키 조합 | |
| action | 동작 | |
| proxy | 프록시 | |
| server | 서버 | |
| network | 네트워크 | |
| username | 사용자 이름 | |
| password | 비밀번호 | |
| port | 포트 | |
| address | 주소 | |
| command line | 명령줄 | not "명령행" |
| extension | 확장자 | not "확장명" |
| thread | 스레드 | not "쓰레드" |
| pixels | 픽셀 | |

## UI elements

| English | 한국어 | Notes |
|---|---|---|
| window | 창 | |
| menu | 메뉴 | |
| button | 단추 | |
| tab | 탭 | |
| column | 열 | not "컬럼", "가로줄" |
| status bar | 상태 표시줄 | |
| title bar | 제목 표시줄 | |
| system tray | 시스템 트레이 | |
| tray | 트레이 | |
| layout | 레이아웃 | "UI layout" - "UI 레이아웃" |
| design mode | 디자인 모드 | |
| widget | 위젯 | |
| splitter | 분할선 | |
| box | 컨테이너 | "HBox" - "가로 컨테이너", "VBox" - "세로 컨테이너" |
| log | 로그 | |
| drag and drop | 끌어서 놓기 | |
| toolbar | 도구 모음 | "도구 막대" in the macOS menu items (see the style rules) |

## Conversion and processing

| English | 한국어 | Notes |
|---|---|---|
| converter | 변환기 | not "컨버터" |
| convert | 변환 | |
| encoder | 인코더 | |
| DSP | DSP | not translated |
| chain | 체인 | |
| pipe | 파이프 | |
| temporary file | 임시 파일 | |
| source | 원본 | "원본 파일" for a source file |
| clipping | 클리핑 | |

## Common messages

| English | 한국어 | Notes |
|---|---|---|
| error | 오류 | |
| warning | 경고 | |
| info | 정보 | |
| failed to ... | ... 하지 못했습니다 | |
| invalid value | 잘못된 값 | |
| nothing is selected | 선택한 항목이 없습니다 | |
| do you really want to ...? | 정말로 ...하시겠습니까? | |
| loading... | 불러오는 중… | |
| saving... | 저장하는 중… | |
| scanning... | 스캔하는 중… | |
| none | 없음 | |
| all | 모든 | "모든 파일" |
| single | 단일 | "Single Value" - "단일 값" |
| multiple | 여러 | "Edit Multiple Tracks" - "여러 곡 편집" |
| untitled | 제목 없음 | |
| recommended | 권장 | |
