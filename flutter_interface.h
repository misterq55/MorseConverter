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
};

enum
{
	NATIVE_MORSE_LANGUAGE_ENGLISH = 0,
	NATIVE_MORSE_LANGUAGE_KOREAN = 1,
};

/*
 * Input and output are UTF-8 byte spans without a required NUL terminator.
 * outputSize is required and receives the output byte count, excluding any
 * terminator. If outputCapacity is too small, no output is written and
 * BUFFER_TOO_SMALL is returned with the required size in outputSize.
 * Pass output == NULL and outputCapacity == 0 to query the required size.
 */
NativeMorseStatus native_ConvertFromMorseCode(
	const uint8_t* morseUtf8,
	size_t morseSize,
	int32_t language,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize);

NativeMorseStatus native_ConvertToMorseCode(
	const uint8_t* inputUtf8,
	size_t inputSize,
	int32_t language,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize);

#ifdef __cplusplus
}
#endif

#endif
