#define _CRT_SECURE_NO_WARNINGS

#include "LatinAlphbetMorseCodeBook.h"
#include <fstream>
#include <iostream>

FLatinAlphbetMorseCodeBook::FLatinAlphbetMorseCodeBook()
  : FMorseCodeBook()
{
}

void FLatinAlphbetMorseCodeBook::buildDictionaries()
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
      wchar_t value = codeValue["value"].asCString()[0];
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
      string str = codeValue["value"].asCString();
      wstring value;
      value.assign(str.begin(), str.end());
      ToCodeDictionary.emplace(key, value);
    }
  }
}

FLatinAlphbetMorseCodeBook::~FLatinAlphbetMorseCodeBook()
{
}