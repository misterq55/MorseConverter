#ifndef MORSE_CONVERTER_FLUTTER_INTERFACE_H
#define MORSE_CONVERTER_FLUTTER_INTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif

/* language: 0 = English, 1 = Korean. */
char* native_ConvertFromMorseCode(const char* morseCharArr, int language);
char* native_ConvertToMorseCode(const char* inputCharArr, int language);
void delete_allocated(char* morseCharArr);

#ifdef __cplusplus
}
#endif

#endif
