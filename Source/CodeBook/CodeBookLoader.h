#pragma once

#include <vector>
#include "CodeBookTypes.h"

// Reads each codebook file as raw text. OutTexts is changed only on success.
ECodeBookStatus LoadCodeBookFiles(const std::vector<FCodeBookPath>& InPaths, FCodeBookTexts& OutTexts);
