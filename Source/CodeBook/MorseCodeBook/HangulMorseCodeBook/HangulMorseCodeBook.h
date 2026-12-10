#pragma once

#include "../MorseCodeBook.h"

class FHangulMorseCodeBook : public FMorseCodeBook
{
public:
  FHangulMorseCodeBook();
  virtual ~FHangulMorseCodeBook();

protected:
  virtual void buildDictionaries() override;
};

