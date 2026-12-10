#pragma once

#include <string>
#include <map>
#include <memory>
#include "../jsoncpp/json/json.h"
#include "CodeBookTypes.h"

using std::string;
using std::map;
using std::wstring;

class FCodeBook
{
public:
  FCodeBook();
  virtual ~FCodeBook();

public:
  // Parses one codebook JSON text and builds the lookup dictionaries.
  ECodeBookStatus Load(const string& InJsonText);

public:
  virtual wstring Encode(const wchar_t parsedString);
  virtual wchar_t Decode(const int wordValue);

  virtual wstring Encode(const int parsedString);
  virtual int Decode(const wstring wordValue);

protected:
  virtual void buildDictionaries() {}
  static wstring utf8ToWide(const string& utf8);

protected:
  Json::Value FromCode;
  Json::Value ToCode;
};

template <typename TCodeBook>
ECodeBookStatus CreateCodeBook(const FCodeBookTexts& InTexts, ECodeBookId InId, std::unique_ptr<TCodeBook>& OutCodeBook)
{
  const auto Found = InTexts.find(InId);
  if (Found == InTexts.end())
    return ECodeBookStatus::MissingCodeBook;

  std::unique_ptr<TCodeBook> CodeBook(new TCodeBook());
  const ECodeBookStatus Status = CodeBook->Load(Found->second);
  if (Status != ECodeBookStatus::Ok)
    return Status;

  OutCodeBook = std::move(CodeBook);
  return ECodeBookStatus::Ok;
}
