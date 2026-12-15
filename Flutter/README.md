# Flutter Android FFI 인계 패키지

이 폴더는 `misterq55/MorseConverter`의 네이티브 변환기를 기존 Flutter 앱에 연결하기 위한 파일 묶음입니다. 완성된 Flutter 앱이 아니라, 아래 경로의 파일을 앱에 병합해 사용하는 인계 산출물입니다.

## 포함 파일

```text
android/app/src/main/jniLibs/
├── arm64-v8a/libmorseconverter.so
└── x86_64/libmorseconverter.so
assets/codebooks/                  # 코드북 JSON 7개
lib/native/morse_converter.dart    # Dart FFI 바인딩 및 래퍼
native_reference/
├── FLUTTER_FFI_ANDROID_GUIDE.md
└── flutter_interface.h
```

`.so` 두 개는 ABI별 빌드 산출물이며, Android는 실행 기기에 맞는 ABI 폴더를 자동으로 사용합니다. S23+ 등 ARM64 실기기는 `arm64-v8a`, x86_64 에뮬레이터는 `x86_64`를 사용합니다. 코드북은 앱의 Flutter assets로 패키징되고 Dart에서 읽어 네이티브 핸들 생성 시 UTF-8 바이트로 전달됩니다. 네이티브 라이브러리는 JSON 경로를 직접 읽지 않습니다.

영문과 한글 코드북은 `. , : ? ' - / ( ) " = + @`를 지원합니다. `×`는 `-..-`로 인코딩되지만 같은 부호를 사용하는 영문 `X` 또는 한글 `ㅋ`로 디코딩되므로 원래 기호로 왕복할 수 없습니다. 입력의 `/`는 빗금 문자이며 단어 사이의 공백과 구분됩니다.

## 기존 Flutter 앱에 병합

인계 폴더의 `android`, `assets`, `lib` 디렉터리를 Flutter 앱 루트에 병합합니다. 기존 `android` 폴더 전체를 덮어쓰지 말고, `jniLibs`와 대상 ABI 디렉터리만 병합하세요.

앱 루트에서 `flutter pub add ffi`를 실행한 다음, `pubspec.yaml`의 기존 설정을 보존하면서 asset 경로를 병합합니다.

```yaml
flutter:
  assets:
    - assets/codebooks/
```

## Copilot 작업 지시

Flutter 프로젝트를 연 상태에서 Copilot에게 다음을 지시하면 됩니다.

> 저장소의 Flutter Android FFI 인계 파일을 현재 프로젝트에 병합해 MorseConverter 기능을 연결해 주세요. `README.md`와 `native_reference/FLUTTER_FFI_ANDROID_GUIDE.md`를 먼저 읽고, `lib/native/morse_converter.dart`의 래퍼와 제공된 코드북 asset 및 ABI별 네이티브 라이브러리를 사용하세요. 기존 앱 구조와 화면을 보존하면서 입력 언어(영어/한국어), 인코딩/디코딩 선택, 입력, 결과 표시가 가능한 최소 UI를 연결하세요. 라이브러리는 Android에서 `DynamicLibrary.open('libmorseconverter.so')`로 열고 래퍼를 재사용하며, 사용 종료 시 `dispose()`를 호출하세요. `pubspec.yaml`에 ffi 의존성과 `assets/codebooks/` 등록을 병합하되 기존 설정은 보존하세요. 앱의 최소 Android SDK 설정을 확인하고 API 21 이상인지 검증하세요. `flutter analyze`를 실행하고, 가능하면 x86_64 에뮬레이터에서 영어/한글 변환과 왕복, 빈 입력, dispose 후 호출 오류를 확인하세요. 기존 프로젝트 코드나 네이티브 인터페이스를 임의로 변경하지 마세요. 실행할 수 없는 검증은 이유와 함께 보고하세요.

## 수동 확인 방법

Android 에뮬레이터 또는 기기에서 다음을 확인합니다.

- 앱 시작 시 라이브러리와 7개 asset이 정상적으로 로드되는지
- `SOS`를 영어 모스로 인코딩하고 다시 디코딩하는지
- `가`를 한글 모스로 인코딩하고 다시 디코딩하는지
- 빈 문자열이 빈 결과가 되는지
- 앱 종료나 기능 종료 시 핸들이 `dispose()`되는지

현재 제공된 네이티브 라이브러리는 Android용입니다. iOS는 같은 Flutter 프로젝트에서 공유 Dart/API를 활용할 수 있지만, 별도의 iOS 네이티브 빌드 산출물과 Xcode 연결 설정이 필요합니다.
