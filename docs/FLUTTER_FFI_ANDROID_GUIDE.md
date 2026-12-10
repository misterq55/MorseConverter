# Flutter 앱에서 Android 모스 변환 라이브러리 사용하기

이 가이드는 현재 `flutter_interface.h`의 UTF-8 버퍼 기반 API를 Flutter 앱에서 호출하는 방법을 설명합니다. Android 앱에서 실제로 실행하려면 [작업 계획](FLUTTER_FFI_ANDROID_PLAN.md)의 5·6단계(Android 이식 및 `.so` 빌드)를 먼저 완료해야 합니다. 현재 코드북은 작업 디렉터리 기준 JSON 경로와 한글 로캘에 의존하므로 기존 `.so`를 그대로 복사해 사용하지 않습니다.

## 1. Android 라이브러리 준비

1. Android NDK로 앱이 지원하는 ABI별 `.so`를 빌드합니다. 아래에서는 산출물 이름으로 `libmorseconverter.so`를 사용합니다.
2. 미리 빌드한 `.so`를 사용하는 경우 Flutter 앱의 `android\app\src\main\jniLibs\<ABI>`에 넣습니다. 예를 들어 ARM64 기기용 파일은 `android\app\src\main\jniLibs\arm64-v8a\libmorseconverter.so`에 둡니다. `x86_64` 에뮬레이터를 사용한다면 그 ABI용 파일도 따로 필요합니다.
3. 앱에 패키징된 `.so`에서 `native_ConvertToMorseCode`와 `native_ConvertFromMorseCode`가 공개 심볼인지 확인합니다. 두 심볼은 구버전에서도 이름이 같으므로, 함수 이름이 조회된다는 것만으로 새 시그니처를 지원한다고 판단하지 않습니다. **Dart 바인딩과 `.so`를 같은 버전으로 교체**해야 합니다.
4. Flutter 앱 루트에서 `flutter pub add ffi`를 실행해 Dart 예제에 필요한 패키지를 추가합니다.

## 2. FFI 호출 규약

두 변환 함수의 인자와 반환 타입은 같고, 변환 방향만 다릅니다. 앱에서 선택한 언어를 두 함수 모두에 넘깁니다. 모스 부호만으로 한글·영문을 판별하지 않으므로, 나중에 디코딩할 경우 언어 정보도 같이 보관합니다.

| C 타입·인자 | Dart FFI 타입 | 의미 |
| --- | --- | --- |
| `const uint8_t* input` | `Pointer<Uint8>` | 입력 UTF-8 바이트의 주소 |
| `size_t inputSize` | `Size` | 입력 바이트 수. Dart의 `String.length`가 아니라 `utf8.encode(text).length`를 사용합니다. |
| `int32_t language` | `Int32` | `0` = 영문, `1` = 한글 |
| `uint8_t* output` | `Pointer<Uint8>` | Flutter가 할당한 출력 버퍼의 주소. 크기 조회 시 `nullptr`을 넘깁니다. |
| `size_t outputCapacity` | `Size` | 출력 버퍼의 용량(바이트). 크기 조회 시 `0`을 넘깁니다. |
| `size_t* outputSize` | `Pointer<Size>` | 필수. 네이티브가 실제 또는 필요한 출력 바이트 수를 기록할 주소 |
| `NativeMorseStatus` 반환값 | `Int32` | 아래 상태 코드 |

| 값 | 상태 | 앱에서의 처리 |
| --- | --- | --- |
| `0` | `OK` | 출력이 있으면 정확히 `outputSize`바이트를 UTF-8로 읽습니다. 크기 조회에서 이 상태가 오면 결과는 빈 문자열입니다. |
| `1` | `INVALID_ARGUMENT` | 포인터 및 길이 인자를 확인합니다. |
| `2` | `INVALID_LANGUAGE` | 언어 값이 `0` 또는 `1`인지 확인합니다. |
| `3` | `INVALID_UTF8` | 입력 UTF-8 변환이 실패했습니다. |
| `4` | `BUFFER_TOO_SMALL` | 출력에 기록하지 않았습니다. `outputSize`가 알려 준 크기로 버퍼를 할당하고 재호출합니다. |
| `5` | `CONVERSION_ERROR` | 네이티브 변환 중 예외가 발생했습니다. |

