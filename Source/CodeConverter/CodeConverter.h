#pragma once

#include <string>
#include <map>
#include <vector>
#include "../CodeBook/CodeBookTypes.h"

using std::map;
using std::wstring;
using std::string;

enum EInputType
{
	IT_Engish,
	IT_Korean,
	IT_None,
};

class ICodeConverter
{
public:
	// Reads the files and forwards their text to Initilize(const FCodeBookTexts&).
	virtual ECodeBookStatus Initilize(const std::vector<FCodeBookPath>& InPaths);
	virtual ECodeBookStatus Initilize(const FCodeBookTexts& InTexts) = 0;
	virtual wstring Encode(const wstring& InString) = 0;
	virtual wstring Decode(const wstring& InCode) = 0;

	ICodeConverter() {}
	virtual ~ICodeConverter() {}

//protected:
//	wstring removeBlankSpaces(wstring InCode, const wstring& LetterInterval, const wstring& SyllableInterval, const wstring& WordInterval);
//	wstring addBlankSpaces(wstring InString, const wstring& LetterInterval, const wstring& SyllableInterval, const wstring& WordInterval);
};

