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

  std::string convert(bool toMorse, const std::string& input, NativeMorseConverter* converter)
  {
    const auto function = toMorse ? native_ConvertToMorseCode : native_ConvertFromMorseCode;
    const auto* bytes = reinterpret_cast<const uint8_t*>(input.data());
    size_t required = 0;
    const auto status = function(converter, bytes, input.size(), nullptr, 0, &required);
    require(status == (required == 0 ? NATIVE_MORSE_STATUS_OK : NATIVE_MORSE_STATUS_BUFFER_TOO_SMALL),
      "Unexpected size-query status");

    std::vector<uint8_t> output(required + 1, 0xA5);
    if (required != 0)
    {
      size_t shortSize = 0;
      require(function(converter, bytes, input.size(), output.data(), required - 1, &shortSize)
        == NATIVE_MORSE_STATUS_BUFFER_TOO_SMALL, "Short buffer was accepted");
      require(shortSize == required, "Short-buffer size is incorrect");
      for (uint8_t byte : output)
        require(byte == 0xA5, "Short buffer was modified");
    }

    size_t written = 0;
    require(function(converter, bytes, input.size(), output.data(), required, &written)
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

  // Mimics Flutter: raw JSON bytes per ID, owned by the caller.
  struct FRawCodeBooks
  {
    FCodeBookTexts Texts;
    std::vector<FCodeBookRawData> Entries;

    FRawCodeBooks() = default;
    FRawCodeBooks(const FRawCodeBooks&) = delete;
    FRawCodeBooks& operator=(const FRawCodeBooks&) = delete;
    FRawCodeBooks(FRawCodeBooks&&) = default;
    FRawCodeBooks& operator=(FRawCodeBooks&&) = default;

    void add(int32_t InId, const std::string& InText)
    {
      Storage.push_back(InText);
      Entries.push_back({ InId, nullptr, 0 });
      refresh();
    }

  private:
    std::vector<std::string> Storage;

    void refresh()
    {
      for (size_t i = 0; i < Entries.size(); ++i)
      {
        Entries[i].data = reinterpret_cast<const uint8_t*>(Storage[i].data());
        Entries[i].length = Storage[i].size();
      }
    }
  };

  FRawCodeBooks loadRawCodeBooks()
  {
    FCodeBookTexts texts;
    require(LoadCodeBookFiles(defaultCodeBookPaths(), texts) == ECodeBookStatus::Ok, "Failed to read codebooks");

    FRawCodeBooks raw;
    raw.Texts = texts;
    for (const auto& entry : texts)
      raw.add(static_cast<int32_t>(entry.first), entry.second);
    return raw;
  }

  struct FHandle
  {
    NativeMorseConverter* Converter = nullptr;
    ~FHandle() { native_ReleaseConverter(Converter); }
  };

  NativeMorseStatus create(int32_t language, const FRawCodeBooks& raw, FHandle& outHandle)
  {
    return native_CreateConverter(language, raw.Entries.data(), raw.Entries.size(), &outHandle.Converter);
  }

  void requireCreateFails(int32_t language, const FRawCodeBooks& raw, NativeMorseStatus expected, const char* message)
  {
    FHandle handle;
    handle.Converter = reinterpret_cast<NativeMorseConverter*>(&handle);
    const NativeMorseStatus status = native_CreateConverter(
      language, raw.Entries.data(), raw.Entries.size(), &handle.Converter);
    const bool cleared = handle.Converter == nullptr;
    if (status != NATIVE_MORSE_STATUS_OK)
      handle.Converter = nullptr;
    require(status == expected, message);
    require(cleared, "Failed creation did not clear the handle");
  }

  void testFfiHandles(const FRawCodeBooks& raw)
  {
    require(native_CreateConverter(NATIVE_MORSE_LANGUAGE_KOREAN, raw.Entries.data(), raw.Entries.size(), nullptr)
      == NATIVE_MORSE_STATUS_INVALID_ARGUMENT, "Null output handle was accepted");
    {
      FHandle handle;
      require(native_CreateConverter(NATIVE_MORSE_LANGUAGE_KOREAN, nullptr, 1, &handle.Converter)
        == NATIVE_MORSE_STATUS_INVALID_ARGUMENT, "Null codebook array was accepted");
    }
    requireCreateFails(99, raw, NATIVE_MORSE_STATUS_INVALID_LANGUAGE, "Invalid language was accepted");
    requireCreateFails(NATIVE_MORSE_LANGUAGE_KOREAN, FRawCodeBooks(), NATIVE_MORSE_STATUS_MISSING_CODEBOOK,
      "Missing codebooks were accepted");

    FRawCodeBooks englishOnly;
    englishOnly.add(NATIVE_MORSE_CODEBOOK_ENGLISH_MORSE, raw.Texts.at(ECodeBookId::EnglishMorse));
    requireCreateFails(NATIVE_MORSE_LANGUAGE_KOREAN, englishOnly, NATIVE_MORSE_STATUS_MISSING_CODEBOOK,
      "Korean converter accepted English-only data");
    {
      FHandle english;
      require(create(NATIVE_MORSE_LANGUAGE_ENGLISH, englishOnly, english) == NATIVE_MORSE_STATUS_OK,
        "English converter rejected English-only data");
    }

    FRawCodeBooks duplicated = loadRawCodeBooks();
    duplicated.add(NATIVE_MORSE_CODEBOOK_ENGLISH_MORSE, raw.Texts.at(ECodeBookId::EnglishMorse));
    requireCreateFails(NATIVE_MORSE_LANGUAGE_ENGLISH, duplicated, NATIVE_MORSE_STATUS_DUPLICATE_CODEBOOK,
      "Duplicate codebook was accepted");

    FRawCodeBooks unknown = loadRawCodeBooks();
    unknown.add(99, "{}");
    requireCreateFails(NATIVE_MORSE_LANGUAGE_ENGLISH, unknown, NATIVE_MORSE_STATUS_UNKNOWN_CODEBOOK,
      "Unknown codebook ID was accepted");

    FRawCodeBooks invalidJson;
    invalidJson.add(NATIVE_MORSE_CODEBOOK_ENGLISH_MORSE, "{ not json");
    requireCreateFails(NATIVE_MORSE_LANGUAGE_ENGLISH, invalidJson, NATIVE_MORSE_STATUS_INVALID_CODEBOOK_JSON,
      "Invalid codebook JSON was accepted");

    size_t outputSize = 123;
    const uint8_t input[] = { 'A' };
    require(native_ConvertToMorseCode(nullptr, input, 1, nullptr, 0, &outputSize)
      == NATIVE_MORSE_STATUS_INVALID_ARGUMENT && outputSize == 0, "Null handle was accepted");
    native_ReleaseConverter(nullptr);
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
    const FRawCodeBooks rawCodeBooks = loadRawCodeBooks();
    FHandle englishHandle;
    FHandle koreanHandle;
    require(create(NATIVE_MORSE_LANGUAGE_ENGLISH, rawCodeBooks, englishHandle) == NATIVE_MORSE_STATUS_OK,
      "English handle creation failed");
    require(create(NATIVE_MORSE_LANGUAGE_KOREAN, rawCodeBooks, koreanHandle) == NATIVE_MORSE_STATUS_OK,
      "Korean handle creation failed");
    NativeMorseConverter* const english = englishHandle.Converter;
    NativeMorseConverter* const korean = koreanHandle.Converter;

    size_t passed = 0;
    const auto roundTrip = [&](const std::wstring& text, NativeMorseConverter* converter)
    {
      const auto input = utf8.to_bytes(text);
      const auto morse = convert(true, input, converter);
      if (convert(false, morse, converter) != input)
      {
        std::cerr << "Round-trip mismatch: " << input << '\n';
        throw std::runtime_error("Round-trip mismatch");
      }
      ++passed;
    };

    for (int codePoint = 0xAC00; codePoint <= 0xD7A3; ++codePoint)
      roundTrip(std::wstring(1, static_cast<wchar_t>(codePoint)), korean);
    for (int codePoint = 0x3131; codePoint <= 0x3163; ++codePoint)
      roundTrip(std::wstring(1, static_cast<wchar_t>(codePoint)), korean);

    for (const auto* text : {
      L"\uC548\uB155\uD558\uC138\uC694 \uBC18\uAC11\uC2B5\uB2C8\uB2E4",
      L"\uBAA8\uC2A4 \uBD80\uD638 \uBCC0\uD658\uAE30",
      L"\uB2ED \uAC12 \uC0B6 \uC77D\uB2E4" })
      roundTrip(text, korean);

    require(passed == 11226, "Unexpected Korean test coverage");
    roundTrip(L"HELLO WORLD", english);
    roundTrip(L"", korean);
    roundTrip(L"", english);

    struct FPunctuationCase
    {
      const char* text;
      const char* morse;
    };
    const FPunctuationCase punctuation[] = {
      { ".", ".-.-.-" }, { ",", "--..--" }, { ":", "---..." },
      { "?", "..--.." }, { "'", ".----." }, { "-", "-....-" },
      { "/", "-..-." }, { "(", "-.--." }, { ")", "-.--.-" },
      { "\"", ".-..-." }, { "=", "-...-" }, { "+", ".-.-." },
      { "@", ".--.-." },
    };
    for (NativeMorseConverter* converter : { english, korean })
    {
      for (const auto& entry : punctuation)
      {
        std::string spacedMorse;
        for (const char* symbol = entry.morse; *symbol; ++symbol)
        {
          if (!spacedMorse.empty())
            spacedMorse += ' ';
          spacedMorse += *symbol;
        }
        require(convert(true, entry.text, converter) == spacedMorse, "Incorrect punctuation encoding");
        const std::string decoded = convert(false, spacedMorse, converter);
        if (decoded != entry.text)
        {
          std::cerr << "Punctuation mismatch: " << entry.text << " decoded as " << decoded << '\n';
          throw std::runtime_error("Incorrect punctuation decoding");
        }
      }
      require(convert(true, utf8.to_bytes(L"\u00D7"), converter) == "- . . -",
        "Incorrect multiplication encoding");
      roundTrip(L"123", converter);
      roundTrip(L"?...", converter);
    }
    require(convert(false, "- . . -", english) == "X", "English multiplication alias changed X decoding");
    require(convert(false, "- . . -", korean) == utf8.to_bytes(L"\u314B"),
      "Korean multiplication alias changed jamo decoding");
    roundTrip(L"A/B: 'C' + 1 = 2 @ \"D\".", english);
    roundTrip(L"\uAC00/\uB098: '\uB2E4' + 1 = 2 @ \"\uB77C\".", korean);

    FHangulParser parserConverter;
    ICodeConverter& parser = parserConverter;
    require(parser.Initilize(defaultCodeBookPaths()) == ECodeBookStatus::Ok, "Parser initialization failed");
    require(parser.Encode(L"\uAC54") == L"\u3131\u3151\u3163|", "Incorrect vowel decomposition");
    require(parser.Encode(L"\uACC4") == L"\u3131\u3155\u3163|", "Incorrect vowel decomposition");
    const auto yae = convert(true, utf8.to_bytes(L"\u3152"), korean);
    const auto ye = convert(true, utf8.to_bytes(L"\u3156"), korean);
    require(yae == ". .   . . -" && ye == ". . .   . . -", "Unexpected compound vowel Morse");
    testCodeBookInitialization();
    testFfiHandles(rawCodeBooks);

    std::cout << "PASS: 11226 Korean round trips, English, punctuation, empty input, compound vowels, "
      "FFI buffer contracts, FFI handles, and codebook initialization errors.\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << "FAIL: " << error.what() << '\n';
    return 1;
  }
}
