#include "../flutter_interface.h"
#include "../Source/BinaryConverter/BinaryConverter.h"
#include "../Source/CodeBook/CodeBookLoader.h"
#include "../Source/HangulMorseConverter/HangulMorseConverter.h"
#include "../Source/HangulParser/HangulParser.h"
#include "../Source/LatinAlphabetMorseConverter/LatinAlphabetMorseConverter.h"

#include <codecvt>
#include <iostream>
#include <locale>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
  void require(bool condition, const char* message)
  {
    if (!condition)
      throw std::runtime_error(message);
  }

  std::string convert(bool toMorse, const std::string& input, int32_t language)
  {
    const auto function = toMorse ? native_ConvertToMorseCode : native_ConvertFromMorseCode;
    const auto* bytes = reinterpret_cast<const uint8_t*>(input.data());
    size_t required = 0;
    const auto status = function(bytes, input.size(), language, nullptr, 0, &required);
    require(status == (required == 0 ? NATIVE_MORSE_STATUS_OK : NATIVE_MORSE_STATUS_BUFFER_TOO_SMALL),
      "Unexpected size-query status");

    std::vector<uint8_t> output(required + 1, 0xA5);
    if (required != 0)
    {
      size_t shortSize = 0;
      require(function(bytes, input.size(), language, output.data(), required - 1, &shortSize)
        == NATIVE_MORSE_STATUS_BUFFER_TOO_SMALL, "Short buffer was accepted");
      require(shortSize == required, "Short-buffer size is incorrect");
      for (uint8_t byte : output)
        require(byte == 0xA5, "Short buffer was modified");
    }

    size_t written = 0;
    require(function(bytes, input.size(), language, output.data(), required, &written)
      == NATIVE_MORSE_STATUS_OK, "Conversion failed");
    require(written == required && output[required] == 0xA5, "Output size or boundary is incorrect");
    const std::string result(reinterpret_cast<const char*>(output.data()), written);
    require(result.find('\0') == std::string::npos, "Output contains a NUL");
    return result;
  }

  std::vector<FCodeBookPath> defaultCodeBookPaths()
  {
    return {
      { ECodeBookId::EnglishMorse, "Json/MorseEnglishCodeBook.json" },
      { ECodeBookId::KoreanMorse, "Json/MorseKoreanCodeBook.json" },
      { ECodeBookId::KoreanFirstConsonant, "Json/KoreanConsonantLetterCodeBook.json" },
      { ECodeBookId::KoreanMiddleVowel, "Json/KoreanMiddleVowerLetterCodeBook.json" },
      { ECodeBookId::KoreanLastConsonant, "Json/KoreanLastConsonantLetterCodeBook.json" },
      { ECodeBookId::KoreanJaeumOnly, "Json/KoreanLastJaeumLetterCodeBook.json" },
      { ECodeBookId::KoreanMoeumOnly, "Json/KoreanMoeumLetterCodeBook.json" },
    };
  }

  void testCodeBookInitialization()
  {
    const auto paths = defaultCodeBookPaths();

    FLatinAlphabetMorseConverter englishConverter;
    ICodeConverter& english = englishConverter;
    require(english.Initilize(paths) == ECodeBookStatus::Ok, "Unused codebook IDs were not ignored");
    const std::wstring helloMorse = english.Encode(L"HELLO");

    require(english.Initilize(FCodeBookTexts()) == ECodeBookStatus::MissingCodeBook,
      "Missing English codebook was accepted");
    for (const char* text : { "{ not json", "[]", "{\"fromCode\": []}", "{\"fromCode\": {\"0\": \"x\"}}" })
    {
      FCodeBookTexts texts;
      texts[ECodeBookId::EnglishMorse] = text;
      require(english.Initilize(texts) == ECodeBookStatus::InvalidJson, "Invalid codebook JSON was accepted");
    }
    require(english.Encode(L"HELLO") == helloMorse, "Failed initialization changed the converter state");

    auto withoutMiddleVowel = paths;
    withoutMiddleVowel.erase(withoutMiddleVowel.begin() + 3);
    FHangulMorseConverter koreanConverter;
    ICodeConverter& korean = koreanConverter;
    require(korean.Initilize(withoutMiddleVowel) == ECodeBookStatus::MissingCodeBook,
      "Missing parser codebook was accepted");

    auto duplicated = paths;
    duplicated.push_back(paths[0]);
    require(korean.Initilize(duplicated) == ECodeBookStatus::DuplicateCodeBook, "Duplicate codebook was accepted");

    auto unknown = paths;
    unknown.push_back({ static_cast<ECodeBookId>(99), paths[0].Path });
    require(korean.Initilize(unknown) == ECodeBookStatus::UnknownCodeBook, "Unknown codebook ID was accepted");

    auto missingFile = paths;
    missingFile[1].Path = "Json/DoesNotExist.json";
    require(korean.Initilize(missingFile) == ECodeBookStatus::FileReadFailed, "Missing file was accepted");

    FBinaryConverter binaryConverter;
    ICodeConverter& binary = binaryConverter;
    require(binary.Initilize(FCodeBookTexts()) == ECodeBookStatus::Ok, "Binary converter rejected an empty map");
  }
}

