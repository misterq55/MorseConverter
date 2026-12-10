# Flutter FFI Android 수정 순서

1. **실제 변환 API에 연결 (완료)**  
   존재하지 않는 `MorseConverter::Get()` 및 `Convert...` 호출을 제거하고, 영문·한글 변환기(`FLatinAlphabetMorseConverter`, `FHangulMorseConverter`)의 초기화와 `Encode`/`Decode`를 사용합니다.  
   언어는 라이브러리가 추측하지 않고 호출 측(Flutter)이 `language` 인자로 지정합니다(`0` = 영문, `1` = 한글). 알 수 없는 값이면 빈 문자열을 반환합니다.

2. **C ABI 헤더 정리 (완료)**
   `flutter_interface.h`에는 C와 C++에서 사용할 수 있는 FFI 함수 선언만 남기고, 구현은 `flutter_interface.cpp`로 옮겼습니다.

3. **FFI 함수 규약 정의**  
   입력과 출력은 UTF-8로 통일하고, 버퍼 크기와 오류 코드를 명시합니다. C++ `wstring`이나 예외를 ABI 너머로 노출하지 않습니다.

4. **메모리 소유권 명확화**  
   출력 메모리의 할당·해제 주체를 정합니다. 라이브러리가 할당하는 경우 대응하는 해제 함수를 제공하고, 크기 정보 없이 동적 메모리를 반환하는 방식은 사용하지 않습니다.

5. **Android 이식성 확보**  
   코드북의 현재 작업 디렉터리 기준 JSON 경로와 `setlocale("Korean")` 의존성을 제거하거나 Android에서 동작하도록 수정합니다.

6. **Android용 라이브러리 빌드 추가**  
   Android NDK와 CMake로 Android용 `.so`를 빌드합니다. Windows용 `.lib`는 Android에서 사용할 수 없습니다.

7. **중복 헤더 정리 (완료)**  
   Visual Studio 프로젝트가 참조하는 루트의 `flutter_interface.h`만 유지하고, `Source`의 중복 헤더는 제거했습니다.

8. **검증**  
   Android에서 영문·한글 인코딩과 디코딩, 빈 입력, 오류 입력, 메모리 해제 및 반복 호출을 테스트합니다.
