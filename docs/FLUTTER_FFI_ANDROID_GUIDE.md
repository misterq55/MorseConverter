# Flutter 앱에서 Android 모스 변환 라이브러리 사용하기

이 가이드는 현재 `flutter_interface.h`의 핸들 기반 UTF-8 버퍼 API를 Flutter 앱에서 호출하는 방법을 설명합니다. Android 앱에서 실제로 실행하려면 [작업 계획](FLUTTER_FFI_ANDROID_PLAN.md)의 Android 이식 및 `.so` 빌드 단계를 먼저 완료해야 합니다. 코드북 JSON은 라이브러리가 파일로 읽지 않고, 앱이 asset에서 읽어 핸들을 만들 때 바이트로 넘깁니다.

## 1. Android 라이브러리 준비

Windows에서 빌드 도구를 처음 설치한다면 [개발 환경 설정 가이드](FLUTTER_FFI_ANDROID_SETUP.md)를 참고합니다.

1. Android NDK로 앱이 지원하는 ABI별 `.so`를 빌드합니다. 아래에서는 산출물 이름으로 `libmorseconverter.so`를 사용합니다.
2. 미리 빌드한 `.so`를 사용하는 경우 Flutter 앱의 `android\app\src\main\jniLibs\<ABI>`에 넣습니다. 예를 들어 ARM64 기기용 파일은 `android\app\src\main\jniLibs\arm64-v8a\libmorseconverter.so`에 둡니다. `x86_64` 에뮬레이터를 사용한다면 그 ABI용 파일도 따로 필요합니다.
3. 앱에 패키징된 `.so`에서 `native_CreateConverter`, `native_ReleaseConverter`, `native_ConvertToMorseCode`, `native_ConvertFromMorseCode`가 공개 심볼인지 확인합니다. 변환 함수 두 개는 구버전에서도 이름이 같으므로, 함수 이름이 조회된다는 것만으로 새 시그니처를 지원한다고 판단하지 않습니다. **Dart 바인딩, `.so`, 코드북 JSON을 같은 버전으로 교체**해야 합니다.
4. Flutter 앱 루트에서 `flutter pub add ffi`를 실행해 Dart 예제에 필요한 패키지를 추가합니다.
5. 저장소의 `Json` 폴더에 있는 코드북 JSON 7개를 앱의 `assets\codebooks`에 복사하고 `pubspec.yaml`에 등록합니다. 빌드하면 APK/AAB에 포함됩니다.

```yaml
flutter:
  assets:
    - assets/codebooks/
```

## 2. FFI 호출 규약

### 핸들 생성과 해제

언어별로 핸들을 하나씩 만듭니다. 생성 함수는 코드북 바이트를 내부로 복사하므로, 호출이 끝나면 앱이 넘긴 메모리를 바로 해제해도 됩니다.

| C 타입·인자 | Dart FFI 타입 | 의미 |
| --- | --- | --- |
| `int32_t language` | `Int32` | `0` = 영문, `1` = 한글 |
| `const FCodeBookRawData* codeBooks` | `Pointer<CodeBookRawData>` | 코드북 배열. 각 항목은 `{id, data, length}` |
| `size_t codeBookCount` | `Size` | 배열 항목 수 |
| `NativeMorseConverter** outConverter` | `Pointer<Pointer<NativeMorseConverter>>` | 필수. 성공하면 핸들, 실패하면 `NULL`이 기록됩니다. |

| ID | 상수 | asset 파일 | 사용 언어 |
| --- | --- | --- | --- |
| `0` | `ENGLISH_MORSE` | `MorseEnglishCodeBook.json` | 영문 |
| `1` | `KOREAN_MORSE` | `MorseKoreanCodeBook.json` | 한글 |
| `2` | `KOREAN_FIRST_CONSONANT` | `KoreanConsonantLetterCodeBook.json` | 한글 |
| `3` | `KOREAN_MIDDLE_VOWEL` | `KoreanMiddleVowerLetterCodeBook.json` | 한글 |
| `4` | `KOREAN_LAST_CONSONANT` | `KoreanLastConsonantLetterCodeBook.json` | 한글 |
| `5` | `KOREAN_JAEUM_ONLY` | `KoreanLastJaeumLetterCodeBook.json` | 한글 |
| `6` | `KOREAN_MOEUM_ONLY` | `KoreanMoeumLetterCodeBook.json` | 한글 |

