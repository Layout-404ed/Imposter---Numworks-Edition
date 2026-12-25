#ifndef IMPOSTER_JSON_PARSER_H
#define IMPOSTER_JSON_PARSER_H

#include <stddef.h>
#include <stdint.h>

namespace JsonWords {

// Maximum number of categories indexed from external JSON.
// Each CategoryIndex is 16 bytes -> 64 categories = 1 KB static RAM.
static constexpr size_t kMaxCategories = 64;

struct CategoryIndex {
  uint32_t nameOff;        // Byte offset of opening '"' of category name string
  uint32_t wordsArrayOff;  // Byte offset of '[' of "words" array
  uint32_t wordsArrayEnd;  // Byte offset just past matching ']'
  uint16_t wordCount;      // Number of valid {"word", "hint"} objects
  uint16_t reserved;
};

// Zero-heap streaming JSON parser for read-only Flash buffers (eadk_external_data).
// Indexes categories once at startup and decodes individual words on demand.
class Parser {
 public:
  Parser();

  // Scans a JSON buffer and indexes all valid categories under "categories"
  // (and "family_categories" if present). Returns true if >= 1 valid word found.
  bool parse(const char* data, size_t size);

  void reset();

  size_t categoryCount() const { return categoryCount_; }
  size_t totalWordCount() const { return totalWords_; }
  size_t categoryWordCount(size_t catIdx) const;

  // Decodes the category display name into dst (null-terminated UTF-8).
  bool readCategoryName(size_t catIdx, char* dst, size_t dstSize) const;

  // Decodes the wordIdx-th valid word and hint in catIdx into wordDst / hintDst.
  bool readWord(size_t catIdx, size_t wordIdx, char* wordDst,
                size_t wordDstSize, char* hintDst, size_t hintDstSize) const;

 private:
  void skipWs(size_t& pos) const;
  bool skipString(size_t& pos) const;
  bool skipValue(size_t& pos, uint8_t depth) const;
  bool matchStringLiteral(size_t strOff, const char* literal) const;
  bool decodeString(size_t strOff, char* dst, size_t dstSize) const;
  bool parseWordObject(size_t& pos, uint32_t& wordOff, bool& hasWord,
                       uint32_t& hintOff, bool& hasHint) const;
  void parseCategoryMap(size_t& pos);
  void parseSingleCategory(uint32_t keyOff, size_t& pos);

  const char* data_;
  size_t size_;
  CategoryIndex categories_[kMaxCategories];
  size_t categoryCount_;
  size_t totalWords_;
};

}  // namespace JsonWords

#endif  // IMPOSTER_JSON_PARSER_H
