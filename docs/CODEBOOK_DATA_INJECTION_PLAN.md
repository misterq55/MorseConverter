# 코드북 데이터 주입 구조 변경 계획

[Flutter FFI Android 수정 순서](FLUTTER_FFI_ANDROID_PLAN.md)의 5단계(Android 이식성 확보) 중 남은 작업인 **JSON 코드북의 전달·로드 경로**를 정리합니다.

## 배경

- 지금은 변환기와 파서가 내부에서 `"Json/..."` 경로를 하드코딩하고, `FCodeBook(const string& jsonPath)`가 현재 작업 디렉터리 기준으로 파일을 직접 엽니다.
- Android에서는 Flutter asset이 APK 안에 압축되어 들어가므로, C++이 파일 경로로 JSON을 열 수 없습니다.
- 한글 JSON의 UTF-8 전환과 로캘(`setlocale`) 의존성 제거는 이미 끝났습니다.

## 합의한 원칙

1. **JSON 파싱과 코드북 구성은 항상 코어가 합니다.** 외부에서는 JSON을 파싱하거나 가공하지 않고, 파일 안의 텍스트를 그대로 넘깁니다.
2. **파일 입출력은 코드북과 변환 로직에서 분리합니다.** 코드북은 원시 JSON 텍스트만 받습니다. 파일을 읽는 일은 실행 환경별로 나눕니다.
   - 콘솔과 테스트: 호출부가 `{ID, 파일 경로}` 목록을 넘기고, 파일 로더가 파일을 읽음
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

- **변환기와 파서**는 `ID → JSON 텍스트` 맵 전체를 받아 필요한 ID를 골라 씁니다. 한글 변환기는 같은 맵을 내부 파서에 그대로 넘깁니다.
- **코드북 인스턴스**는 JSON 텍스트 하나만 받습니다. `FHangulParserCodeBook`처럼 같은 클래스가 여러 역할로 쓰이므로, 어떤 ID를 쓸지는 코드북이 아니라 소유한 쪽이 정합니다.

## 코드북 ID

C++ 내부에서는 `ECodeBookId`(`enum class`)로, C 헤더에서는 `int32_t` 상수로 정의해 Dart와 같은 값을 공유합니다. C 헤더에서 `enum` 타입 대신 `int32_t`를 쓰는 이유는 컴파일러마다 `enum` 크기가 다를 수 있어서이며, 기존 `NativeMorseStatus`와 같은 방식입니다. 두 쪽의 숫자 값을 같게 맞춰, FFI 입구에서 범위를 검사한 뒤 바로 변환합니다.

| 값 | `ECodeBookId` | C 상수 | 현재 파일 | 사용처 |
|---|---|---|---|---|
| 0 | `EnglishMorse` | `NATIVE_MORSE_CODEBOOK_ENGLISH_MORSE` | `MorseEnglishCodeBook.json` | 영문 변환기 |
| 1 | `KoreanMorse` | `NATIVE_MORSE_CODEBOOK_KOREAN_MORSE` | `MorseKoreanCodeBook.json` | 한글 변환기 |
| 2 | `KoreanFirstConsonant` | `NATIVE_MORSE_CODEBOOK_KOREAN_FIRST_CONSONANT` | `KoreanConsonantLetterCodeBook.json` | 한글 파서 |
| 3 | `KoreanMiddleVowel` | `NATIVE_MORSE_CODEBOOK_KOREAN_MIDDLE_VOWEL` | `KoreanMiddleVowerLetterCodeBook.json` | 한글 파서 |
| 4 | `KoreanLastConsonant` | `NATIVE_MORSE_CODEBOOK_KOREAN_LAST_CONSONANT` | `KoreanLastConsonantLetterCodeBook.json` | 한글 파서 |
| 5 | `KoreanJaeumOnly` | `NATIVE_MORSE_CODEBOOK_KOREAN_JAEUM_ONLY` | `KoreanLastJaeumLetterCodeBook.json` | 한글 파서 |
| 6 | `KoreanMoeumOnly` | `NATIVE_MORSE_CODEBOOK_KOREAN_MOEUM_ONLY` | `KoreanMoeumLetterCodeBook.json` | 한글 파서 |

