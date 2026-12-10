#pragma once
#include "../MorseConverter/MorseConverter.h"

class FLatinAlphabetMorseConverter :
  public FMorseConverter
{
public:
  FLatinAlphabetMorseConverter();
  virtual ~FLatinAlphabetMorseConverter();

public:
  virtual ECodeBookStatus Initilize(const FCodeBookTexts& InTexts) override;
  virtual wstring Encode(const wstring& InString);
  virtual wstring Decode(const wstring& InCode);
};
