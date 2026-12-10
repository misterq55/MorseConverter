#pragma once

#include <string>
#include <map>
#include "../jsoncpp/json/json.h"

using std::string;
using std::map;
using std::wstring;

class FCodeBook
{
public:
  FCodeBook();
  FCodeBook(const string& jsonPath); 
  virtual ~FCodeBook();

public:
  virtual wstring Encode(const wchar_t parsedString);
  virtual wchar_t Decode(const int wordValue);

  virtual wstring Encode(const int parsedString);
  virtual int Decode(const wstring wordValue);

protected:
  static wstring utf8ToWide(const string& utf8);

protected:
  Json::Value FromCode;
  Json::Value ToCode;
};