새 이름은 기존 코드와 파일명의 `Vower` 대신 올바른 철자 `Vowel`을 씁니다.

## 데이터 흐름

```text
콘솔·테스트 → {ID, 파일 경로} 목록 → 파일 로더가 파일 읽기 ─┐
                                                          ├→ ID → JSON 텍스트 맵 → Initilize(texts) → 코드북 구성
Flutter     → 앱이 asset 읽기 → FCodeBookRawData 배열 ─────┘
```

| 층 | 형태 | 용도 |
|---|---|---|
| 콘솔 입력 | `std::vector<FCodeBookPath>` (`{ID, 파일 경로}`) | 콘솔·테스트 → 파일 로더 |
| FFI 경계 | `FCodeBookRawData` (`{ID, 바이트 주소, 바이트 길이}`) 배열과 항목 수 | Dart → C 전달 전용 |
| C++ 코어 내부 | `FCodeBookTexts` (`ID → JSON 텍스트` 맵) | 변환기, 파서가 사용 |

`FCodeBookRawData`는 전달에만 씁니다. FFI 입구에서 바이트를 `std::string`으로 복사해 내부 맵에 담으므로, 호출이 끝나면 Dart가 전달용 메모리를 해제해도 됩니다.

## 초기화 인터페이스

`ICodeConverter`의 인자 없는 `Initilize()`를 없애고 다음 두 함수로 바꿉니다.

```cpp
class ICodeConverter
{
public:
	// 콘솔·테스트용. 파일 로더로 맵을 만든 뒤 아래 함수를 호출합니다.
	virtual ECodeBookStatus Initilize(const std::vector<FCodeBookPath>& Paths);

	// 실제 초기화. 각 변환기와 파서가 구현합니다.
	virtual ECodeBookStatus Initilize(const FCodeBookTexts& Texts) = 0;
};
```

- **경로 버전**은 `ICodeConverter`에 기본 구현을 둔 일반 가상 함수입니다. `FHangulParser`는 `FMorseConverter`가 아니라 `ICodeConverter`를 직접 상속하므로, 최상위에 두어야 모든 클래스가 같은 구현을 물려받습니다. Android 빌드에 포함돼도 Flutter가 호출하지 않을 뿐 문제는 없습니다.
- **맵 버전**은 순수 가상 함수입니다. 각 클래스가 필요한 ID를 꺼내 코드북을 만들고, 결과를 상태 enum으로 반환합니다.
- `FBinaryConverter`는 코드북을 쓰지 않으므로 맵 버전에서 아무것도 하지 않고 성공을 반환합니다. 빈 맵이나 빈 경로 목록으로도 초기화할 수 있습니다.
- 콘솔은 변환기 종류와 관계없이 7개 경로를 모두 넘기고 `ICodeConverter*`로 `Initilize(paths)`를 호출합니다. 경로는 잠정적으로 현행대로 현재 작업 디렉터리 기준 `"Json/..."` 상대 경로를 유지합니다.
- `ICodeConverter`는 멤버 변수가 없고 순수 가상 함수가 남아 있으므로 `I` 접두어를 유지합니다.

하위 클래스가 맵 버전을 재정의하면, 하위 타입(예: `FHangulMorseConverter`)으로 경로 버전을 호출할 때 C++ 이름 가림 때문에 컴파일 오류가 납니다. 콘솔, FFI, 테스트 모두 `ICodeConverter` 포인터나 참조로 호출하므로 하위 클래스에 `using ICodeConverter::Initilize;`를 넣지 않습니다.

### 상태 enum

