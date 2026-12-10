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

5. **Android 이식성 확보**  
   코드북의 현재 작업 디렉터리 기준 JSON 경로와 `setlocale("Korean")` 의존성을 제거하거나 Android에서 동작하도록 수정합니다.

6. **Android용 라이브러리 빌드 추가**  
   Android NDK와 CMake로 Android용 `.so`를 빌드합니다. Windows용 `.lib`는 Android에서 사용할 수 없습니다.

7. **중복 헤더 정리 (완료)**  
   Visual Studio 프로젝트가 참조하는 루트의 `flutter_interface.h`만 유지하고, `Source`의 중복 헤더는 제거했습니다.

8. **검증**  
   Android에서 영문·한글 인코딩과 디코딩, 빈 입력, 오류 입력, 메모리 해제 및 반복 호출을 테스트합니다.
