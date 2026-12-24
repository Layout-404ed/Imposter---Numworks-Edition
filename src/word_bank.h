#ifndef IMPOSTER_WORD_BANK_H
#define IMPOSTER_WORD_BANK_H

#include <stddef.h>

#include "json_parser.h"

namespace WordBank {

struct ResolvedWord {
  char category[36];
  char word[48];
  char hint[64];
};

// Unified word source: loads from eadk_external_data (JSON attached via
// `nwlink install-nwa -d ...`) when available and valid, or seamlessly falls
// back to the compile-time built-in word bank in game_data.h.
class Bank {
 public:
  Bank();

  void init();

  bool isExternal() const { return usingExternal_; }
  size_t categoryCount() const;
  size_t totalWordCount() const;
  size_t categoryWordCount(size_t catIdx) const;

  void getCategoryName(size_t catIdx, char* dst, size_t dstSize) const;
  bool getWord(size_t catIdx, size_t wordIdx, ResolvedWord& out) const;

 private:
  JsonWords::Parser parser_;
  bool usingExternal_;
  size_t builtinTotalWords_;
};

}  // namespace WordBank

#endif  // IMPOSTER_WORD_BANK_H
