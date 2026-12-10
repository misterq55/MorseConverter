#pragma once

#include <cstdint>
#include <map>
#include <string>

// Values are shared with the FFI constants in flutter_interface.h.
enum class ECodeBookId : int32_t
{
	EnglishMorse = 0,
	KoreanMorse = 1,
	KoreanFirstConsonant = 2,
	KoreanMiddleVowel = 3,
	KoreanLastConsonant = 4,
	KoreanJaeumOnly = 5,
	KoreanMoeumOnly = 6,
};

enum class ECodeBookStatus
{
	Ok,
	MissingCodeBook,
	DuplicateCodeBook,
	UnknownCodeBook,
	InvalidJson,
	FileReadFailed,
};

struct FCodeBookPath
{
	ECodeBookId Id;
	std::string Path;
};

using FCodeBookTexts = std::map<ECodeBookId, std::string>;

inline bool IsDefinedCodeBookId(int32_t InValue)
{
	return InValue >= static_cast<int32_t>(ECodeBookId::EnglishMorse) &&
		InValue <= static_cast<int32_t>(ECodeBookId::KoreanMoeumOnly);
}
