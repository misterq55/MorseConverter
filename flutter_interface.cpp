#include "flutter_interface.h"

#include <algorithm>
#include <codecvt>
#include <locale>
#include <memory>
#include <string>
#include <vector>

#include "Source/HangulMorseConverter/HangulMorseConverter.h"
#include "Source/LatinAlphabetMorseConverter/LatinAlphabetMorseConverter.h"

namespace
{
std::unique_ptr<ICodeConverter> native_create_converter(int32_t language)
{
	std::unique_ptr<ICodeConverter> converter;

	if (language == NATIVE_MORSE_LANGUAGE_ENGLISH)
		converter.reset(new FLatinAlphabetMorseConverter());
	else if (language == NATIVE_MORSE_LANGUAGE_KOREAN)
		converter.reset(new FHangulMorseConverter());
	else
		return nullptr;

	// Temporary path-based init until the handle API replaces it (5-2).
	const std::vector<FCodeBookPath> paths = {
		{ ECodeBookId::EnglishMorse, "Json/MorseEnglishCodeBook.json" },
		{ ECodeBookId::KoreanMorse, "Json/MorseKoreanCodeBook.json" },
		{ ECodeBookId::KoreanFirstConsonant, "Json/KoreanConsonantLetterCodeBook.json" },
		{ ECodeBookId::KoreanMiddleVowel, "Json/KoreanMiddleVowerLetterCodeBook.json" },
		{ ECodeBookId::KoreanLastConsonant, "Json/KoreanLastConsonantLetterCodeBook.json" },
		{ ECodeBookId::KoreanJaeumOnly, "Json/KoreanLastJaeumLetterCodeBook.json" },
		{ ECodeBookId::KoreanMoeumOnly, "Json/KoreanMoeumLetterCodeBook.json" },
	};

	if (converter->Initilize(paths) != ECodeBookStatus::Ok)
		return nullptr;

	return converter;
}

NativeMorseStatus native_convert(
	const uint8_t* input,
	size_t inputSize,
	int32_t language,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize,
	bool decode)
{
	if (outputSize == nullptr || (input == nullptr && inputSize != 0) ||
		(output == nullptr && outputCapacity != 0))
		return NATIVE_MORSE_STATUS_INVALID_ARGUMENT;

	*outputSize = 0;

	if (language != NATIVE_MORSE_LANGUAGE_ENGLISH &&
		language != NATIVE_MORSE_LANGUAGE_KOREAN)
		return NATIVE_MORSE_STATUS_INVALID_LANGUAGE;

	if (inputSize == 0)
		return NATIVE_MORSE_STATUS_OK;

	try
	{
		std::wstring_convert<std::codecvt_utf8<wchar_t>> utf8Converter;
		const char* inputBytes = reinterpret_cast<const char*>(input);
		std::wstring inputString;
		try
		{
			inputString = utf8Converter.from_bytes(inputBytes, inputBytes + inputSize);
		}
		catch (const std::range_error&)
		{
			return NATIVE_MORSE_STATUS_INVALID_UTF8;
		}

		std::unique_ptr<ICodeConverter> converter = native_create_converter(language);
		if (!converter)
			return NATIVE_MORSE_STATUS_CONVERSION_ERROR;

		std::wstring result = decode
			? converter->Decode(inputString)
			: converter->Encode(inputString);

		while (!result.empty() && result.back() == L'\0')
			result.pop_back();

		const std::string resultUtf8 = utf8Converter.to_bytes(result);
		*outputSize = resultUtf8.size();

		if (outputCapacity < *outputSize)
			return NATIVE_MORSE_STATUS_BUFFER_TOO_SMALL;

		if (*outputSize != 0)
			std::copy(resultUtf8.begin(), resultUtf8.end(), output);

		return NATIVE_MORSE_STATUS_OK;
	}
	catch (...)
	{
		*outputSize = 0;
		return NATIVE_MORSE_STATUS_CONVERSION_ERROR;
	}
}
}

extern "C" NativeMorseStatus native_ConvertFromMorseCode(
	const uint8_t* morseUtf8,
	size_t morseSize,
	int32_t language,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize)
{
	return native_convert(
		morseUtf8, morseSize, language, output, outputCapacity, outputSize, true);
}

extern "C" NativeMorseStatus native_ConvertToMorseCode(
	const uint8_t* inputUtf8,
	size_t inputSize,
	int32_t language,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize)
{
	return native_convert(
		inputUtf8, inputSize, language, output, outputCapacity, outputSize, false);
}
