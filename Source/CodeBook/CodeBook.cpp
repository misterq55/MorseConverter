#include "CodeBook.h"

FCodeBook::FCodeBook()
{
}

ECodeBookStatus FCodeBook::Load(const string& InJsonText)
{
  JSONCPP_STRING Errors;
  Json::Value Root;
  Json::CharReaderBuilder Builder;
  const std::unique_ptr<Json::CharReader> Reader(Builder.newCharReader());
  const char* Begin = InJsonText.data();

  if (!Reader->parse(Begin, Begin + InJsonText.size(), &Root, &Errors) || !Root.isObject())
    return ECodeBookStatus::InvalidJson;

  const Json::Value& NewFromCode = Root["fromCode"];
  const Json::Value& NewToCode = Root["toCode"];
  if (!(NewFromCode.isNull() || NewFromCode.isObject()) || !(NewToCode.isNull() || NewToCode.isObject()))
    return ECodeBookStatus::InvalidJson;

  FromCode = NewFromCode;
  ToCode = NewToCode;

  try
  {
    buildDictionaries();
  }
  catch (const Json::Exception&)
  {
    return ECodeBookStatus::InvalidJson;
  }

  return ECodeBookStatus::Ok;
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
