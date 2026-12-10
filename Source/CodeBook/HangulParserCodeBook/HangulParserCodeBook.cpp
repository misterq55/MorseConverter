#include "HangulParserCodeBook.h"
#include <fstream>
#include <iostream>

FHangulParserCodeBook::FHangulParserCodeBook()
  : FCodeBook()
{
}

FHangulParserCodeBook::FHangulParserCodeBook(const string& jsonPath)
  : FCodeBook(jsonPath)
{
  const int fromCodeSize = FromCode.size();
  const int toCodeSize = ToCode.size();

  for (int i = 0; i < fromCodeSize; i++)
  {
    Json::Value codeValue = FromCode[std::to_string(i)];
    if (!codeValue.empty())
    {
      int key = codeValue["key"].asInt();
      wstring value = utf8ToWide(codeValue["value"].asString());
      FromCodeDictionary.emplace(key, value);
    }
  }

  for (int i = 0; i < toCodeSize; i++)
  {
    Json::Value codeValue = ToCode[std::to_string(i)];
    if (!codeValue.empty())
    {
      wstring key = utf8ToWide(codeValue["key"].asString());
      int value = codeValue["value"].asInt();
      ToCodeDictionary.emplace(key, value);
    }
  }

  int temp = 0;
}

FHangulParserCodeBook::~FHangulParserCodeBook()
{
}

wstring FHangulParserCodeBook::Encode(const int parsedString)
{
  wstring encodeResult = L"";

  if (FromCodeDictionary.find(parsedString) != FromCodeDictionary.end())
  {
    encodeResult = FromCodeDictionary.at(parsedString);
  }

  return encodeResult;
}

int FHangulParserCodeBook::Decode(const wstring wordValue)
{
  int decodedResult = 0;

  if (ToCodeDictionary.find(wordValue) != ToCodeDictionary.end())
  {
    decodedResult = ToCodeDictionary.at(wordValue);
  }

  return decodedResult;
}