상수 이름 앞에는 `NATIVE_MORSE_CODEBOOK_`이 붙습니다. 그 언어가 쓰지 않는 ID는 무시하므로, 두 핸들에 같은 7개 배열을 넘기면 됩니다. 핸들은 `native_ReleaseConverter`로 해제하며, `NULL`을 넘기면 아무 일도 하지 않습니다.

### 변환

두 변환 함수의 인자와 반환 타입은 같고, 변환 방향만 다릅니다. 언어는 핸들이 정하므로 변환 함수에는 언어 인자가 없습니다. 모스 부호만으로 한글·영문을 판별하지 않으므로, 나중에 디코딩할 경우 언어 정보도 같이 보관합니다.

| C 타입·인자 | Dart FFI 타입 | 의미 |
| --- | --- | --- |
| `NativeMorseConverter* converter` | `Pointer<NativeMorseConverter>` | 사용할 언어의 핸들 |
| `const uint8_t* input` | `Pointer<Uint8>` | 입력 UTF-8 바이트의 주소 |
| `size_t inputSize` | `Size` | 입력 바이트 수. Dart의 `String.length`가 아니라 `utf8.encode(text).length`를 사용합니다. |
| `uint8_t* output` | `Pointer<Uint8>` | Flutter가 할당한 출력 버퍼의 주소. 크기 조회 시 `nullptr`을 넘깁니다. |
| `size_t outputCapacity` | `Size` | 출력 버퍼의 용량(바이트). 크기 조회 시 `0`을 넘깁니다. |
| `size_t* outputSize` | `Pointer<Size>` | 필수. 네이티브가 실제 또는 필요한 출력 바이트 수를 기록할 주소 |
| `NativeMorseStatus` 반환값 | `Int32` | 아래 상태 코드 |

### 상태 코드

| 값 | 상태 | 앱에서의 처리 |
| --- | --- | --- |
| `0` | `OK` | 출력이 있으면 정확히 `outputSize`바이트를 UTF-8로 읽습니다. 크기 조회에서 이 상태가 오면 결과는 빈 문자열입니다. |
| `1` | `INVALID_ARGUMENT` | 포인터·길이 인자나 핸들이 `NULL`인지 확인합니다. |
| `2` | `INVALID_LANGUAGE` | 핸들 생성 시 언어 값이 `0` 또는 `1`인지 확인합니다. |
| `3` | `INVALID_UTF8` | 입력 UTF-8 변환이 실패했습니다. |
| `4` | `BUFFER_TOO_SMALL` | 출력에 기록하지 않았습니다. `outputSize`가 알려 준 크기로 버퍼를 할당하고 재호출합니다. |
| `5` | `CONVERSION_ERROR` | 네이티브 처리 중 예외가 발생했습니다. |
| `6` | `MISSING_CODEBOOK` | 그 언어에 필요한 코드북이 배열에 없습니다. |
| `7` | `DUPLICATE_CODEBOOK` | 같은 ID가 두 번 들어왔습니다. |
| `8` | `UNKNOWN_CODEBOOK` | 정의되지 않은 ID입니다. 대개 Dart 바인딩과 `.so` 버전이 맞지 않는 경우입니다. |
| `9` | `INVALID_CODEBOOK_JSON` | 코드북 JSON을 파싱할 수 없거나 형식이 맞지 않습니다. |

입력·출력에 종단 NUL을 붙일 필요가 없습니다. 변환 결과를 Dart 문자열로 복사한 뒤, 입력·출력·`outputSize` 메모리는 모두 **Flutter에서 할당한 방식으로 해제**합니다. 이 API에는 `delete_allocated`가 없습니다.

### 사용 조건

- 같은 핸들을 여러 isolate나 스레드에서 동시에 사용하지 않습니다.
- 변환 중에 그 핸들을 해제하지 않습니다.
- 해제한 핸들을 다시 쓰거나 두 번 해제하지 않습니다.

