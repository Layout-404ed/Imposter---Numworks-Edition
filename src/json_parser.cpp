#include "json_parser.h"
#include <string.h>

namespace JsonWords {
namespace {
static constexpr uint8_t kMaxNestingDepth = 16;

bool isWs(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
  if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
  return -1;
}

bool appendUtf8(char* dst, size_t dstSize, size_t& outLen, uint32_t cp) {
  if (cp <= 0x7F) {
    if (outLen + 1 >= dstSize) return false;
    dst[outLen++] = static_cast<char>(cp);
    return true;
  } else if (cp <= 0x7FF) {
    if (outLen + 2 >= dstSize) return false;
    dst[outLen++] = static_cast<char>(0xC0 | (cp >> 6));
    dst[outLen++] = static_cast<char>(0x80 | (cp & 0x3F));
    return true;
  } else if (cp <= 0xFFFF) {
    if (outLen + 3 >= dstSize) return false;
    dst[outLen++] = static_cast<char>(0xE0 | (cp >> 12));
    dst[outLen++] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    dst[outLen++] = static_cast<char>(0x80 | (cp & 0x3F));
    return true;
  }
  return false;
}

}  // namespace

Parser::Parser()
    : data_(nullptr), size_(0), categoryCount_(0), totalWords_(0) {}

void Parser::reset() {
  data_ = nullptr;
  size_ = 0;
  categoryCount_ = 0;
  totalWords_ = 0;
}

void Parser::skipWs(size_t& pos) const {
  while (pos < size_ && isWs(data_[pos])) {
    pos++;
  }
}

bool Parser::skipString(size_t& pos) const {
  if (pos >= size_ || data_[pos] != '"') return false;
  pos++;
  while (pos < size_) {
    char c = data_[pos++];
    if (c == '\\') {
      if (pos >= size_) return false;
      pos++;
    } else if (c == '"') {
      return true;
    }
  }
  return false;
}

bool Parser::skipValue(size_t& pos, uint8_t depth) const {
  if (depth >= kMaxNestingDepth) return false;
  skipWs(pos);
  if (pos >= size_) return false;

  char c = data_[pos];
  if (c == '"') {
    return skipString(pos);
  }
  if (c == '{') {
    pos++;
    skipWs(pos);
    if (pos < size_ && data_[pos] == '}') {
      pos++;
      return true;
    }
    while (pos < size_) {
      skipWs(pos);
      if (!skipString(pos)) return false;
      skipWs(pos);
      if (pos >= size_ || data_[pos] != ':') return false;
      pos++;
      if (!skipValue(pos, static_cast<uint8_t>(depth + 1))) return false;
      skipWs(pos);
      if (pos >= size_) return false;
      if (data_[pos] == ',') {
        pos++;
      } else if (data_[pos] == '}') {
        pos++;
        return true;
      } else {
        return false;
      }
    }
    return false;
  }
  if (c == '[') {
    pos++;
    skipWs(pos);
    if (pos < size_ && data_[pos] == ']') {
      pos++;
      return true;
    }
    while (pos < size_) {
      if (!skipValue(pos, static_cast<uint8_t>(depth + 1))) return false;
      skipWs(pos);
      if (pos >= size_) return false;
      if (data_[pos] == ',') {
        pos++;
      } else if (data_[pos] == ']') {
        pos++;
        return true;
      } else {
        return false;
      }
    }
    return false;
  }

  // Number, true, false, null
  size_t start = pos;
  while (pos < size_) {
    char ch = data_[pos];
    if (isWs(ch) || ch == ',' || ch == '}' || ch == ']') break;
    pos++;
  }
  return pos > start;
}

bool Parser::matchStringLiteral(size_t strOff, const char* literal) const {
  if (strOff >= size_ || data_[strOff] != '"') return false;
  size_t pos = strOff + 1;
  size_t i = 0;
  while (pos < size_ && data_[pos] != '"') {
    if (data_[pos] == '\\') return false;  // plain asci
    if (literal[i] == '\0' || data_[pos] != literal[i]) return false;
    pos++;
    i++;
  }
  return pos < size_ && data_[pos] == '"' && literal[i] == '\0';
}

bool Parser::decodeString(size_t strOff, char* dst, size_t dstSize) const {
  if (dst == nullptr || dstSize == 0) return false;
  dst[0] = '\0';
  if (strOff >= size_ || data_[strOff] != '"') return false;

  size_t pos = strOff + 1;
  size_t outLen = 0;

  while (pos < size_) {
    unsigned char raw = static_cast<unsigned char>(data_[pos++]);
    if (raw == '"') {
      dst[outLen] = '\0';
      return true;
    }
    if (raw == '\\') {
      if (pos >= size_) break;
      char esc = data_[pos++];
      char mapped = '\0';
      switch (esc) {
        case '"':  mapped = '"'; break;
        case '\\': mapped = '\\'; break;
        case '/':  mapped = '/'; break;
        case 'b':  mapped = '\b'; break;
        case 'f':  mapped = '\f'; break;
        case 'n':  mapped = ' '; break;  // flatten newlines for single/wrapped UI
        case 'r':  mapped = ' '; break;
        case 't':  mapped = ' '; break;
        case 'u': {
          if (pos + 4 <= size_) {
            int h0 = hexVal(data_[pos]);
            int h1 = hexVal(data_[pos + 1]);
            int h2 = hexVal(data_[pos + 2]);
            int h3 = hexVal(data_[pos + 3]);
            if (h0 >= 0 && h1 >= 0 && h2 >= 0 && h3 >= 0) {
              uint32_t cp = static_cast<uint32_t>((h0 << 12) | (h1 << 8) |
                                                  (h2 << 4) | h3);
              pos += 4;
              appendUtf8(dst, dstSize, outLen, cp);
            }
          }
          continue;
        }
        default:
          mapped = esc;
          break;
      }
      if (outLen + 1 < dstSize) {
        dst[outLen++] = mapped;
      }
    } else {
      // Preserve raw UTF-8 sequences without splitting multi-byte characters
      size_t seqLen = 1;
      if ((raw & 0xE0) == 0xC0) seqLen = 2;
      else if ((raw & 0xF0) == 0xE0) seqLen = 3;
      else if ((raw & 0xF8) == 0xF0) seqLen = 4;

      if (pos - 1 + seqLen > size_) break;
      if (outLen + seqLen < dstSize) {
        dst[outLen++] = static_cast<char>(raw);
        for (size_t k = 1; k < seqLen; k++) {
          dst[outLen++] = data_[pos++];
        }
      } else {
        // Skip remaining bytes of this character so scanning finishes cleanly
        pos += (seqLen - 1);
      }
    }
  }

  dst[outLen] = '\0';
  return false;
}

bool Parser::parseWordObject(size_t& pos, uint32_t& wordOff, bool& hasWord,
                             uint32_t& hintOff, bool& hasHint) const {
  hasWord = false;
  hasHint = false;
  wordOff = 0;
  hintOff = 0;

  skipWs(pos);
  if (pos >= size_ || data_[pos] != '{') return false;
  pos++;
  skipWs(pos);
  if (pos < size_ && data_[pos] == '}') {
    pos++;
    return true;
  }

  while (pos < size_) {
    skipWs(pos);
    size_t keyOff = pos;
    if (!skipString(pos)) return false;
    skipWs(pos);
    if (pos >= size_ || data_[pos] != ':') return false;
    pos++;
    skipWs(pos);

    if (matchStringLiteral(keyOff, "word") && pos < size_ && data_[pos] == '"') {
      size_t strStart = pos;
      if (!skipString(pos)) return false;
      // Not word string (length > 2 for quotes)
      if (pos > strStart + 2) {
        wordOff = static_cast<uint32_t>(strStart);
        hasWord = true;
      }
    } else if (matchStringLiteral(keyOff, "hint") && pos < size_ &&
               data_[pos] == '"') {
      size_t strStart = pos;
      if (!skipString(pos)) return false;
      hintOff = static_cast<uint32_t>(strStart);
      hasHint = true;
    } else {
      if (!skipValue(pos, 1)) return false;
    }

    skipWs(pos);
    if (pos >= size_) return false;
    if (data_[pos] == ',') {
      pos++;
    } else if (data_[pos] == '}') {
      pos++;
      return true;
    } else {
      return false;
    }
  }
  return false;
}

void Parser::parseSingleCategory(uint32_t keyOff, size_t& pos) {
  skipWs(pos);
  if (pos >= size_ || data_[pos] != '{') {
    skipValue(pos, 1);
    return;
  }
  pos++;

  uint32_t nameOff = keyOff;
  uint32_t wordsArrOff = 0;
  uint32_t wordsArrEnd = 0;
  uint16_t wordCount = 0;
  bool foundWords = false;

  skipWs(pos);
  if (pos < size_ && data_[pos] == '}') {
    pos++;
    return;
  }

  while (pos < size_) {
    skipWs(pos);
    size_t fieldKeyOff = pos;
    if (!skipString(pos)) return;
    skipWs(pos);
    if (pos >= size_ || data_[pos] != ':') return;
    pos++;
    skipWs(pos);

    if (matchStringLiteral(fieldKeyOff, "name") && pos < size_ &&
        data_[pos] == '"') {
      size_t strStart = pos;
      if (!skipString(pos)) return;
      if (pos > strStart + 2) {
        nameOff = static_cast<uint32_t>(strStart);
      }
    } else if (matchStringLiteral(fieldKeyOff, "words") && pos < size_ &&
               data_[pos] == '[') {
      wordsArrOff = static_cast<uint32_t>(pos);
      pos++;
      skipWs(pos);
      if (pos < size_ && data_[pos] == ']') {
        pos++;
        wordsArrEnd = static_cast<uint32_t>(pos);
        foundWords = true;
      } else {
        while (pos < size_) {
          skipWs(pos);
          if (pos < size_ && data_[pos] == '{') {
            uint32_t wOff = 0;
            uint32_t hOff = 0;
            bool hasW = false;
            bool hasH = false;
            if (!parseWordObject(pos, wOff, hasW, hOff, hasH)) return;
            if (hasW && wordCount < 0xFFFF) {
              wordCount++;
            }
          } else {
            if (!skipValue(pos, 2)) return;
          }
          skipWs(pos);
          if (pos >= size_) return;
          if (data_[pos] == ',') {
            pos++;
          } else if (data_[pos] == ']') {
            pos++;
            wordsArrEnd = static_cast<uint32_t>(pos);
            foundWords = true;
            break;
          } else {
            return;
          }
        }
      }
    } else {
      if (!skipValue(pos, 2)) return;
    }

    skipWs(pos);
    if (pos >= size_) return;
    if (data_[pos] == ',') {
      pos++;
    } else if (data_[pos] == '}') {
      pos++;
      break;
    } else {
      return;
    }
  }

  if (foundWords && wordCount > 0 && categoryCount_ < kMaxCategories) {
    CategoryIndex& slot = categories_[categoryCount_++];
    slot.nameOff = nameOff;
    slot.wordsArrayOff = wordsArrOff;
    slot.wordsArrayEnd = wordsArrEnd;
    slot.wordCount = wordCount;
    slot.reserved = 0;
    totalWords_ += wordCount;
  }
}

void Parser::parseCategoryMap(size_t& pos) {
  skipWs(pos);
  if (pos >= size_ || data_[pos] != '{') {
    skipValue(pos, 1);
    return;
  }
  pos++;
  skipWs(pos);
  if (pos < size_ && data_[pos] == '}') {
    pos++;
    return;
  }

  while (pos < size_) {
    skipWs(pos);
    size_t catKeyOff = pos;
    if (!skipString(pos)) return;
    skipWs(pos);
    if (pos >= size_ || data_[pos] != ':') return;
    pos++;

    parseSingleCategory(static_cast<uint32_t>(catKeyOff), pos);

    skipWs(pos);
    if (pos >= size_) return;
    if (data_[pos] == ',') {
      pos++;
    } else if (data_[pos] == '}') {
      pos++;
      return;
    } else {
      return;
    }
  }
}

bool Parser::parse(const char* data, size_t size) {
  reset();
  if (data == nullptr || size < 2) return false;

  data_ = data;
  size_ = size;

  size_t pos = 0;
  // Skip optional UTF-8 BOM
  if (size_ >= 3 && static_cast<unsigned char>(data_[0]) == 0xEF &&
      static_cast<unsigned char>(data_[1]) == 0xBB &&
      static_cast<unsigned char>(data_[2]) == 0xBF) {
    pos = 3;
  }

  skipWs(pos);
  if (pos >= size_ || data_[pos] != '{') {
    reset();
    return false;
  }
  pos++;
  skipWs(pos);
  if (pos < size_ && data_[pos] == '}') {
    reset();
    return false;
  }

  while (pos < size_) {
    skipWs(pos);
    size_t keyOff = pos;
    if (!skipString(pos)) break;
    skipWs(pos);
    if (pos >= size_ || data_[pos] != ':') break;
    pos++;

    if (matchStringLiteral(keyOff, "categories") ||
        matchStringLiteral(keyOff, "family_categories")) {
      parseCategoryMap(pos);
    } else {
      if (!skipValue(pos, 1)) break;
    }

    skipWs(pos);
    if (pos >= size_) break;
    if (data_[pos] == ',') {
      pos++;
    } else if (data_[pos] == '}') {
      break;
    } else {
      break;
    }
  }

  if (categoryCount_ == 0 || totalWords_ == 0) {
    reset();
    return false;
  }
  return true;
}

size_t Parser::categoryWordCount(size_t catIdx) const {
  if (catIdx >= categoryCount_) return 0;
  return categories_[catIdx].wordCount;
}

bool Parser::readCategoryName(size_t catIdx, char* dst, size_t dstSize) const {
  if (catIdx >= categoryCount_ || data_ == nullptr) return false;
  return decodeString(categories_[catIdx].nameOff, dst, dstSize);
}

bool Parser::readWord(size_t catIdx, size_t wordIdx, char* wordDst,
                      size_t wordDstSize, char* hintDst,
                      size_t hintDstSize) const {
  if (catIdx >= categoryCount_ || data_ == nullptr) return false;
  const CategoryIndex& cat = categories_[catIdx];
  if (wordIdx >= cat.wordCount) return false;

  size_t pos = cat.wordsArrayOff;
  if (pos >= size_ || data_[pos] != '[') return false;
  pos++;

  size_t seen = 0;
  while (pos < cat.wordsArrayEnd && pos < size_) {
    skipWs(pos);
    if (pos < size_ && data_[pos] == '{') {
      uint32_t wOff = 0;
      uint32_t hOff = 0;
      bool hasW = false;
      bool hasH = false;
      if (!parseWordObject(pos, wOff, hasW, hOff, hasH)) return false;
      if (hasW) {
        if (seen == wordIdx) {
          if (!decodeString(wOff, wordDst, wordDstSize)) return false;
          if (hintDst != nullptr && hintDstSize > 0) {
            if (hasH) {
              decodeString(hOff, hintDst, hintDstSize);
            } else {
              hintDst[0] = '\0';
            }
          }
          return true;
        }
        seen++;
      }
    } else if (pos < size_ && data_[pos] == ']') {
      break;
    } else {
      if (!skipValue(pos, 2)) return false;
    }

    skipWs(pos);
    if (pos >= size_) break;
    if (data_[pos] == ',') {
      pos++;
    } else if (data_[pos] == ']') {
      break;
    } else {
      break;
    }
  }

  return false;
}

}  // namespace JsonWords
