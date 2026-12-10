#include "CodeBookLoader.h"

#include <fstream>
#include <iterator>
#include <utility>

ECodeBookStatus LoadCodeBookFiles(const std::vector<FCodeBookPath>& InPaths, FCodeBookTexts& OutTexts)
{
	FCodeBookTexts Texts;

	for (const FCodeBookPath& Entry : InPaths)
	{
		if (!IsDefinedCodeBookId(static_cast<int32_t>(Entry.Id)))
			return ECodeBookStatus::UnknownCodeBook;

		if (Texts.find(Entry.Id) != Texts.end())
			return ECodeBookStatus::DuplicateCodeBook;

		std::ifstream File(Entry.Path, std::ios::binary);
		if (!File.is_open())
			return ECodeBookStatus::FileReadFailed;

		std::string Text((std::istreambuf_iterator<char>(File)), std::istreambuf_iterator<char>());
		if (File.bad())
			return ECodeBookStatus::FileReadFailed;

		Texts.emplace(Entry.Id, std::move(Text));
	}

	OutTexts = std::move(Texts);
	return ECodeBookStatus::Ok;
}