## 3. Dart 래퍼 예제

```dart
import 'dart:convert';
import 'dart:ffi';
import 'dart:typed_data';

import 'package:ffi/ffi.dart';
import 'package:flutter/services.dart';

enum MorseLanguage {
  english(0),
  korean(1);

  const MorseLanguage(this.code);
  final int code;
}

final class NativeMorseConverter extends Opaque {}

final class CodeBookRawData extends Struct {
  @Int32()
  external int id;
  external Pointer<Uint8> data;
  @Size()
  external int length;
}

typedef _NativeCreate = Int32 Function(
  Int32, Pointer<CodeBookRawData>, Size, Pointer<Pointer<NativeMorseConverter>>,
);
typedef _DartCreate = int Function(
  int, Pointer<CodeBookRawData>, int, Pointer<Pointer<NativeMorseConverter>>,
);
typedef _NativeRelease = Void Function(Pointer<NativeMorseConverter>);
typedef _DartRelease = void Function(Pointer<NativeMorseConverter>);
typedef _NativeConvert = Int32 Function(
  Pointer<NativeMorseConverter>, Pointer<Uint8>, Size, Pointer<Uint8>, Size,
  Pointer<Size>,
);
typedef _DartConvert = int Function(
  Pointer<NativeMorseConverter>, Pointer<Uint8>, int, Pointer<Uint8>, int,
  Pointer<Size>,
);

// ID 순서는 flutter_interface.h의 NATIVE_MORSE_CODEBOOK_* 값과 같습니다.
const _codeBookAssets = [
  'assets/codebooks/MorseEnglishCodeBook.json',
  'assets/codebooks/MorseKoreanCodeBook.json',
  'assets/codebooks/KoreanConsonantLetterCodeBook.json',
  'assets/codebooks/KoreanMiddleVowerLetterCodeBook.json',
  'assets/codebooks/KoreanLastConsonantLetterCodeBook.json',
  'assets/codebooks/KoreanLastJaeumLetterCodeBook.json',
  'assets/codebooks/KoreanMoeumLetterCodeBook.json',
];

/// 영문·한글 핸들을 함께 소유합니다. 사용이 끝나면 dispose를 호출합니다.
class MorseConverter {
  MorseConverter._(
    this._release, this._encode, this._decode, this._english, this._korean,
  );

  static const _ok = 0;
  static const _bufferTooSmall = 4;
  final _DartRelease _release;
  final _DartConvert _encode;
  final _DartConvert _decode;
  final Pointer<NativeMorseConverter> _english;
  final Pointer<NativeMorseConverter> _korean;
  bool _disposed = false;

  static Future<MorseConverter> create(DynamicLibrary library) async {
    final createFn = library.lookupFunction<_NativeCreate, _DartCreate>(
      'native_CreateConverter',
    );
    final release = library.lookupFunction<_NativeRelease, _DartRelease>(
      'native_ReleaseConverter',
    );
    final encode = library.lookupFunction<_NativeConvert, _DartConvert>(
      'native_ConvertToMorseCode',
    );
    final decode = library.lookupFunction<_NativeConvert, _DartConvert>(
      'native_ConvertFromMorseCode',
    );

    final assets = <Uint8List>[];
    for (final path in _codeBookAssets) {
      final data = await rootBundle.load(path);
      assets.add(data.buffer.asUint8List(data.offsetInBytes, data.lengthInBytes));
    }

    return using((arena) {
      final codeBooks = arena<CodeBookRawData>(assets.length);
      for (var i = 0; i < assets.length; ++i) {
        final bytes = arena<Uint8>(assets[i].length);
        bytes.asTypedList(assets[i].length).setAll(0, assets[i]);
        codeBooks[i]
          ..id = i
          ..data = bytes
          ..length = assets[i].length;
      }

      Pointer<NativeMorseConverter> createOne(MorseLanguage language) {
        final out = arena<Pointer<NativeMorseConverter>>();
        final status = createFn(language.code, codeBooks, assets.length, out);
        if (status != _ok) {
          throw StateError('Morse ${language.name} create failed: $status');
        }
        return out.value;
      }

      final english = createOne(MorseLanguage.english);
      try {
        final korean = createOne(MorseLanguage.korean);
        return MorseConverter._(release, encode, decode, english, korean);
      } catch (_) {
        release(english);
        rethrow;
      }
    });
  }

  void dispose() {
    if (_disposed) return;
    _disposed = true;
    _release(_english);
    _release(_korean);
  }

  String encode(String text, MorseLanguage language) =>
      _convert(_encode, 'encode', text, language);

  String decode(String morse, MorseLanguage language) =>
      _convert(_decode, 'decode', morse, language);

  String _convert(
    _DartConvert convert,
    String operation,
    String text,
    MorseLanguage language,
  ) {
    if (_disposed) throw StateError('MorseConverter is disposed');
    final handle = language == MorseLanguage.english ? _english : _korean;
    final bytes = utf8.encode(text);
    return using((arena) {
      final input = bytes.isEmpty
          ? nullptr.cast<Uint8>()
          : arena<Uint8>(bytes.length);
      if (bytes.isNotEmpty) {
        input.asTypedList(bytes.length).setAll(0, bytes);
      }
      final outputSize = arena<Size>();

      final queryStatus = convert(
        handle, input, bytes.length, nullptr.cast<Uint8>(), 0, outputSize,
      );
      if (queryStatus == _ok) return '';
      if (queryStatus != _bufferTooSmall) {
        throw StateError('Morse $operation size query failed: $queryStatus');
      }

      final capacity = outputSize.value;
      final output = arena<Uint8>(capacity);
      final status = convert(
        handle, input, bytes.length, output, capacity, outputSize,
      );
      if (status != _ok) {
        throw StateError('Morse $operation failed: $status');
      }
      return utf8.decode(output.asTypedList(outputSize.value));
    });
  }
}
```

