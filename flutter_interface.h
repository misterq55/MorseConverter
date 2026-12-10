#pragma once

#include <algorithm>
#include <codecvt>
#include <locale>
#include <memory>
#include <string>

#include "Source/HangulMorseConverter/HangulMorseConverter.h"
#include "Source/LatinAlphabetMorseConverter/LatinAlphabetMorseConverter.h"

// Values passed from Dart as the `language` argument.
enum NativeMorseLanguage
{
	NATIVE_MORSE_LANGUAGE_ENGLISH = 0,
	NATIVE_MORSE_LANGUAGE_KOREAN = 1,
};

namespace
{
std::wstring native_from_utf8(const char* input)
{
	std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
	return converter.from_bytes(input);
}

char* native_to_utf8(std::wstring value)
{
	while (!value.empty() && value.back() == L'\0')
		value.pop_back();

	std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
	const std::string utf8 = converter.to_bytes(value);
	char* result = new char[utf8.size() + 1];
	std::copy(utf8.begin(), utf8.end(), result);
	result[utf8.size()] = '\0';
	return result;
}

std::unique_ptr<ICodeConverter> native_create_converter(int language)
{
	std::unique_ptr<ICodeConverter> converter;

	if (language == NATIVE_MORSE_LANGUAGE_ENGLISH)
		converter.reset(new FLatinAlphabetMorseConverter());
	else if (language == NATIVE_MORSE_LANGUAGE_KOREAN)
		converter.reset(new FHangulMorseConverter());
	else
		return nullptr;

	converter->Initilize();
	return converter;
}
}

extern "C" char* native_ConvertFromMorseCode(const char* morseCharArr, int language)
{
	if (morseCharArr == nullptr || morseCharArr[0] == '\0')
		return native_to_utf8(std::wstring());

	std::unique_ptr<ICodeConverter> converter = native_create_converter(language);
	if (!converter)
		return native_to_utf8(std::wstring());

	return native_to_utf8(converter->Decode(native_from_utf8(morseCharArr)));
}

extern "C" char* native_ConvertToMorseCode(const char* inputCharArr, int language)
{
	if (inputCharArr == nullptr || inputCharArr[0] == '\0')
		return native_to_utf8(std::wstring());

	std::unique_ptr<ICodeConverter> converter = native_create_converter(language);
	if (!converter)
		return native_to_utf8(std::wstring());

	return native_to_utf8(converter->Encode(native_from_utf8(inputCharArr)));
}

extern "C" void delete_allocated(char* morseCharArr)
{
	delete[] morseCharArr;
}
