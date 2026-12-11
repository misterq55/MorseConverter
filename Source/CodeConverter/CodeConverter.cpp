#include "CodeConverter.h"
#include "../CodeBook/CodeBookLoader.h"

ECodeBookStatus ICodeConverter::Initilize(const std::vector<FCodeBookPath>& InPaths)
{
	FCodeBookTexts Texts;
	const ECodeBookStatus Status = LoadCodeBookFiles(InPaths, Texts);
	if (Status != ECodeBookStatus::Ok)
		return Status;

	return Initilize(Texts);
}
