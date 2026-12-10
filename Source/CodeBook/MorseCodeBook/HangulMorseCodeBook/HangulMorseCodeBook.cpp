#include "HangulMorseCodeBook.h"
#include <fstream>
#include <iostream>

FHangulMorseCodeBook::FHangulMorseCodeBook()
  : FMorseCodeBook()
{
}

void FHangulMorseCodeBook::buildDictionaries()
{
  FromCodeDictionary.clear();
  ToCodeDictionary.clear();

  const int fromCodeSize = FromCode.size();
  const int toCodeSize = ToCode.size();

  for (int i = 0; i < fromCodeSize; i++)
  {
    Json::Value codeValue = FromCode[std::to_string(i)];
    if (!codeValue.empty())
    {
      int key = codeValue["key"].asInt();
      wstring valueWStr = utf8ToWide(codeValue["value"].asString());
      wchar_t value = valueWStr.empty() ? L'\0' : valueWStr[0];

      FromCodeDictionary.emplace(key, value);
    }
  }

  for (int i = 0; i < toCodeSize; i++)
  {
    Json::Value codeValue = ToCode[std::to_string(i)];
    if (!codeValue.empty())
    {
      wstring keyStr = utf8ToWide(codeValue["key"].asString());
      int key = keyStr.empty() ? 0 : keyStr[0];

      wstring value = utf8ToWide(codeValue["value"].asString());
      ToCodeDictionary.emplace(key, value);
    }
  }
}

FHangulMorseCodeBook::~FHangulMorseCodeBook()
{
}