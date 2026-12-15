#include "HangulParser.h"
#include "../CodeBook/HangulParserCodeBook/HangulParserCodeBook.h"

FHangulParser::FHangulParser()
	: FirstConsonantCodeBook(nullptr)
	, MiddleVowerCodeBook(nullptr)
	, LastConsonantCodeBook(nullptr)
	, JaeumOnlyCodeBook(nullptr)
	, MoeumOnlyCodeBook(nullptr)
{
}

FHangulParser::~FHangulParser()
{
	delete FirstConsonantCodeBook;
	delete MiddleVowerCodeBook;
	delete LastConsonantCodeBook;
	delete JaeumOnlyCodeBook;
	delete MoeumOnlyCodeBook;
}

ECodeBookStatus FHangulParser::Initilize(const FCodeBookTexts& InTexts)
{
	std::unique_ptr<FHangulParserCodeBook> NewFirstConsonant;
	std::unique_ptr<FHangulParserCodeBook> NewMiddleVowel;
	std::unique_ptr<FHangulParserCodeBook> NewLastConsonant;
	std::unique_ptr<FHangulParserCodeBook> NewJaeumOnly;
	std::unique_ptr<FHangulParserCodeBook> NewMoeumOnly;

	const std::pair<ECodeBookId, std::unique_ptr<FHangulParserCodeBook>*> Targets[] = {
		{ ECodeBookId::KoreanFirstConsonant, &NewFirstConsonant },
		{ ECodeBookId::KoreanMiddleVowel, &NewMiddleVowel },
		{ ECodeBookId::KoreanLastConsonant, &NewLastConsonant },
		{ ECodeBookId::KoreanJaeumOnly, &NewJaeumOnly },
		{ ECodeBookId::KoreanMoeumOnly, &NewMoeumOnly },
	};

	for (const auto& Target : Targets)
	{
		const ECodeBookStatus Status = CreateCodeBook(InTexts, Target.first, *Target.second);
		if (Status != ECodeBookStatus::Ok)
			return Status;
	}

	delete FirstConsonantCodeBook;
	delete MiddleVowerCodeBook;
	delete LastConsonantCodeBook;
	delete JaeumOnlyCodeBook;
	delete MoeumOnlyCodeBook;

	FirstConsonantCodeBook = NewFirstConsonant.release();
	MiddleVowerCodeBook = NewMiddleVowel.release();
	LastConsonantCodeBook = NewLastConsonant.release();
	JaeumOnlyCodeBook = NewJaeumOnly.release();
	MoeumOnlyCodeBook = NewMoeumOnly.release();
	return ECodeBookStatus::Ok;
}

wstring FHangulParser::Encode(const wstring& InString)
{
	wstring Result;

	for (unsigned int i = 0; i < InString.size(); i++)
	{
		int Range = 0;
		int Ramnant = 0;

		if (InString[i] == L' ')
		{
			Result += InString[i];

			continue;
		}

		if (InString[i] >= L'가' && InString[i] <= L'힣')
		{
			hanguleJamoParse(int(InString[i]) - L'가', L'까' - L'가', Range, Ramnant);

			Range += L'가';
			Result += FirstConsonantCodeBook->Encode(Range);

			hanguleJamoParse(int(InString[i]) - Range, L'개' - L'가', Range, Ramnant);

			Result += MiddleVowerCodeBook->Encode(Range);
			Result += LastConsonantCodeBook->Encode(Ramnant);
		}
		else if (InString[i] >= L'ㄱ' && InString[i] <= L'ㅎ')
		{
			hanguleJamoParse(int(InString[i]) - L'ㄱ', L'ㄲ' - L'ㄱ', Range, Ramnant);
			Range *= (L'ㄲ' - L'ㄱ');
			Range += L'ㄱ';
			Result += JaeumOnlyCodeBook->Encode(Range);
		}
		else if (InString[i] >= L'ㅏ' && InString[i] <= L'ㅣ')
		{
			hanguleJamoParse(int(InString[i]) - L'ㅏ', L'ㅐ' - L'ㅏ', Range, Ramnant);
			Range *= (L'개' - L'가');
			Result += MiddleVowerCodeBook->Encode(Range);
		}
		else
			Result += InString[i];

		Result += L'|';
	}

	return Result;
}

wstring FHangulParser::Decode(const wstring& InParsedHangulStr)
{
	if (InParsedHangulStr == L"잘못된 코드입니다")
		return InParsedHangulStr;

	wstring StringfiedResult;

	wstring GivenParsedString = InParsedHangulStr;

	unsigned int Index = 0;
	unsigned int SubIndex = 0;

	while (Index < InParsedHangulStr.size())
	{
		if (InParsedHangulStr[Index] == L' ' ||
			InParsedHangulStr[Index] == L'|' ||
			InParsedHangulStr[Index] == L'\0')
		{
			wstring FirstConsonantLetter;
			wstring MiddleVowerLetter;
			wstring LastConsonantLetter;

			int FirstConsonantValue = 0;
			int MiddleVowerValue = 0;
			int LastConsonantValue = 0;

			while (SubIndex < Index &&
				(InParsedHangulStr[SubIndex] < L'ㄱ' || InParsedHangulStr[SubIndex] > L'ㅣ'))
				StringfiedResult += InParsedHangulStr[SubIndex++];

			while (InParsedHangulStr[SubIndex] >= L'ㄱ' && InParsedHangulStr[SubIndex] <= L'ㅎ')
				FirstConsonantLetter += InParsedHangulStr[SubIndex++];

			FirstConsonantValue = FirstConsonantCodeBook->Decode(FirstConsonantLetter);

			while (InParsedHangulStr[SubIndex] >= L'ㅏ' && InParsedHangulStr[SubIndex] <= L'ㅣ')
				MiddleVowerLetter += InParsedHangulStr[SubIndex++];

			// 초성이 없다면 중성만 입력
			if (FirstConsonantLetter == L"")
			{
				if (!MiddleVowerLetter.empty())
					StringfiedResult += MoeumOnlyCodeBook->Decode(MiddleVowerLetter);

				if (InParsedHangulStr[Index] == L' ')
					StringfiedResult += L' ';

				SubIndex = Index++ + 1;

				continue;
			}

			MiddleVowerValue = MiddleVowerCodeBook->Decode(MiddleVowerLetter);

			// 중성이 없다면 초성만 입력
			if (MiddleVowerLetter == L"")
			{
				StringfiedResult += JaeumOnlyCodeBook->Decode(FirstConsonantLetter);

				if (InParsedHangulStr[Index] == L' ')
					StringfiedResult += L' ';

				SubIndex = Index++ + 1;

				continue;
			}

			while (InParsedHangulStr[SubIndex] >= L'ㄱ' && InParsedHangulStr[SubIndex] <= L'ㅎ')
				LastConsonantLetter += InParsedHangulStr[SubIndex++];

			LastConsonantValue = LastConsonantCodeBook->Decode(LastConsonantLetter);

			int Result = FirstConsonantValue + MiddleVowerValue + LastConsonantValue;

			StringfiedResult += Result;

			if (InParsedHangulStr[Index] == L' ')
				StringfiedResult += L' ';

			SubIndex = Index + 1;
		}

		Index++;
	}

	return StringfiedResult;
}

void FHangulParser::hanguleJamoParse(int ConvertedNum, int Divider, int& OutRange, int& OutRamnant)
{
	int Quotient = ConvertedNum / Divider;
	OutRange = Quotient * Divider;
	OutRamnant = ConvertedNum % Divider;
}