```cpp
enum class ECodeBookStatus
{
	Ok,
	MissingCodeBook,     // 필요한 ID 없음
	DuplicateCodeBook,   // 같은 ID 중복
	UnknownCodeBook,     // 정의되지 않은 ID 값
	InvalidJson,         // JSON 파싱 실패 또는 코드북 형식 불일치
	FileReadFailed,      // 콘솔·테스트에서 파일 읽기 실패
};
```

`FileReadFailed`는 경로 버전에서만 생깁니다. FFI는 파일을 읽지 않으므로 대응하는 C 상태 코드를 두지 않습니다.

### 코드북 로드

생성자는 값을 반환할 수 없으므로 파싱을 생성자 밖으로 뺍니다.

```cpp
FHangulParserCodeBook* CodeBook = new FHangulParserCodeBook();
ECodeBookStatus Status = CodeBook->Load(JsonText);
```

`Load`가 파싱 결과를 상태 enum으로 반환하고, 변환기와 파서는 이를 `Initilize`의 반환값으로 그대로 올려보냅니다. enum 이름은 `E` 접두어를 사용합니다.

## FFI 구조

### 핸들

변환기 하나당 핸들 하나를 만듭니다. 영문과 한글은 각각 별도의 핸들입니다.

```text
생성: 언어, FCodeBookRawData 배열, 항목 수 → 상태 코드 + 핸들
변환: 핸들, 입력, 출력 버퍼 → 상태 코드        (language 인자 없음)
해제: 핸들
```

- 생성 함수는 초기화를 모두 마친 뒤에만 핸들을 돌려줍니다. 따라서 덜 만들어진 변환기를 쓸 수 없습니다.
- 다시 초기화하는 함수는 두지 않습니다. 필요하면 새 핸들을 만듭니다.
- 핸들 인자가 추가되므로 기존 `native_ConvertToMorseCode`, `native_ConvertFromMorseCode`의 시그니처를 직접 바꿉니다. Dart 연동을 아직 시작하지 않았으므로 호환성을 유지할 필요가 없습니다.
- 지금처럼 변환할 때마다 변환기를 만들고 JSON을 다시 읽지 않고, 핸들의 변환기를 재사용합니다.

### Dart 쪽 관리

Dart 클래스 하나가 영문·한글 핸들 두 개를 소유하고, 앱의 나머지 코드는 이 클래스 객체 하나만 다룹니다.

- **생성:** 두 핸들을 생성합니다. 두 번째 생성에 실패하면 먼저 만든 핸들을 해제합니다.
- **변환:** `language`에 맞는 핸들 하나를 골라 FFI에 넘깁니다.
- **해제:** `dispose()`에서 두 핸들을 해제합니다. 해제 여부를 기록해 해제 후 사용과 두 번 해제를 막고, 필요하면 `NativeFinalizer`를 붙입니다.

C++ 쪽은 null 핸들만 검사하고, 나머지 수명 관리는 Dart가 맡습니다.

### 동시 호출

앱은 사용자 한 명이 입력해 변환하는 형태이므로 잠금을 두지 않습니다. 대신 헤더와 가이드에 다음 사용 조건을 적습니다.

- 같은 핸들을 여러 isolate나 스레드에서 동시에 사용하지 않습니다.
- 변환 중에 그 핸들을 해제하지 않습니다.

코드북의 `Encode`/`Decode`는 맵을 읽기만 합니다. 구현할 때 변환기 클래스도 변환 중 멤버 변수를 바꾸지 않는지 확인합니다.

## 오류 처리

### ID 검증

| 경우 | 처리 |
|---|---|
| 그 변환기에 필요한 ID가 없음 | 오류 |
| 같은 ID가 두 번 들어옴 | 오류 |
| 정의되지 않은 ID 값이 들어옴 | 오류 (대개 Dart 바인딩과 `.so` 버전 불일치) |
| 정의됐지만 그 변환기가 쓰지 않는 ID | 무시 |

쓰지 않는 ID를 무시해야 같은 데이터를 어떤 변환기에 넘겨도 똑같이 동작합니다.

### 상태 전달