Android에서 라이브러리를 한 번 열고 래퍼를 재사용합니다. 앱 종료 등 더 이상 쓰지 않을 때 `dispose`를 호출합니다.

```dart
final morse = await MorseConverter.create(
  DynamicLibrary.open('libmorseconverter.so'),
);
final encoded = morse.encode('가', MorseLanguage.korean);
final decoded = morse.decode(encoded, MorseLanguage.korean);
morse.dispose();
```

생성 함수가 코드북 바이트를 복사하므로, `create`가 끝나면 `Arena`의 코드북 버퍼를 해제해도 됩니다. 한글 핸들 생성이 실패하면 이미 만든 영문 핸들을 해제합니다. `dispose` 호출을 놓칠 수 있다면 `NativeFinalizer`를 보조 수단으로 붙일 수 있지만, 해제 시점이 보장되지 않으므로 명시적 `dispose`를 기본으로 합니다.

`using`은 호출이 실패해도 `Arena`의 버퍼를 해제합니다. `utf8.decode`로 Dart 문자열을 만든 뒤 반환하므로 해제된 네이티브 버퍼를 다시 읽지 않습니다. 크기 조회도 실제 변환을 수행하므로 빈 결과가 아니면 위 예제는 두 번 변환합니다. 호출이 잦다면 기존 버퍼로 먼저 호출하고 `BUFFER_TOO_SMALL`일 때만 확장해 재시도할 수 있습니다.

## 4. 앱에서 확인할 항목

- 라이브러리 로드 실패: `.so`가 앱에 패키징됐는지, 기기의 ABI 및 파일명이 맞는지 확인합니다.
- asset 로드 실패: `pubspec.yaml`의 asset 경로와 파일명을 확인합니다.
- 핸들 생성 실패: 상태 코드 `6`~`9`는 코드북 배열·ID·JSON 문제입니다. 위 상태 코드 표를 참고합니다.
- 함수 조회 실패: `.so`에 해당 함수가 공개됐는지 확인합니다. 조회는 되지만 호출이 실패하면 Dart 시그니처와 `.so` 버전이 일치하는지도 확인합니다.
- 연결 확인: `SOS`(영문)와 `가`(한글)를 각각 변환하고 같은 언어로 복원합니다. 빈 입력이 빈 결과로 돌아오는지, 작은 버퍼가 `BUFFER_TOO_SMALL`과 필요 크기를 돌려주는지도 확인합니다.
