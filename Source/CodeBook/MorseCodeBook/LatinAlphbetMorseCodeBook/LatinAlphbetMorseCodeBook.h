#pragma once

#include "../MorseCodeBook.h"

class FLatinAlphbetMorseCodeBook : public FMorseCodeBook
{
public:
  FLatinAlphbetMorseCodeBook();
  virtual ~FLatinAlphbetMorseCodeBook();

protected:
  virtual void buildDictionaries() override;
};

