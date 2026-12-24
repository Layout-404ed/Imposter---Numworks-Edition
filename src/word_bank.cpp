#include "word_bank.h"

#include <string.h>

extern "C" {
#include <eadk.h>
}

#include "game_data.h"

// Weak fallback symbols for nwlink external data:
// - In standalone builds (`imposter.nwa`), these weak zero symbols allow
//   linking WITHOUT `-d` (falling back to built-in GameData::kCategories),
//   while still letting `nwlink -d <file.json>` override them with strong symbols.
// - In external-required builds (`imposter-json.nwa`, `-DREQUIRE_EXTERNAL_DATA`),
//   these weak symbols are omitted so my.numworks.com/apps detects
//   `needsExternalData = true` and prompts the user to select a JSON file.
#ifndef REQUIRE_EXTERNAL_DATA
__asm__(
    ".weak _eadk_external_data_start\n"
    ".set _eadk_external_data_start, 0\n"
    ".weak _eadk_external_data_size\n"
    ".set _eadk_external_data_size, 0\n");
#endif

namespace WordBank {

namespace {

void copyTrunc(char* dst, size_t dstSize, const char* src) {
  if (dst == nullptr || dstSize == 0) return;
  if (src == nullptr) {
    dst[0] = '\0';
    return;
  }
  size_t i = 0;
  while (i + 1 < dstSize && src[i] != '\0') {
    dst[i] = src[i];
    i++;
  }
  dst[i] = '\0';
}

}  // namespace

Bank::Bank() : usingExternal_(false), builtinTotalWords_(0) {
  for (size_t i = 0; i < GameData::kCategoryCount; i++) {
    builtinTotalWords_ += GameData::kCategories[i].count;
  }
}

void Bank::init() {
  usingExternal_ = false;
  parser_.reset();

  if (eadk_external_data != nullptr && eadk_external_data_size > 0) {
    if (parser_.parse(eadk_external_data, eadk_external_data_size)) {
      usingExternal_ = true;
    }
  }
}

size_t Bank::categoryCount() const {
  return usingExternal_ ? parser_.categoryCount() : GameData::kCategoryCount;
}

size_t Bank::totalWordCount() const {
  return usingExternal_ ? parser_.totalWordCount() : builtinTotalWords_;
}

size_t Bank::categoryWordCount(size_t catIdx) const {
  if (usingExternal_) {
    return parser_.categoryWordCount(catIdx);
  }
  if (catIdx >= GameData::kCategoryCount) return 0;
  return GameData::kCategories[catIdx].count;
}

void Bank::getCategoryName(size_t catIdx, char* dst, size_t dstSize) const {
  if (dst == nullptr || dstSize == 0) return;
  dst[0] = '\0';
  if (usingExternal_) {
    parser_.readCategoryName(catIdx, dst, dstSize);
  } else if (catIdx < GameData::kCategoryCount) {
    copyTrunc(dst, dstSize, GameData::kCategories[catIdx].name);
  }
}

bool Bank::getWord(size_t catIdx, size_t wordIdx, ResolvedWord& out) const {
  out.category[0] = '\0';
  out.word[0] = '\0';
  out.hint[0] = '\0';

  if (usingExternal_) {
    if (!parser_.readCategoryName(catIdx, out.category, sizeof(out.category))) {
      return false;
    }
    return parser_.readWord(catIdx, wordIdx, out.word, sizeof(out.word),
                            out.hint, sizeof(out.hint));
  }

  if (catIdx >= GameData::kCategoryCount) return false;
  const auto& cat = GameData::kCategories[catIdx];
  if (wordIdx >= cat.count) return false;

  copyTrunc(out.category, sizeof(out.category), cat.name);
  copyTrunc(out.word, sizeof(out.word), cat.words[wordIdx].word);
  copyTrunc(out.hint, sizeof(out.hint), cat.words[wordIdx].hint);
  return true;
}

}  // namespace WordBank
