#include "CodeBook.h"
#include <fstream>
#include <iostream>

FCodeBook::FCodeBook()
{
}

FCodeBook::FCodeBook(const string& jsonPath)
{
  std::ifstream input_file(jsonPath);
  std::string rawJson;

  if (input_file.is_open())
  {
    input_file.seekg(0, std::ios::end);
    int size = input_file.tellg();
    rawJson.resize(size);
    input_file.seekg(0, std::ios::beg);
    input_file.read(&rawJson[0], size);
  }

  const auto rawJsonLength = static_cast<int>(rawJson.length());
  constexpr bool shouldUseOldWay = false;
  JSONCPP_STRING err;
  Json::Value root;

  if (shouldUseOldWay) {
    Json::Reader reader;
    reader.parse(rawJson, root);
  }
  else {
    Json::CharReaderBuilder builder;
    const std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
    if (!reader->parse(rawJson.c_str(), rawJson.c_str() + rawJsonLength, &root,
      &err)) {
      std::cout << "error" << std::endl;
      return;
    }
  }

  FromCode = root["fromCode"];
  ToCode = root["toCode"];
}

FCodeBook::~FCodeBook()
{
}

// Locale-independent UTF-8 decoding; wchar_t is UTF-16 on Windows and UTF-32 on Android/Linux.
wstring FCodeBook::utf8ToWide(const string& utf8)
{
  wstring result;
  const size_t size = utf8.size();
  size_t i = 0;

  while (i < size)
  {
    const unsigned char lead = static_cast<unsigned char>(utf8[i]);
    char32_t codePoint = 0;
    size_t length = 0;

    if (lead < 0x80) { codePoint = lead; length = 1; }
    else if ((lead & 0xE0) == 0xC0) { codePoint = lead & 0x1F; length = 2; }
    else if ((lead & 0xF0) == 0xE0) { codePoint = lead & 0x0F; length = 3; }
    else if ((lead & 0xF8) == 0xF0) { codePoint = lead & 0x07; length = 4; }
    else { ++i; continue; }

    if (i + length > size)
    {
      break;
    }

    bool valid = true;
    for (size_t j = 1; j < length; ++j)
    {
      const unsigned char next = static_cast<unsigned char>(utf8[i + j]);
      if ((next & 0xC0) != 0x80)
      {
        valid = false;
        break;
      }
      codePoint = (codePoint << 6) | (next & 0x3F);
    }

    if (!valid)
    {
      ++i;
      continue;
    }

    i += length;

    if (sizeof(wchar_t) == 2 && codePoint > 0xFFFF)
    {
      codePoint -= 0x10000;
      result += static_cast<wchar_t>(0xD800 + (codePoint >> 10));
      result += static_cast<wchar_t>(0xDC00 + (codePoint & 0x3FF));
    }
    else
    {
      result += static_cast<wchar_t>(codePoint);
    }
  }

  return result;
}

wstring FCodeBook::Encode(const wchar_t parsedString)
{
  return wstring();
}

wchar_t FCodeBook::Decode(const int wordValue)
{
  return L'\0';
}

wstring FCodeBook::Encode(const int parsedString)
{
    return wstring();
}

int FCodeBook::Decode(const wstring wordValue)
{
    return 0;
}