- JSON 파싱에 실패하면 초기화 오류로 처리합니다. 지금처럼 `std::cout`으로 출력만 하고 넘어가지 않습니다.
- 코드북과 변환기는 내부 `enum class`(예: `ECodeBookStatus`)로 결과를 반환하고, FFI 입구에서 `NativeMorseStatus`로 바꿉니다.
- 기존 `NativeMorseStatus`에 다음 상태 코드를 추가합니다. null 핸들은 별도 코드 없이 `NATIVE_MORSE_STATUS_INVALID_ARGUMENT`로 처리합니다.

| 값 | C 상수 | `ECodeBookStatus` |
|---|---|---|
| 6 | `NATIVE_MORSE_STATUS_MISSING_CODEBOOK` | `MissingCodeBook` |
| 7 | `NATIVE_MORSE_STATUS_DUPLICATE_CODEBOOK` | `DuplicateCodeBook` |
| 8 | `NATIVE_MORSE_STATUS_UNKNOWN_CODEBOOK` | `UnknownCodeBook` |
| 9 | `NATIVE_MORSE_STATUS_INVALID_CODEBOOK_JSON` | `InvalidJson` |

- 예외는 FFI 경계 밖으로 내보내지 않습니다.
- 상태 코드를 보고 오류 화면 표시, 로그 기록 등을 처리하는 것은 Dart가 맡습니다.

## JSON 배포

- **Flutter:** `Json` 폴더의 파일을 앱 프로젝트에 복사하고 `pubspec.yaml`의 asset으로 등록합니다. 빌드하면 APK/AAB에 포함되므로 따로 배포할 필요가 없습니다. JSON은 `.so`, Dart 바인딩과 같은 버전이어야 합니다.
- **콘솔:** 실행 파일과 함께 `Json` 폴더를 배포합니다.

## 작업 단계

### 5-1. C++ 내부 구조 정리 (완료)

- 코드북 ID와 상태 enum, `FCodeBookPath`, `FCodeBookTexts`를 정의합니다.
- `FCodeBook`에서 파일 읽기를 빼고, 기본 생성자와 원시 JSON 텍스트를 파싱하는 `Load`로 바꿉니다. 파싱 이후의 코드북 구성 로직은 그대로 둡니다.
- 하위 코드북 4종(`FMorseCodeBook`, `FHangulMorseCodeBook`, `FLatinAlphbetMorseCodeBook`, `FHangulParserCodeBook`)을 같은 방식으로 연결합니다.
- `ICodeConverter`의 `Initilize()`를 위의 두 함수로 바꾸고, 경로 버전과 파일 로더를 구현합니다.
- 변환기 2종, 한글 파서, `FBinaryConverter`가 맵 버전을 구현하도록 바꿉니다.
- `main.cpp`와 `tests\HangulRoundTripTests.cpp`가 `{ID, 파일 경로}` 목록으로 초기화하도록 바꿉니다.
- `flutter_interface.cpp`는 5-2 전까지 임시로 같은 경로 목록으로 초기화했습니다. 5-2에서 핸들 API로 교체했습니다.
- 기존 왕복 테스트(`tests\RunHangulRoundTripTests.ps1`)가 그대로 통과하는지 확인합니다.

### 5-2. FFI 연결 (완료)

- `flutter_interface.h`에 코드북 ID 상수, `FCodeBookRawData`, 새 상태 코드, 핸들 생성·해제 함수를 추가하고 변환 함수가 핸들을 받도록 바꿉니다.
- 생성 함수에서 ID를 검증하고 바이트를 내부 맵으로 복사한 뒤 변환기를 초기화합니다.
- Flutter 가이드에 asset 등록, `rootBundle.load` 사용법, 핸들 관리 클래스와 초기화·해제 예시, 사용 조건을 추가합니다.

## 구현 시 확인할 사항

- 변환기 클래스가 변환 중 멤버 변수를 바꾸지 않는지 확인합니다.
- 기존 `.vcxproj`, `MakeFile`, `buildCommand.sh`에 새 파일을 반영합니다.