int main()
{
  try
  {
    std::wstring_convert<std::codecvt_utf8<wchar_t>> utf8;
    size_t passed = 0;
    const auto roundTrip = [&](const std::wstring& text, int32_t language)
    {
      const auto input = utf8.to_bytes(text);
      const auto morse = convert(true, input, language);
      if (convert(false, morse, language) != input)
      {
        std::cerr << "Round-trip mismatch: " << input << '\n';
        throw std::runtime_error("Round-trip mismatch");
      }
      ++passed;
    };

    for (int codePoint = 0xAC00; codePoint <= 0xD7A3; ++codePoint)
      roundTrip(std::wstring(1, static_cast<wchar_t>(codePoint)), NATIVE_MORSE_LANGUAGE_KOREAN);
    for (int codePoint = 0x3131; codePoint <= 0x3163; ++codePoint)
      roundTrip(std::wstring(1, static_cast<wchar_t>(codePoint)), NATIVE_MORSE_LANGUAGE_KOREAN);

    for (const auto* text : {
      L"\uC548\uB155\uD558\uC138\uC694 \uBC18\uAC11\uC2B5\uB2C8\uB2E4",
      L"\uBAA8\uC2A4 \uBD80\uD638 \uBCC0\uD658\uAE30",
      L"\uB2ED \uAC12 \uC0B6 \uC77D\uB2E4" })
      roundTrip(text, NATIVE_MORSE_LANGUAGE_KOREAN);

    require(passed == 11226, "Unexpected Korean test coverage");
    roundTrip(L"HELLO WORLD", NATIVE_MORSE_LANGUAGE_ENGLISH);
    roundTrip(L"", NATIVE_MORSE_LANGUAGE_KOREAN);
    roundTrip(L"", NATIVE_MORSE_LANGUAGE_ENGLISH);

    FHangulParser parserConverter;
    ICodeConverter& parser = parserConverter;
    require(parser.Initilize(defaultCodeBookPaths()) == ECodeBookStatus::Ok, "Parser initialization failed");
    require(parser.Encode(L"\uAC54") == L"\u3131\u3151\u3163|", "Incorrect vowel decomposition");
    require(parser.Encode(L"\uACC4") == L"\u3131\u3155\u3163|", "Incorrect vowel decomposition");
    const auto yae = convert(true, utf8.to_bytes(L"\u3152"), NATIVE_MORSE_LANGUAGE_KOREAN);
    const auto ye = convert(true, utf8.to_bytes(L"\u3156"), NATIVE_MORSE_LANGUAGE_KOREAN);
    require(yae == ". .   . . -" && ye == ". . .   . . -", "Unexpected compound vowel Morse");
    testCodeBookInitialization();

    std::cout << "PASS: 11226 Korean round trips, English, empty input, compound vowels, "
      "FFI buffer contracts, and codebook initialization errors.\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << "FAIL: " << error.what() << '\n';
    return 1;
  }
}
