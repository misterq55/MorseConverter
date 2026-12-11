# Flutter FFI Android 수정 순서

Flutter 앱 쪽 연동은 [Flutter FFI Android 가이드](FLUTTER_FFI_ANDROID_GUIDE.md)를 참고합니다.

1. **실제 변환 API에 연결 (완료)**  
   존재하지 않는 `MorseConverter::Get()` 및 `Convert...` 호출을 제거하고, 영문·한글 변환기(`FLatinAlphabetMorseConverter`, `FHangulMorseConverter`)의 초기화와 `Encode`/`Decode`를 사용합니다.  
   언어는 라이브러리가 추측하지 않고 호출 측(Flutter)이 `language` 인자로 지정합니다(`0` = 영문, `1` = 한글). 알 수 없는 언어 값은 명시적인 상태 코드로 보고합니다.

2. **C ABI 헤더 정리 (완료)**
   `flutter_interface.h`에는 C와 C++에서 사용할 수 있는 FFI 함수 선언만 남기고, 구현은 `flutter_interface.cpp`로 옮겼습니다.

3. **FFI 함수 규약 정의 (완료)**
   입력과 출력은 NUL 종단에 의존하지 않는 UTF-8 바이트와 길이로 전달합니다. 상태 코드와 출력 버퍼 용량을 명시하고, 필요한 출력 크기 확인 및 작은 버퍼 오류를 지원합니다. C++ `wstring`이나 예외를 ABI 너머로 노출하지 않습니다.

   상태 코드는 `OK`, `INVALID_ARGUMENT`, `INVALID_LANGUAGE`, `INVALID_UTF8`, `BUFFER_TOO_SMALL`, `CONVERSION_ERROR`입니다. `outputSize`는 종단 NUL을 제외한 UTF-8 바이트 수이며 필수입니다. 출력 크기 확인은 `output = NULL`, `outputCapacity = 0`으로 호출하고, `BUFFER_TOO_SMALL`이면 필요한 크기로 버퍼를 할당해 재호출합니다. 빈 입력은 성공과 크기 0으로 처리합니다.

4. **메모리 소유권 명확화 (완료)**
   출력 버퍼는 Flutter가 할당·소유하고 라이브러리는 전달받은 용량 안에서만 기록합니다. 라이브러리 할당 문자열과 `delete_allocated`를 제거해 할당자 간 해제 불일치를 방지합니다.

5. **Android 이식성 확보 (완료)**  
   코드북의 현재 작업 디렉터리 기준 JSON 경로와 `setlocale("Korean")` 의존성을 제거하거나 Android에서 동작하도록 수정합니다.

   한글 JSON은 UTF-8로 통일했고, 한글 코드북 로더는 로캘에 의존하지 않는 `utf8ToWide`를 사용합니다. 단독 자모의 숫자값도 유니코드로 통일했습니다. `ㄴ`의 초성 복원값과 단독 모음 `ㅜ`·`ㅢ`의 누락을 수정했고, `ㅒ`·`ㅖ`는 기존 모스 부호를 사용하는 `ㅑㅣ`·`ㅕㅣ`로 분해합니다. Android에서는 앱이 asset의 JSON 바이트를 `native_CreateConverter`로 넘기며, 라이브러리는 파일 경로를 사용하지 않습니다. 자세한 내용은 [코드북 데이터 주입 구조 변경 계획](CODEBOOK_DATA_INJECTION_PLAN.md)과 [Flutter 연동 가이드](FLUTTER_FFI_ANDROID_GUIDE.md)에 정리했습니다.

   Windows에서는 Visual Studio C++ 빌드 도구가 설치된 상태에서 저장소 루트의 PowerShell로 `.\tests\RunHangulRoundTripTests.ps1`을 실행할 수 있습니다. 한글 음절 11,172자, 호환 자모 51자, 문장 3개와 영문·빈 입력의 왕복 변환 및 FFI 버퍼 규약을 검사합니다. Android 실행 검증을 대체하지는 않습니다.

6. **Android용 라이브러리 빌드 추가 (완료)**
   공통 소스 목록을 사용하는 `CMakeLists.txt`와 Android ARM64·x86_64용 `CMakePresets.json`을 추가했습니다. NDK 29.0.13599879로 `build\android-arm64\libmorseconverter.so`(실기기용)와 `build\android-x86_64\libmorseconverter.so`(에뮬레이터용)를 생성하며, CMake workflow가 두 ABI를 빌드하고 Flutter 인계 폴더 `dist\flutter`를 구성합니다. Windows용 `.lib`는 Android에서 사용할 수 없습니다. 도구 설치와 빌드 방법은 [Windows 개발 환경 설정 가이드](FLUTTER_FFI_ANDROID_SETUP.md)를 참고합니다.

7. **중복 헤더 정리 (완료)**  
   Visual Studio 프로젝트가 참조하는 루트의 `flutter_interface.h`만 유지하고, `Source`의 중복 헤더는 제거했습니다.

8. **검증**  
   Android에서 영문·한글 인코딩과 디코딩, 빈 입력, 오류 입력, 메모리 해제 및 반복 호출을 테스트합니다.
