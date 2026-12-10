#ifndef MORSE_CONVERTER_FLUTTER_INTERFACE_H
#define MORSE_CONVERTER_FLUTTER_INTERFACE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t NativeMorseStatus;

enum
{
	NATIVE_MORSE_STATUS_OK = 0,
	NATIVE_MORSE_STATUS_INVALID_ARGUMENT = 1,
	NATIVE_MORSE_STATUS_INVALID_LANGUAGE = 2,
	NATIVE_MORSE_STATUS_INVALID_UTF8 = 3,
	NATIVE_MORSE_STATUS_BUFFER_TOO_SMALL = 4,
	NATIVE_MORSE_STATUS_CONVERSION_ERROR = 5,
	NATIVE_MORSE_STATUS_MISSING_CODEBOOK = 6,
	NATIVE_MORSE_STATUS_DUPLICATE_CODEBOOK = 7,
	NATIVE_MORSE_STATUS_UNKNOWN_CODEBOOK = 8,
	NATIVE_MORSE_STATUS_INVALID_CODEBOOK_JSON = 9,
};

enum
{
	NATIVE_MORSE_LANGUAGE_ENGLISH = 0,
	NATIVE_MORSE_LANGUAGE_KOREAN = 1,
};

/* Values match ECodeBookId in Source/CodeBook/CodeBookTypes.h. */
enum
{
	NATIVE_MORSE_CODEBOOK_ENGLISH_MORSE = 0,
	NATIVE_MORSE_CODEBOOK_KOREAN_MORSE = 1,
	NATIVE_MORSE_CODEBOOK_KOREAN_FIRST_CONSONANT = 2,
	NATIVE_MORSE_CODEBOOK_KOREAN_MIDDLE_VOWEL = 3,
	NATIVE_MORSE_CODEBOOK_KOREAN_LAST_CONSONANT = 4,
	NATIVE_MORSE_CODEBOOK_KOREAN_JAEUM_ONLY = 5,
	NATIVE_MORSE_CODEBOOK_KOREAN_MOEUM_ONLY = 6,
};

/* One codebook JSON file as raw UTF-8 bytes. The bytes are copied during creation. */
typedef struct FCodeBookRawData
{
	int32_t id;
	const uint8_t* data;
	size_t length;
} FCodeBookRawData;

/* Opaque converter handle. */
typedef struct NativeMorseConverter NativeMorseConverter;

/*
 * Creates a converter for one language from codebook JSON data.
 * outConverter is required; it receives a handle only when OK is returned and
 * NULL otherwise. Codebook IDs that this language does not use are ignored.
 * Release the handle with native_ReleaseConverter.
 */
NativeMorseStatus native_CreateConverter(
	int32_t language,
	const FCodeBookRawData* codeBooks,
	size_t codeBookCount,
	NativeMorseConverter** outConverter);

/* Releases a handle. Passing NULL does nothing. */
void native_ReleaseConverter(NativeMorseConverter* converter);

/*
 * Input and output are UTF-8 byte spans without a required NUL terminator.
 * outputSize is required and receives the output byte count, excluding any
 * terminator. If outputCapacity is too small, no output is written and
 * BUFFER_TOO_SMALL is returned with the required size in outputSize.
 * Pass output == NULL and outputCapacity == 0 to query the required size.
 *
 * A handle must not be used from multiple threads or isolates at the same
 * time, and must not be released while a conversion is running.
 */
NativeMorseStatus native_ConvertFromMorseCode(
	NativeMorseConverter* converter,
	const uint8_t* morseUtf8,
	size_t morseSize,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize);

NativeMorseStatus native_ConvertToMorseCode(
	NativeMorseConverter* converter,
	const uint8_t* inputUtf8,
	size_t inputSize,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize);

#ifdef __cplusplus
}
#endif

#endif
