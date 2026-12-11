# Flutter FFI Android 개발 환경 설정 (Windows)

Windows에서 `libmorseconverter.so`를 빌드하고 Flutter Android 앱에서 사용할 수 있도록 도구를 준비합니다. `.so`만 먼저 빌드한다면 **Android NDK, CMake, Ninja**만 필요합니다. Flutter SDK와 Android Studio의 Flutter 플러그인은 앱을 개발하거나 실행할 때 사용합니다.

## 1. Flutter SDK 설치

1. `git --version`으로 Git이 설치되어 있는지 확인합니다. 없다면 [Git for Windows](https://git-scm.com/download/win)를 설치합니다.
2. [Flutter 수동 설치 안내](https://docs.flutter.dev/install/manual)에서 Windows용 **stable** SDK ZIP을 내려받고 `%USERPROFILE%\develop`에 압축을 풉니다. `Program Files`처럼 관리자 권한이 필요한 위치는 피합니다.
3. 사용자 환경 변수 **Path**에 `%USERPROFILE%\develop\flutter\bin`을 추가합니다. 기존 항목은 그대로 둡니다.
4. 새 PowerShell에서 `flutter --version`을 실행합니다. 명령을 찾지 못하면 `$env:USERPROFILE\develop\flutter\bin\flutter.bat`가 실제로 있는지 확인합니다.

## 2. Android Studio에 Flutter 연결

1. **File → Settings → Plugins → Marketplace**에서 Flutter 플러그인을 설치합니다. Dart 플러그인 설치를 묻는다면 함께 설치한 뒤 Android Studio를 재시작합니다.
2. **New Flutter Project**에서 **Flutter SDK path**에 압축을 푼 SDK 루트의 실제 경로를 지정합니다. 예를 들어 `C:\Users\<사용자>\develop\flutter`를 지정하고, 끝에 `\bin`은 붙이지 않습니다. 기존 앱이 있다면 해당 Flutter 프로젝트를 연 뒤 **Settings → Languages & Frameworks → Flutter**에서 지정합니다.

**플러그인과 SDK는 별개입니다.** Flutter 플러그인이 설치되어 있어도 SDK가 없는 경우에는 경로를 지정할 수 없습니다. 일반 프로젝트에서 경로가 적용되지 않으면 Flutter 프로젝트를 열거나 새 프로젝트 마법사에서 SDK 루트를 지정합니다.

## 3. SDK Manager에서 Android 도구 설치

1. Android Studio 시작 화면에서 **More Actions → SDK Manager**를 엽니다. 프로젝트가 열려 있다면 **Tools → SDK Manager**를 사용합니다. 화면 상단의 **Android SDK Location**을 확인합니다. 기본 경로는 `%LOCALAPPDATA%\Android\Sdk`이며, Flutter와 네이티브 빌드에 이 SDK를 함께 사용합니다.
2. **SDK Tools → Show Package Details**에서 **NDK (Side by side)**와 **CMake** 버전을 선택하고 **Apply**를 누릅니다. 이미 필요한 버전이 있다면 다시 설치하지 않습니다. SDK Manager에서 설치한 CMake에는 Ninja가 포함되어 있어 별도로 설치할 필요가 없습니다.
3. Flutter 앱을 빌드할 때는 **Android SDK Command-line Tools (latest)**, **Android SDK Platform-Tools**, **Android SDK Build-Tools**, 그리고 **SDK Platforms**에서 앱의 `compileSdk`에 맞는 플랫폼이 필요합니다. 에뮬레이터는 실기기 대신 에뮬레이터에서 실행할 때만 필요합니다.

| 도구 | 설정 예시 | 선택 기준 |
|---|---|---|
| Flutter SDK | 3.50.3 stable | 기존 Flutter 앱이 버전을 고정했다면 앱 설정을 따릅니다. |
| Android NDK | 29.0.13599879 | 설치된 29 버전으로 `.so`를 빌드할 수 있습니다. Flutter 3.50.3의 기본값은 28.2.13676358이지만, 독립적인 `.so` 빌드에 그 버전을 추가로 설치할 필요는 없습니다. |
| CMake / Ninja | 4.1.2 / 1.12.1 | SDK Manager의 CMake 목록에서 버전을 직접 선택합니다. 오래된 3.6은 이 가이드의 빌드 도구로 사용하지 않습니다. |

Flutter 앱이 Gradle에서 네이티브 코드도 직접 빌드한다면 앱의 `android\app\build.gradle.kts`에 지정된 `ndkVersion`을 확인합니다. `ndkVersion = flutter.ndkVersion`을 쓰면 Flutter SDK의 기본값을 따릅니다. 앱의 플러그인과 빌드 설정이 NDK 29를 지원한다면 `android` 블록에 `ndkVersion = "29.0.13599879"`를 지정해 설치된 버전을 재사용할 수 있습니다. 미리 빌드한 `.so`만 패키징할 때는 그 파일 때문에 앱의 `ndkVersion`을 바꿀 필요는 없습니다.

## 4. 설치 확인

Flutter 앱 개발 환경은 새 PowerShell에서 확인합니다. Android 라이선스가 남아 있으면 내용을 검토하고 동의한 뒤 `flutter doctor`를 다시 실행합니다.

```powershell
flutter doctor
flutter doctor --android-licenses
```

`.so` 빌드 도구는 SDK 아래에 바로 접근해 확인할 수 있습니다. SDK Manager의 설치 위치나 선택한 버전이 다르면 아래 경로를 바꿉니다.

```powershell
$sdk = Join-Path $env:LOCALAPPDATA 'Android\Sdk'
$cmakeBin = Join-Path $sdk 'cmake\4.1.2\bin'
$toolchain = Join-Path $sdk 'ndk\29.0.13599879\build\cmake\android.toolchain.cmake'

& "$cmakeBin\cmake.exe" --version
& "$cmakeBin\ninja.exe" --version
Test-Path $toolchain -PathType Leaf
```

CMake와 Ninja 버전이 출력되고 `Test-Path`가 `True`이면 네이티브 빌드 도구가 준비된 상태입니다. 저장소에는 CMake 프로젝트와 Android preset이 준비되어 있습니다. `android-arm64`는 실기기용이고 `android-x86_64`는 x86_64 에뮬레이터용입니다. 저장소 루트에서 다음 한 명령으로 두 라이브러리를 구성·빌드하고, Flutter 프로젝트 인계 폴더까지 생성할 수 있습니다.

```powershell
$env:Path = "$cmakeBin;$env:Path"
cmake --workflow --preset flutter-android-handoff
```

빌드 산출물은 `build\android-arm64\libmorseconverter.so`와 `build\android-x86_64\libmorseconverter.so`입니다. 공통 설정은 숨김 preset `android-base`에 있으며 NDK 29.0.13599879, Android API 21, `c++_static`, Release 빌드를 사용합니다. Flutter 앱의 `minSdk`가 21보다 높으면 `android-base`의 `ANDROID_PLATFORM`을 그 API 수준으로 올립니다. 다른 PC에서 NDK 버전이 다르면 preset의 툴체인 경로를 바꾸고, CMake 버전이나 설치 위치가 다르면 `$cmakeBin`을 해당 SDK 설치 경로에 맞춥니다.

workflow가 `.so`에서 디버그 심볼을 제거한 뒤 Flutter 프로젝트에 넘길 파일을 `dist\flutter`에 모읍니다.

`dist\flutter`에는 `android\app\src\main\jniLibs\<ABI>\libmorseconverter.so`, `assets\codebooks\*.json`, `lib\native\morse_converter.dart`, `README.md`, `native_reference`(헤더와 상세 연동 가이드)가 생성됩니다. README의 Copilot 작업 지시에 따라 기존 Flutter 프로젝트에 해당 폴더들을 병합합니다. 앱에서 사용하는 상세 내용은 [Flutter FFI Android 연동 가이드](FLUTTER_FFI_ANDROID_GUIDE.md)를 참고합니다.
