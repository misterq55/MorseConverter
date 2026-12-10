# 코드북 데이터 주입 구조 변경 계획

[Flutter FFI Android 수정 순서](FLUTTER_FFI_ANDROID_PLAN.md)의 5단계(Android 이식성 확보) 중 남은 작업인 **JSON 코드북의 전달·로드 경로**를 정리합니다.

## 배경

- 지금은 변환기와 파서가 내부에서 `"Json/..."` 경로를 하드코딩하고, `FCodeBook(const string& jsonPath)`가 현재 작업 디렉터리 기준으로 파일을 직접 엽니다.
- Android에서는 Flutter asset이 APK 안에 압축되어 들어가므로, C++이 파일 경로로 JSON을 열 수 없습니다.
- 한글 JSON의 UTF-8 전환과 로캘(`setlocale`) 의존성 제거는 이미 끝났습니다.

## 합의한 원칙

1. **JSON 파싱과 코드북 구성은 항상 코어가 합니다.** 외부에서는 JSON을 파싱하거나 가공하지 않고, 파일 안의 텍스트를 그대로 넘깁니다.
2. **파일 입출력은 코어에서 분리합니다.** 코어는 원시 JSON 텍스트만 받습니다. 파일을 읽는 일은 실행 환경별 호출부가 맡습니다.
   - 콘솔과 테스트: 파일을 읽어 넘김
   - Flutter: 앱이 asset을 읽어 바이트로 넘김
3. **하드코딩된 JSON 경로를 변환기·파서 밖으로 뺍니다.** 코어는 어떤 역할의 코드북이 필요한지만 알고, 파일명이나 위치는 모릅니다.
4. **코드북은 순서가 아니라 ID로 구분합니다.** 순서에 의존하면 잘못 넣어도 오류 없이 잘못된 매핑으로 동작하기 때문입니다.

## 코드북 소유 구조

```text
영문 변환기 (FLatinAlphabetMorseConverter)
└─ 영문 모스 코드북 (FLatinAlphbetMorseCodeBook)

한글 변환기 (FHangulMorseConverter)
├─ 한글 모스 코드북 (FHangulMorseCodeBook)
└─ 한글 파서 (FHangulParser)
   ├─ 초성 코드북 (FHangulParserCodeBook)
   ├─ 중성 코드북
   ├─ 종성 코드북
   ├─ 단독 자음 코드북
   └─ 단독 모음 코드북
```

한글 변환기는 받은 데이터 중 파서에 필요한 것을 내부 파서에 전달합니다.

## 코드북 ID

C++과 Flutter가 같은 값을 공유합니다. 이름과 값은 구현 시 확정합니다.

| ID(예시) | 현재 파일 | 사용처 |
|---|---|---|
| `ENGLISH_MORSE` | `MorseEnglishCodeBook.json` | 영문 변환기 |
| `KOREAN_MORSE` | `MorseKoreanCodeBook.json` | 한글 변환기 |
| `KOREAN_FIRST_CONSONANT` | `KoreanConsonantLetterCodeBook.json` | 한글 파서 |
| `KOREAN_MIDDLE_VOWEL` | `KoreanMiddleVowerLetterCodeBook.json` | 한글 파서 |
| `KOREAN_LAST_CONSONANT` | `KoreanLastConsonantLetterCodeBook.json` | 한글 파서 |
| `KOREAN_JAEUM_ONLY` | `KoreanLastJaeumLetterCodeBook.json` | 한글 파서 |
| `KOREAN_MOEUM_ONLY` | `KoreanMoeumLetterCodeBook.json` | 한글 파서 |

## 데이터 흐름

```text
콘솔·테스트 → JSON 폴더 경로 → 파일 로더가 파일 읽기 ─┐
                                                     ├→ ID → JSON 텍스트 맵 → 코어 초기화 → JSON 파싱 → 코드북 구성
Flutter     → 앱이 asset 읽기 → {ID, 주소, 길이} 배열 ─┘
```