입력·출력에 종단 NUL을 붙일 필요가 없습니다. 변환 결과를 Dart 문자열로 복사한 뒤, 입력·출력·`outputSize` 메모리는 모두 **Flutter에서 할당한 방식으로 해제**합니다. 이 API에는 `delete_allocated`가 없습니다.

## 3. Dart 래퍼 예제

```dart
import 'dart:convert';
import 'dart:ffi';

import 'package:ffi/ffi.dart';

enum MorseLanguage {
  english(0),
  korean(1);

  const MorseLanguage(this.code);
  final int code;
}

typedef _NativeConvert = Int32 Function(
  Pointer<Uint8>, Size, Int32, Pointer<Uint8>, Size, Pointer<Size>,
);
typedef _DartConvert = int Function(
  Pointer<Uint8>, int, int, Pointer<Uint8>, int, Pointer<Size>,
);

class MorseConverter {
  MorseConverter(DynamicLibrary library)
      : _encode = library.lookupFunction<_NativeConvert, _DartConvert>(
          'native_ConvertToMorseCode',
        ),
        _decode = library.lookupFunction<_NativeConvert, _DartConvert>(
          'native_ConvertFromMorseCode',
        );

  static const _ok = 0;
  static const _bufferTooSmall = 4;
  final _DartConvert _encode;
  final _DartConvert _decode;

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
        input, bytes.length, language.code, nullptr.cast<Uint8>(), 0, outputSize,
      );
      if (queryStatus == _ok) return '';
      if (queryStatus != _bufferTooSmall) {
        throw StateError('Morse $operation size query failed: $queryStatus');
      }

      final capacity = outputSize.value;
      final output = arena<Uint8>(capacity);
      final status = convert(
        input, bytes.length, language.code, output, capacity, outputSize,
      );
      if (status != _ok) {
        throw StateError('Morse $operation failed: $status');
      }
      return utf8.decode(output.asTypedList(outputSize.value));
    });
  }
}
```

Android에서 라이브러리를 한 번 열고 래퍼를 재사용합니다.

```dart
final morse = MorseConverter(DynamicLibrary.open('libmorseconverter.so'));
final encoded = morse.encode('가', MorseLanguage.korean);
final decoded = morse.decode(encoded, MorseLanguage.korean);
```

`using`은 호출이 실패해도 `Arena`의 버퍼를 해제합니다. `utf8.decode`로 Dart 문자열을 만든 뒤 반환하므로 해제된 네이티브 버퍼를 다시 읽지 않습니다. 크기 조회도 실제 변환을 수행하므로 빈 결과가 아니면 위 예제는 두 번 변환합니다. 호출이 잦다면 기존 버퍼로 먼저 호출하고 `BUFFER_TOO_SMALL`일 때만 확장해 재시도할 수 있습니다.

## 4. 앱에서 확인할 항목

- 라이브러리 로드 실패: `.so`가 앱에 패키징됐는지, 기기의 ABI 및 파일명이 맞는지 확인합니다.
- 함수 조회 실패: `.so`에 해당 함수가 공개됐는지 확인합니다. 조회는 되지만 호출이 실패하면 Dart 시그니처와 `.so` 버전이 일치하는지도 확인합니다.
- 연결 확인: `SOS`(영문)와 `가`(한글)를 각각 변환하고 같은 언어로 복원합니다. 빈 입력이 빈 결과로 돌아오는지, 작은 버퍼가 `BUFFER_TOO_SMALL`과 필요 크기를 돌려주는지도 확인합니다.
