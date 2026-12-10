#pragma once
#include "../CodeConverter/CodeConverter.h"

class FBinaryConverter :
    public ICodeConverter
{
public:
  FBinaryConverter() {}
  virtual ~FBinaryConverter() {}

public:
  virtual ECodeBookStatus Initilize(const FCodeBookTexts& InTexts) override;
  virtual wstring Encode(const wstring& InString);
  virtual wstring Decode(const wstring& InCode);

private:
  static const int WORD_SIZE = 8;
};