| 층 | 형태 | 용도 |
|---|---|---|
| FFI 경계 | `{ID, 바이트 주소, 바이트 길이}` 구조체의 배열과 항목 수 | Dart → C 전달 전용 |
| C++ 코어 내부 | `ID → JSON 텍스트` 맵 | 변환기, 파서, 코드북이 사용 |

FFI 구조체는 전달에만 쓰고, FFI 입구에서 내부 맵으로 복사한 뒤에는 다시 쓰지 않습니다.

## 초기화 함수

- **핵심 초기화:** `ID → JSON 텍스트` 맵을 받아 필요한 코드북을 구성합니다. Flutter의 FFI가 호출합니다.
- **편의 초기화:** JSON 폴더 경로를 받아 파일 로더로 맵을 만든 뒤 핵심 초기화를 호출합니다. 콘솔과 테스트가 사용합니다.

편의 초기화가 Android 빌드에 포함돼도 문제는 없습니다. Flutter가 호출하지 않을 뿐입니다.

## 작업 단계

### 5-1. C++ 내부 구조 정리

- `FCodeBook`에서 파일 읽기를 빼고, 원시 JSON 텍스트를 받아 파싱하는 생성자로 바꿉니다. 파싱 이후의 코드북 구성 로직은 그대로 둡니다.
- 하위 코드북 4종(`FMorseCodeBook`, `FHangulMorseCodeBook`, `FLatinAlphbetMorseCodeBook`, `FHangulParserCodeBook`)의 생성자를 같은 방식으로 연결합니다.
- 변환기 2종과 한글 파서가 하드코딩된 경로 대신 `ID → JSON 텍스트` 맵을 받도록 초기화를 바꿉니다.
- 코어 밖에 JSON 폴더를 읽어 맵을 만드는 파일 로더를 둡니다.
- `main.cpp`와 테스트가 파일 로더를 통해 초기화하도록 바꿉니다.
- 기존 왕복 테스트(`tests\RunHangulRoundTripTests.ps1`)가 그대로 통과하는지 확인합니다.

### 5-2. FFI 연결

- `flutter_interface.h`에 코드북 ID 상수, `{ID, 주소, 길이}` 구조체, 초기화 함수를 추가합니다.
- FFI 초기화 시 받은 바이트를 내부 맵으로 복사해, 호출이 끝나면 Flutter가 전달용 메모리를 해제할 수 있게 합니다.
- 초기화된 코드북을 변환 호출에서 재사용합니다. 지금처럼 변환마다 JSON을 다시 읽지 않습니다.
- Flutter 가이드에 asset 등록, `rootBundle.load` 사용법, 초기화 호출 예시를 추가합니다.

## 오류 처리

- 필수 ID가 빠졌거나, 같은 ID가 중복되거나, 알 수 없는 ID가 들어오면 초기화 오류로 처리합니다.
- JSON 파싱에 실패하면 초기화 오류로 처리합니다. 지금처럼 `std::cout`으로 출력만 하고 넘어가지 않습니다.
- 초기화 전에 변환 함수를 호출하면 명시적인 상태 코드로 보고합니다.
- 새 상태 코드가 필요하면 기존 상태 코드 체계에 추가합니다.

## 구현 시 확인할 사항

- `ICodeConverter::Initilize()`는 인자 없는 순수 가상 함수이며 `FBinaryConverter`도 구현합니다. 이 인터페이스를 유지할지, 데이터를 받는 초기화로 바꿀지 정해야 합니다.
- 초기화된 코드북을 FFI에서 어떻게 보관할지(전역 상태 또는 핸들) 정해야 합니다. 여러 스레드에서 동시에 호출할 때의 안전성도 함께 검토합니다.
- 기존 `.vcxproj`, `MakeFile`, `buildCommand.sh`에 새 파일을 반영합니다.
