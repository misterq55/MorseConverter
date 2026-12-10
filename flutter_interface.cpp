#include "flutter_interface.h"

#include <algorithm>
#include <codecvt>
#include <locale>
#include <memory>
#include <new>
#include <string>

#include "Source/CodeBook/CodeBookTypes.h"
#include "Source/HangulMorseConverter/HangulMorseConverter.h"
#include "Source/LatinAlphabetMorseConverter/LatinAlphabetMorseConverter.h"

struct NativeMorseConverter
{
	std::unique_ptr<ICodeConverter> Converter;
};

namespace
{
NativeMorseStatus native_to_status(ECodeBookStatus status)
{
	switch (status)
	{
	case ECodeBookStatus::Ok:
		return NATIVE_MORSE_STATUS_OK;
	case ECodeBookStatus::MissingCodeBook:
		return NATIVE_MORSE_STATUS_MISSING_CODEBOOK;
	case ECodeBookStatus::DuplicateCodeBook:
		return NATIVE_MORSE_STATUS_DUPLICATE_CODEBOOK;
	case ECodeBookStatus::UnknownCodeBook:
		return NATIVE_MORSE_STATUS_UNKNOWN_CODEBOOK;
	case ECodeBookStatus::InvalidJson:
		return NATIVE_MORSE_STATUS_INVALID_CODEBOOK_JSON;
	default:
		return NATIVE_MORSE_STATUS_CONVERSION_ERROR;
	}
}

NativeMorseStatus native_copy_codebooks(
	const FCodeBookRawData* codeBooks,
	size_t codeBookCount,
	FCodeBookTexts& outTexts)
{
	if (codeBooks == nullptr && codeBookCount != 0)
		return NATIVE_MORSE_STATUS_INVALID_ARGUMENT;

	for (size_t i = 0; i < codeBookCount; ++i)
	{
		const FCodeBookRawData& entry = codeBooks[i];
		if (entry.data == nullptr && entry.length != 0)
			return NATIVE_MORSE_STATUS_INVALID_ARGUMENT;

		if (!IsDefinedCodeBookId(entry.id))
			return NATIVE_MORSE_STATUS_UNKNOWN_CODEBOOK;

		const ECodeBookId id = static_cast<ECodeBookId>(entry.id);
		if (outTexts.find(id) != outTexts.end())
			return NATIVE_MORSE_STATUS_DUPLICATE_CODEBOOK;

		const char* bytes = reinterpret_cast<const char*>(entry.data);
		outTexts.emplace(id, entry.length == 0 ? std::string() : std::string(bytes, entry.length));
	}

	return NATIVE_MORSE_STATUS_OK;
}

NativeMorseStatus native_convert(
	NativeMorseConverter* converter,
	const uint8_t* input,
	size_t inputSize,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize,
	bool decode)
{
	if (outputSize == nullptr)
		return NATIVE_MORSE_STATUS_INVALID_ARGUMENT;

	*outputSize = 0;

	if (converter == nullptr || !converter->Converter ||
		(input == nullptr && inputSize != 0) ||
		(output == nullptr && outputCapacity != 0))
		return NATIVE_MORSE_STATUS_INVALID_ARGUMENT;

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

		std::wstring result = decode
			? converter->Converter->Decode(inputString)
			: converter->Converter->Encode(inputString);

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

extern "C" NativeMorseStatus native_CreateConverter(
	int32_t language,
	const FCodeBookRawData* codeBooks,
	size_t codeBookCount,
	NativeMorseConverter** outConverter)
{
	if (outConverter == nullptr)
		return NATIVE_MORSE_STATUS_INVALID_ARGUMENT;

	*outConverter = nullptr;

	try
	{
		std::unique_ptr<ICodeConverter> converter;
		if (language == NATIVE_MORSE_LANGUAGE_ENGLISH)
			converter.reset(new FLatinAlphabetMorseConverter());
		else if (language == NATIVE_MORSE_LANGUAGE_KOREAN)
			converter.reset(new FHangulMorseConverter());
		else
			return NATIVE_MORSE_STATUS_INVALID_LANGUAGE;

		FCodeBookTexts texts;
		const NativeMorseStatus copyStatus = native_copy_codebooks(codeBooks, codeBookCount, texts);
		if (copyStatus != NATIVE_MORSE_STATUS_OK)
			return copyStatus;

		const NativeMorseStatus initStatus = native_to_status(converter->Initilize(texts));
		if (initStatus != NATIVE_MORSE_STATUS_OK)
			return initStatus;

		std::unique_ptr<NativeMorseConverter> handle(new NativeMorseConverter());
		handle->Converter = std::move(converter);
		*outConverter = handle.release();
		return NATIVE_MORSE_STATUS_OK;
	}
	catch (...)
	{
		return NATIVE_MORSE_STATUS_CONVERSION_ERROR;
	}
}

extern "C" void native_ReleaseConverter(NativeMorseConverter* converter)
{
	delete converter;
}

extern "C" NativeMorseStatus native_ConvertFromMorseCode(
	NativeMorseConverter* converter,
	const uint8_t* morseUtf8,
	size_t morseSize,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize)
{
	return native_convert(
		converter, morseUtf8, morseSize, output, outputCapacity, outputSize, true);
}

extern "C" NativeMorseStatus native_ConvertToMorseCode(
	NativeMorseConverter* converter,
	const uint8_t* inputUtf8,
	size_t inputSize,
	uint8_t* output,
	size_t outputCapacity,
	size_t* outputSize)
{
	return native_convert(
		converter, inputUtf8, inputSize, output, outputCapacity, outputSize, false);
}