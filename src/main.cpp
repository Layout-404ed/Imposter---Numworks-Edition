#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern "C" {
#include <eadk.h>
}

#include "ui.h"
#include "word_bank.h"

// ============================================================================
// NumWorks External App Metadata (Epsilon 23.x ABI)
// ============================================================================
extern const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) =
    "Imposter";
extern const uint32_t eadk_api_level
    __attribute__((section(".rodata.eadk_api_level"))) = 0;

namespace {

// ============================================================================
// Game Configuration & State
// ============================================================================
static constexpr uint8_t kMinPlayers = 3;
static constexpr uint8_t kMaxPlayers = 12;
static constexpr uint8_t kMaxImpostersHardCap = 3;
static constexpr size_t kMaxNameLen = 14;
static constexpr size_t kHistorySize = 16;

struct GameSettings {
  uint8_t playerCount = 5;
  uint8_t imposterCount = 1;
  int16_t categoryIndex = -1;  // -1 = All (Random), 0..kCategoryCount-1
  bool imposterHints = true;
  bool impostersKnowEachOther = false;
  char playerNames[kMaxPlayers][kMaxNameLen + 1];
  bool hasCustomName[kMaxPlayers];
};

struct RoundState {
  size_t categoryIdx = 0;
  size_t wordIdx = 0;
  WordBank::ResolvedWord resolved;
  bool isImposter[kMaxPlayers];
  uint8_t startingPlayer = 0;
};

struct WordHistory {
  uint32_t recentIds[kHistorySize];
  size_t count = 0;
  size_t writePos = 0;

  bool contains(uint32_t id) const {
    for (size_t i = 0; i < count; i++) {
      if (recentIds[i] == id) return true;
    }
    return false;
  }

  void push(uint32_t id) {
    recentIds[writePos] = id;
    writePos = (writePos + 1) % kHistorySize;
    if (count < kHistorySize) count++;
  }
};

// ============================================================================
// Lightweight String Formatting Helpers (No stdio / Zero Heap)
// ============================================================================
void copyStr(char* dst, size_t dstSize, const char* src) {
  if (dstSize == 0) return;
  size_t i = 0;
  while (i + 1 < dstSize && src[i] != '\0') {
    dst[i] = src[i];
    i++;
  }
  dst[i] = '\0';
}

void appendStr(char* dst, size_t dstSize, const char* src) {
  size_t len = strlen(dst);
  if (len >= dstSize) return;
  copyStr(dst + len, dstSize - len, src);
}

void appendUInt(char* dst, size_t dstSize, uint32_t val) {
  char tmp[12];
  size_t n = 0;
  if (val == 0) {
    tmp[n++] = '0';
  } else {
    while (val > 0 && n < sizeof(tmp)) {
      tmp[n++] = static_cast<char>('0' + (val % 10));
      val /= 10;
    }
  }
  char rev[12];
  for (size_t i = 0; i < n; i++) {
    rev[i] = tmp[n - 1 - i];
  }
  rev[n] = '\0';
  appendStr(dst, dstSize, rev);
}

void setDefaultPlayerName(GameSettings& s, uint8_t idx) {
  s.playerNames[idx][0] = '\0';
  appendStr(s.playerNames[idx], kMaxNameLen + 1, "Player ");
  appendUInt(s.playerNames[idx], kMaxNameLen + 1, static_cast<uint32_t>(idx + 1));
  s.hasCustomName[idx] = false;
}

void initSettings(GameSettings& s) {
  s.playerCount = 5;
  s.imposterCount = 1;
  s.categoryIndex = -1;
  s.imposterHints = true;
  s.impostersKnowEachOther = false;
  for (uint8_t i = 0; i < kMaxPlayers; i++) {
    setDefaultPlayerName(s, i);
  }
}

uint8_t maxImpostersFor(uint8_t playerCount) {
  uint8_t cap = static_cast<uint8_t>((playerCount - 1) / 2);
  if (cap < 1) cap = 1;
  if (cap > kMaxImpostersHardCap) cap = kMaxImpostersHardCap;
  return cap;
}

uint8_t countCustomNames(const GameSettings& s) {
  uint8_t c = 0;
  for (uint8_t i = 0; i < s.playerCount; i++) {
    if (s.hasCustomName[i]) c++;
  }
  return c;
}

uint32_t randRange(uint32_t bound) {
  if (bound <= 1) return 0;
  return eadk_random() % bound;
}

// ============================================================================
// Round Generation (Hardware TRNG via eadk_random)
// ============================================================================
void startNewRound(const WordBank::Bank& bank, const GameSettings& s,
                   RoundState& r, WordHistory& hist) {
  const size_t catCount = bank.categoryCount();

  // 1. Pick category and word (avoiding recently played words)
  if (s.categoryIndex >= 0 &&
      static_cast<size_t>(s.categoryIndex) < catCount) {
    r.categoryIdx = static_cast<size_t>(s.categoryIndex);
    size_t wordCount = bank.categoryWordCount(r.categoryIdx);
    size_t chosen = 0;
    for (int attempt = 0; attempt < 24; attempt++) {
      chosen = static_cast<size_t>(randRange(static_cast<uint32_t>(wordCount)));
      uint32_t uid = static_cast<uint32_t>((r.categoryIdx << 16) | chosen);
      if (!hist.contains(uid)) break;
    }
    r.wordIdx = chosen;
  } else {
    // Uniform across all words across all categories
    size_t totalWords = bank.totalWordCount();
    size_t chosenCat = 0;
    size_t chosenWord = 0;
    for (int attempt = 0; attempt < 24; attempt++) {
      size_t flat =
          static_cast<size_t>(randRange(static_cast<uint32_t>(totalWords)));
      for (size_t c = 0; c < catCount; c++) {
        size_t cw = bank.categoryWordCount(c);
        if (flat < cw) {
          chosenCat = c;
          chosenWord = flat;
          break;
        }
        flat -= cw;
      }
      uint32_t uid = static_cast<uint32_t>((chosenCat << 16) | chosenWord);
      if (!hist.contains(uid)) break;
    }
    r.categoryIdx = chosenCat;
    r.wordIdx = chosenWord;
  }

  bank.getWord(r.categoryIdx, r.wordIdx, r.resolved);

  uint32_t finalUid = static_cast<uint32_t>((r.categoryIdx << 16) | r.wordIdx);
  hist.push(finalUid);

  // 2. Assign imposters using Fisher-Yates shuffle
  uint8_t order[kMaxPlayers];
  for (uint8_t i = 0; i < s.playerCount; i++) {
    order[i] = i;
    r.isImposter[i] = false;
  }
  for (uint8_t i = static_cast<uint8_t>(s.playerCount - 1); i > 0; i--) {
    uint8_t j = static_cast<uint8_t>(randRange(static_cast<uint32_t>(i + 1)));
    uint8_t tmp = order[i];
    order[i] = order[j];
    order[j] = tmp;
  }
  uint8_t numImp = s.imposterCount;
  uint8_t maxImp = maxImpostersFor(s.playerCount);
  if (numImp > maxImp) numImp = maxImp;
  for (uint8_t i = 0; i < numImp; i++) {
    r.isImposter[order[i]] = true;
  }

  // 3. Pick random starting player
  r.startingPlayer = static_cast<uint8_t>(randRange(s.playerCount));
}

// ============================================================================
// Screen: Custom Player Name Editor Modal
// ============================================================================
void runEditSingleNameModal(GameSettings& s, uint8_t playerIdx) {
  char buf[kMaxNameLen + 1];
  if (s.hasCustomName[playerIdx]) {
    copyStr(buf, sizeof(buf), s.playerNames[playerIdx]);
  } else {
    buf[0] = '\0';
  }
  size_t len = strlen(buf);

  const uint16_t boxW = 276;
  const uint16_t boxH = 142;
  const uint16_t boxX = (UI::kScreenW - boxW) / 2;
  const uint16_t boxY = (UI::kScreenH - boxH) / 2;
  const uint16_t fieldX = static_cast<uint16_t>(boxX + 18);
  const uint16_t fieldY = static_cast<uint16_t>(boxY + 46);
  const uint16_t fieldW = static_cast<uint16_t>(boxW - 36);
  const uint16_t fieldH = 30;

  char title[32];
  title[0] = '\0';
  appendStr(title, sizeof(title), "Rename Player ");
  appendUInt(title, sizeof(title), static_cast<uint32_t>(playerIdx + 1));

  // Draw modal frame once
  eadk_display_wait_for_vblank();
  UI::drawCard(boxX, boxY, boxW, boxH, UI::Color::kHeaderBg,
               UI::Color::kAccentBlue);
  UI::drawRectOutline(boxX, boxY, boxW, boxH, UI::Color::kAccentBlue, 2);
  UI::drawCenteredText(title, static_cast<uint16_t>(boxY + 12), true,
                       UI::Color::kTextPrimary, UI::Color::kHeaderBg);
  UI::drawCenteredText("Press Alpha for letters, Del to erase",
                       static_cast<uint16_t>(boxY + 88), false,
                       UI::Color::kTextSecondary, UI::Color::kHeaderBg);
  UI::drawCenteredText("Leave blank for default name",
                       static_cast<uint16_t>(boxY + 104), false,
                       UI::Color::kTextMuted, UI::Color::kHeaderBg);
  UI::drawCenteredText("OK/EXE: Save   Back: Cancel",
                       static_cast<uint16_t>(boxY + 122), false,
                       UI::Color::kAccentCyan, UI::Color::kHeaderBg);

  auto drawInputField = [&]() {
    UI::drawCard(fieldX, fieldY, fieldW, fieldH, UI::Color::kBg,
                 UI::Color::kAccentCyan);
    char displayBuf[kMaxNameLen + 3];
    copyStr(displayBuf, sizeof(displayBuf), buf);
    if (len < kMaxNameLen) {
      appendStr(displayBuf, sizeof(displayBuf), "_");
    }
    UI::drawText(displayBuf, static_cast<uint16_t>(fieldX + 10),
                 static_cast<uint16_t>(fieldY + 6), true,
                 UI::Color::kTextPrimary, UI::Color::kBg);
  };

  drawInputField();
  UI::waitForKeysReleased();

  while (true) {
    eadk_event_t ev = UI::waitForEvent();
    if (UI::isConfirmEvent(ev)) {
      while (len > 0 && buf[len - 1] == ' ') {
        buf[--len] = '\0';
      }
      if (len == 0) {
        setDefaultPlayerName(s, playerIdx);
      } else {
        copyStr(s.playerNames[playerIdx], kMaxNameLen + 1, buf);
        s.hasCustomName[playerIdx] = true;
      }
      UI::waitForKeysReleased();
      return;
    } else if (ev == eadk_event_back) {
      UI::waitForKeysReleased();
      return;
    } else if (ev == eadk_event_backspace) {
      if (len > 0) {
        buf[--len] = '\0';
        drawInputField();
      }
    } else if (ev == eadk_event_clear) {
      if (len > 0) {
        len = 0;
        buf[0] = '\0';
        drawInputField();
      }
    } else {
      char ch = UI::eventToChar(ev);
      if (ch != '\0' && len < kMaxNameLen) {
        if (!(len == 0 && ch == ' ')) {
          buf[len++] = ch;
          buf[len] = '\0';
          drawInputField();
        }
      }
    }
  }
}

// ============================================================================
// Screen: Player Names List
// Returns false if Home was pressed (exit app).
// ============================================================================
bool runPlayerNamesScreen(GameSettings& s) {
  uint8_t selected = 0;
  uint8_t scrollTop = 0;
  static constexpr uint8_t kVisibleRows = 6;
  const uint16_t rowH = 26;
  const uint16_t startY = 40;
  const uint16_t listW = (s.playerCount > kVisibleRows) ? 290 : 296;

  auto drawRow = [&](uint8_t visIdx) {
    uint8_t idx = static_cast<uint8_t>(scrollTop + visIdx);
    if (idx >= s.playerCount) return;

    uint16_t y = static_cast<uint16_t>(startY + visIdx * rowH);
    bool isSel = (idx == selected);
    eadk_color_t rowBg = isSel ? UI::Color::kSelectedBg : UI::Color::kCardBg;
    eadk_color_t border =
        isSel ? UI::Color::kAccentBlue : UI::Color::kCardBorder;

    UI::drawCard(12, y, listW, static_cast<uint16_t>(rowH - 3), rowBg, border);
    if (isSel) {
      UI::fillRect(12, y, 4, static_cast<uint16_t>(rowH - 3),
                   UI::Color::kAccentBlue);
    }

    char numBuf[8];
    numBuf[0] = '\0';
    appendStr(numBuf, sizeof(numBuf), "#");
    appendUInt(numBuf, sizeof(numBuf), static_cast<uint32_t>(idx + 1));

    UI::drawText(numBuf, 22, static_cast<uint16_t>(y + 5), false,
                 UI::Color::kTextMuted, rowBg);
    UI::drawText(s.playerNames[idx], 52, static_cast<uint16_t>(y + 5), false,
                 UI::Color::kTextPrimary, rowBg);

    const char* tag = s.hasCustomName[idx] ? "Custom" : "Default";
    eadk_color_t tagColor =
        s.hasCustomName[idx] ? UI::Color::kAccentCyan : UI::Color::kTextMuted;
    UI::drawRightText(tag, static_cast<uint16_t>(12 + listW - 10),
                      static_cast<uint16_t>(y + 5), false, tagColor, rowBg);
  };

  auto drawScrollbar = [&]() {
    if (s.playerCount <= kVisibleRows) return;
    const uint16_t trackX = 307;
    const uint16_t trackY = startY;
    const uint16_t trackH = static_cast<uint16_t>(kVisibleRows * rowH - 3);
    UI::fillRect(trackX, trackY, 4, trackH, UI::Color::kCardBg);

    uint16_t thumbH =
        static_cast<uint16_t>((trackH * kVisibleRows) / s.playerCount);
    if (thumbH < 18) thumbH = 18;
    uint16_t maxScroll = static_cast<uint8_t>(s.playerCount - kVisibleRows);
    uint16_t thumbY = static_cast<uint16_t>(
        trackY + ((trackH - thumbH) * scrollTop) / maxScroll);
    UI::fillRect(trackX, thumbY, 4, thumbH, UI::Color::kAccentBlue);
  };

  auto drawFullScreen = [&]() {
    eadk_display_wait_for_vblank();
    UI::fillScreen();
    char badge[16];
    badge[0] = '\0';
    appendUInt(badge, sizeof(badge), s.playerCount);
    appendStr(badge, sizeof(badge), " Players");
    UI::drawHeader("PLAYER NAMES", badge, UI::Color::kAccentBlue);

    for (uint8_t i = 0; i < kVisibleRows; i++) {
      drawRow(i);
    }
    drawScrollbar();
    UI::drawCenteredText("Backspace: Reset all names to default", 200, false,
                         UI::Color::kTextMuted, UI::Color::kBg);
    UI::drawFooter("Up/Down: Pick  OK: Edit  Back: Done");
  };

  drawFullScreen();

  while (true) {
    UI::NavKey key = UI::waitForNavKey();
    if (key == UI::NavKey::Up || key == UI::NavKey::Down) {
      uint8_t prevSel = selected;
      uint8_t prevScroll = scrollTop;
      if (key == UI::NavKey::Up) {
        selected = (selected == 0) ? static_cast<uint8_t>(s.playerCount - 1)
                                   : static_cast<uint8_t>(selected - 1);
      } else {
        selected = static_cast<uint8_t>((selected + 1) % s.playerCount);
      }
      if (selected < scrollTop) scrollTop = selected;
      if (selected >= scrollTop + kVisibleRows) {
        scrollTop = static_cast<uint8_t>(selected - kVisibleRows + 1);
      }

      if (scrollTop != prevScroll) {
        for (uint8_t i = 0; i < kVisibleRows; i++) drawRow(i);
        drawScrollbar();
      } else {
        drawRow(static_cast<uint8_t>(prevSel - scrollTop));
        drawRow(static_cast<uint8_t>(selected - scrollTop));
      }
    } else if (UI::isConfirmKey(key)) {
      runEditSingleNameModal(s, selected);
      drawFullScreen();
    } else if (key == UI::NavKey::Clear) {
      if (UI::showConfirmModal("Reset Names?", "Reset all players to",
                               "Player 1, Player 2, ...?",
                               UI::Color::kAmber)) {
        for (uint8_t i = 0; i < kMaxPlayers; i++) {
          setDefaultPlayerName(s, i);
        }
      }
      drawFullScreen();
    } else if (key == UI::NavKey::Back) {
      return true;
    } else if (UI::isExitKey(key)) {
      if (UI::showExitWarningModal()) {
        return false;
      }
      drawFullScreen();
    }
  }
}

// ============================================================================
// Screen: Main Pre-Game Setup
// Returns true to start a round, false to exit app cleanly to Home menu.
// ============================================================================
bool runSetupScreen(const WordBank::Bank& bank, GameSettings& s) {
  static constexpr uint8_t kRowPlayers = 0;
  static constexpr uint8_t kRowImposters = 1;
  static constexpr uint8_t kRowCategory = 2;
  static constexpr uint8_t kRowHints = 3;
  static constexpr uint8_t kRowKnowEachOther = 4;
  static constexpr uint8_t kRowNames = 5;
  static constexpr uint8_t kRowStart = 6;
  static constexpr uint8_t kNumRows = 7;

  const size_t catCount = bank.categoryCount();
  if (s.categoryIndex >= static_cast<int16_t>(catCount)) {
    s.categoryIndex = -1;
  }

  const uint16_t startY = 40;
  const uint16_t rowH = 23;
  uint8_t selected = kRowStart;

  auto drawRow = [&](uint8_t rowIdx) {
    uint8_t maxImp = maxImpostersFor(s.playerCount);
    if (s.imposterCount > maxImp) s.imposterCount = maxImp;

    if (rowIdx == kRowStart) {
      UI::drawButton(46, 184, 228, 28, "START GAME", selected == kRowStart,
                     UI::Color::kAccentBlue, UI::Color::kCardBg);
      return;
    }

    auto drawSettingRow = [&](const char* label, const char* value,
                              eadk_color_t valColor, bool showArrows) {
      uint16_t y = static_cast<uint16_t>(startY + rowIdx * rowH);
      bool isSel = (selected == rowIdx);
      eadk_color_t bg = isSel ? UI::Color::kSelectedBg : UI::Color::kCardBg;
      eadk_color_t border =
          isSel ? UI::Color::kAccentBlue : UI::Color::kCardBorder;

      UI::drawCard(10, y, 300, static_cast<uint16_t>(rowH - 2), bg, border);
      if (isSel) {
        UI::fillRect(10, y, 4, static_cast<uint16_t>(rowH - 2),
                     UI::Color::kAccentBlue);
      }

      UI::drawText(label, 20, static_cast<uint16_t>(y + 4), false,
                   isSel ? UI::Color::kTextPrimary : UI::Color::kTextSecondary,
                   bg);

      char valBuf[36];
      valBuf[0] = '\0';
      if (showArrows && isSel) appendStr(valBuf, sizeof(valBuf), "< ");
      appendStr(valBuf, sizeof(valBuf), value);
      if (showArrows && isSel) appendStr(valBuf, sizeof(valBuf), " >");

      UI::drawRightText(valBuf, 300, static_cast<uint16_t>(y + 4), false,
                        valColor, bg);
    };

    if (rowIdx == kRowPlayers) {
      char playersVal[8];
      playersVal[0] = '\0';
      appendUInt(playersVal, sizeof(playersVal), s.playerCount);
      drawSettingRow("Players", playersVal, UI::Color::kTextPrimary, true);
    } else if (rowIdx == kRowImposters) {
      char impVal[16];
      impVal[0] = '\0';
      appendUInt(impVal, sizeof(impVal), s.imposterCount);
      if (maxImp > 1) {
        appendStr(impVal, sizeof(impVal), " (max ");
        appendUInt(impVal, sizeof(impVal), maxImp);
        appendStr(impVal, sizeof(impVal), ")");
      }
      drawSettingRow("Imposters", impVal, UI::Color::kImposter, maxImp > 1);
    } else if (rowIdx == kRowCategory) {
      char catBuf[32];
      if (s.categoryIndex < 0) {
        copyStr(catBuf, sizeof(catBuf), "All (Random)");
      } else {
        bank.getCategoryName(static_cast<size_t>(s.categoryIndex), catBuf,
                             sizeof(catBuf));
      }
      drawSettingRow("Category", catBuf, UI::Color::kAccentCyan, true);
    } else if (rowIdx == kRowHints) {
      drawSettingRow("Imposter Hints", s.imposterHints ? "ON" : "OFF",
                     s.imposterHints ? UI::Color::kCrewmate
                                     : UI::Color::kTextMuted,
                     true);
    } else if (rowIdx == kRowKnowEachOther) {
      const char* knowStr = "N/A (1 imp)";
      eadk_color_t knowColor = UI::Color::kTextMuted;
      if (s.imposterCount >= 2) {
        knowStr = s.impostersKnowEachOther ? "ON" : "OFF";
        knowColor = s.impostersKnowEachOther ? UI::Color::kAmber
                                             : UI::Color::kTextSecondary;
      }
      drawSettingRow("Imposters Know", knowStr, knowColor,
                     s.imposterCount >= 2);
    } else if (rowIdx == kRowNames) {
      char namesVal[20];
      namesVal[0] = '\0';
      uint8_t customCnt = countCustomNames(s);
      if (customCnt == 0) {
        appendStr(namesVal, sizeof(namesVal), "Default >");
      } else {
        appendUInt(namesVal, sizeof(namesVal), customCnt);
        appendStr(namesVal, sizeof(namesVal), " custom >");
      }
      drawSettingRow("Player Names", namesVal,
                     customCnt > 0 ? UI::Color::kAccentCyan
                                   : UI::Color::kTextSecondary,
                     false);
    }
  };

  auto drawFullScreen = [&]() {
    eadk_display_wait_for_vblank();
    UI::fillScreen();
    char badge[20];
    badge[0] = '\0';
    if (bank.isExternal()) {
      appendStr(badge, sizeof(badge), "JSON (");
      appendUInt(badge, sizeof(badge), static_cast<uint32_t>(catCount));
      appendStr(badge, sizeof(badge), ")");
    } else {
      appendStr(badge, sizeof(badge), "Built-in");
    }
    UI::drawHeader("IMPOSTER", badge, UI::Color::kAccentBlue);
    for (uint8_t r = 0; r < kNumRows; r++) {
      drawRow(r);
    }
    UI::drawFooter("Arrows: Change  OK: Select  Back: Exit");
  };

  drawFullScreen();

  auto adjustSelected = [&](int delta) {
    uint8_t maxImp = maxImpostersFor(s.playerCount);
    if (selected == kRowPlayers) {
      int next = static_cast<int>(s.playerCount) + delta;
      if (next < kMinPlayers) next = kMaxPlayers;
      if (next > kMaxPlayers) next = kMinPlayers;
      s.playerCount = static_cast<uint8_t>(next);
      uint8_t newMaxImp = maxImpostersFor(s.playerCount);
      if (s.imposterCount > newMaxImp) s.imposterCount = newMaxImp;
      drawRow(kRowPlayers);
      drawRow(kRowImposters);
      drawRow(kRowKnowEachOther);
      drawRow(kRowNames);
    } else if (selected == kRowImposters && maxImp > 1) {
      int next = static_cast<int>(s.imposterCount) + delta;
      if (next < 1) next = maxImp;
      if (next > maxImp) next = 1;
      s.imposterCount = static_cast<uint8_t>(next);
      drawRow(kRowImposters);
      drawRow(kRowKnowEachOther);
    } else if (selected == kRowCategory) {
      int next = static_cast<int>(s.categoryIndex) + delta;
      int maxCat = static_cast<int>(catCount) - 1;
      if (next < -1) next = maxCat;
      if (next > maxCat) next = -1;
      s.categoryIndex = static_cast<int16_t>(next);
      drawRow(kRowCategory);
    } else if (selected == kRowHints) {
      s.imposterHints = !s.imposterHints;
      drawRow(kRowHints);
    } else if (selected == kRowKnowEachOther && s.imposterCount >= 2) {
      s.impostersKnowEachOther = !s.impostersKnowEachOther;
      drawRow(kRowKnowEachOther);
    }
  };

  while (true) {
    UI::NavKey key = UI::waitForNavKey();
    if (key == UI::NavKey::Up || key == UI::NavKey::Down) {
      uint8_t prev = selected;
      if (key == UI::NavKey::Up) {
        selected = (selected == 0) ? static_cast<uint8_t>(kNumRows - 1)
                                   : static_cast<uint8_t>(selected - 1);
      } else {
        selected = static_cast<uint8_t>((selected + 1) % kNumRows);
      }
      drawRow(prev);
      drawRow(selected);
    } else if (key == UI::NavKey::Left || key == UI::NavKey::Right) {
      adjustSelected(key == UI::NavKey::Right ? 1 : -1);
    } else if (key == UI::NavKey::Exe) {
      if (selected == kRowNames) {
        if (!runPlayerNamesScreen(s)) return false;
        drawFullScreen();
      } else {
        return true;
      }
    } else if (key == UI::NavKey::Ok) {
      if (selected == kRowStart) {
        return true;
      } else if (selected == kRowNames) {
        if (!runPlayerNamesScreen(s)) return false;
        drawFullScreen();
      } else {
        adjustSelected(1);
      }
    } else if (key == UI::NavKey::Back) {
      return false;
    } else if (UI::isExitKey(key)) {
      if (UI::showExitWarningModal()) {
        return false;
      }
      drawFullScreen();
    }
  }
}

// ============================================================================
// Screen: Pass-and-Play Reveal Loop
// ============================================================================
enum class ScreenResult {
  Proceed,
  BackToSetup,
  ExitApp,
};

ScreenResult runRevealLoop(const GameSettings& s, const RoundState& r) {
  const char* catName = r.resolved.category;
  const char* secretWord = r.resolved.word;
  const char* secretHint = r.resolved.hint;

  for (uint8_t p = 0; p < s.playerCount; p++) {
    char progressBadge[16];
    progressBadge[0] = '\0';
    appendUInt(progressBadge, sizeof(progressBadge), static_cast<uint32_t>(p + 1));
    appendStr(progressBadge, sizeof(progressBadge), " / ");
    appendUInt(progressBadge, sizeof(progressBadge), s.playerCount);

    // ------------------------------------------------------------------------
    // Step A: Privacy Screen ("Pass to Player X")
    // ------------------------------------------------------------------------
    auto drawPrivacyScreen = [&]() {
      eadk_display_wait_for_vblank();
      UI::fillScreen();
      UI::drawHeader("PASS DEVICE", progressBadge, UI::Color::kAccentBlue);

      UI::drawCard(20, 50, 280, 110, UI::Color::kCardBg,
                   UI::Color::kCardBorder);
      UI::drawCenteredText("PASS CALCULATOR TO", 64, false,
                           UI::Color::kTextMuted, UI::Color::kCardBg);
      UI::drawCenteredText(s.playerNames[p], 90, true, UI::Color::kTextPrimary,
                           UI::Color::kCardBg);
      UI::drawCenteredText("Keep the screen hidden from others", 130, false,
                           UI::Color::kTextSecondary, UI::Color::kCardBg);

      UI::drawButton(46, 174, 228, 30, "OK: Reveal My Role", true,
                     UI::Color::kAccentBlue);
      UI::drawFooter("OK/EXE: Reveal   Back: Abort Round");
    };

    drawPrivacyScreen();
    while (true) {
      UI::NavKey key = UI::waitForNavKey();
      if (UI::isConfirmKey(key)) {
        break;
      } else if (UI::isExitKey(key)) {
        if (UI::showExitWarningModal()) {
          return ScreenResult::ExitApp;
        }
        drawPrivacyScreen();
      } else if (key == UI::NavKey::Back) {
        if (UI::showConfirmModal("Abort Round?", "Return to Main Setup?",
                                 nullptr, UI::Color::kImposter)) {
          return ScreenResult::BackToSetup;
        }
        drawPrivacyScreen();
      }
    }

    // ------------------------------------------------------------------------
    // Step B: Role Reveal Screen (Crewmate or Imposter)
    // ------------------------------------------------------------------------
    const bool isLastPlayer = (p + 1 >= s.playerCount);
    const char* nextBtnLabel =
        isLastPlayer ? "OK: Hide & Start Round" : "OK: Hide & Pass";

    auto drawRoleRevealScreen = [&]() {
      eadk_display_wait_for_vblank();
      UI::fillScreen();

      if (!r.isImposter[p]) {
        // CREWMATE VIEW
        UI::drawHeader("CREWMATE", s.playerNames[p], UI::Color::kCrewmate);

        UI::drawCard(18, 46, 284, 122, UI::Color::kCrewmateBg,
                     UI::Color::kCrewmate);

        UI::drawCenteredText("CATEGORY", 56, false, UI::Color::kTextMuted,
                             UI::Color::kCrewmateBg);
        UI::drawCenteredText(catName, 72, false, UI::Color::kAccentCyan,
                             UI::Color::kCrewmateBg);

        UI::fillRect(44, 94, 232, 1, UI::Color::kCardBorder);

        UI::drawCenteredText("SECRET WORD", 102, false, UI::Color::kCrewmate,
                             UI::Color::kCrewmateBg);
        UI::drawWrappedCenteredText(secretWord, UI::kScreenW / 2, 124, 260, 20,
                                    true, UI::Color::kTextPrimary,
                                    UI::Color::kCrewmateBg, 2);

        UI::drawButton(46, 178, 228, 28, nextBtnLabel, true,
                       UI::Color::kCrewmate);
      } else {
        // IMPOSTER VIEW
        UI::drawHeader("IMPOSTER", s.playerNames[p], UI::Color::kImposter);

        UI::drawCard(18, 44, 284, 128, UI::Color::kImposterBg,
                     UI::Color::kImposter);

        UI::drawCenteredText("YOU ARE THE IMPOSTER", 52, true,
                             UI::Color::kImposter, UI::Color::kImposterBg);

        char catLine[48];
        catLine[0] = '\0';
        appendStr(catLine, sizeof(catLine), "Category: ");
        appendStr(catLine, sizeof(catLine), catName);
        UI::drawCenteredText(catLine, 76, false, UI::Color::kTextSecondary,
                             UI::Color::kImposterBg);

        UI::fillRect(44, 94, 232, 1, UI::Color::kCardBorder);

        if (s.imposterHints && secretHint[0] != '\0') {
          UI::drawCenteredText("HINT", 99, false, UI::Color::kAmber,
                               UI::Color::kImposterBg);
          UI::drawWrappedCenteredText(secretHint, UI::kScreenW / 2, 115, 264,
                                      15, false, UI::Color::kTextPrimary,
                                      UI::Color::kImposterBg, 2);
        } else {
          UI::drawCenteredText("No hints enabled!", 106, false,
                               UI::Color::kAmber, UI::Color::kImposterBg);
          UI::drawCenteredText("Listen closely & blend in.", 124, false,
                               UI::Color::kTextSecondary,
                               UI::Color::kImposterBg);
        }

        if (s.impostersKnowEachOther && s.imposterCount >= 2) {
          char allyLine[64];
          allyLine[0] = '\0';
          appendStr(allyLine, sizeof(allyLine),
                    (s.imposterCount == 2) ? "Ally: " : "Allies: ");
          bool first = true;
          for (uint8_t other = 0; other < s.playerCount; other++) {
            if (other != p && r.isImposter[other]) {
              if (!first) appendStr(allyLine, sizeof(allyLine), ", ");
              appendStr(allyLine, sizeof(allyLine), s.playerNames[other]);
              first = false;
            }
          }
          UI::drawCenteredText(allyLine, 152, false, UI::Color::kImposter,
                               UI::Color::kImposterBg);
        }

        UI::drawButton(46, 180, 228, 28, nextBtnLabel, true,
                       UI::Color::kImposter);
      }

      UI::drawFooter("OK/EXE: Hide Role");
    };

    drawRoleRevealScreen();

    while (true) {
      UI::NavKey key = UI::waitForNavKey();
      if (UI::isConfirmKey(key)) {
        break;
      } else if (UI::isExitKey(key)) {
        if (UI::showExitWarningModal()) {
          return ScreenResult::ExitApp;
        }
        drawRoleRevealScreen();
      }
    }

    // ------------------------------------------------------------------------
    // Step C: Hide & Pass Confirmation Screen (between players)
    // ------------------------------------------------------------------------
    if (!isLastPlayer) {
      auto drawHideScreen = [&]() {
        eadk_display_wait_for_vblank();
        UI::fillScreen();
        char nextBadge[16];
        nextBadge[0] = '\0';
        appendStr(nextBadge, sizeof(nextBadge), "Next ");
        appendUInt(nextBadge, sizeof(nextBadge), static_cast<uint32_t>(p + 2));
        appendStr(nextBadge, sizeof(nextBadge), "/");
        appendUInt(nextBadge, sizeof(nextBadge), s.playerCount);

        UI::drawHeader("ROLE HIDDEN", nextBadge, UI::Color::kAccentCyan);

        UI::drawCard(24, 52, 272, 108, UI::Color::kCardBg,
                     UI::Color::kCardBorder);
        UI::drawCenteredText("Role safely hidden!", 64, false,
                             UI::Color::kCrewmate, UI::Color::kCardBg);
        UI::drawCenteredText("Hand calculator to:", 88, false,
                             UI::Color::kTextMuted, UI::Color::kCardBg);
        UI::drawCenteredText(s.playerNames[p + 1], 112, true,
                             UI::Color::kAccentCyan, UI::Color::kCardBg);

        UI::drawButton(54, 174, 212, 30, "OK: Next Player", true,
                       UI::Color::kAccentBlue);
        UI::drawFooter("OK/EXE: Continue   Back: Abort Round");
      };

      drawHideScreen();
      while (true) {
        UI::NavKey key = UI::waitForNavKey();
        if (UI::isConfirmKey(key)) {
          break;
        } else if (UI::isExitKey(key)) {
          if (UI::showExitWarningModal()) {
            return ScreenResult::ExitApp;
          }
          drawHideScreen();
        } else if (key == UI::NavKey::Back) {
          if (UI::showConfirmModal("Abort Round?", "Return to Main Setup?",
                                   nullptr, UI::Color::kImposter)) {
            return ScreenResult::BackToSetup;
          }
          drawHideScreen();
        }
      }
    }
  }

  return ScreenResult::Proceed;
}

// ============================================================================
// Screen: Round Start ("Player X starts!" + Reveal Imposter(s) button)
// ============================================================================
ScreenResult runRoundStartScreen(const GameSettings& s, const RoundState& r) {
  char badge[20];
  badge[0] = '\0';
  appendUInt(badge, sizeof(badge), s.playerCount);
  appendStr(badge, sizeof(badge), "P | ");
  appendUInt(badge, sizeof(badge), s.imposterCount);
  appendStr(badge, sizeof(badge), " Imp");

  const char* revealLabel =
      (s.imposterCount == 1) ? "OK: Reveal Imposter" : "OK: Reveal Imposters";

  auto drawScreen = [&]() {
    eadk_display_wait_for_vblank();
    UI::fillScreen();
    UI::drawHeader("GAME ON!", badge, UI::Color::kAccentBlue);

    UI::drawCard(18, 48, 284, 114, UI::Color::kCardBg, UI::Color::kAccentBlue);

    UI::drawCenteredText("FIRST TO SPEAK", 60, false, UI::Color::kTextMuted,
                         UI::Color::kCardBg);
    UI::drawCenteredText(s.playerNames[r.startingPlayer], 84, true,
                         UI::Color::kCrewmate, UI::Color::kCardBg);
    UI::drawCenteredText("starts!", 108, false, UI::Color::kTextPrimary,
                         UI::Color::kCardBg);

    UI::fillRect(46, 130, 228, 1, UI::Color::kCardBorder);

    char catLine[48];
    catLine[0] = '\0';
    appendStr(catLine, sizeof(catLine), "Category: ");
    appendStr(catLine, sizeof(catLine), r.resolved.category);
    UI::drawCenteredText(catLine, 139, false, UI::Color::kAccentCyan,
                         UI::Color::kCardBg);

    UI::drawButton(40, 174, 240, 32, revealLabel, true, UI::Color::kImposter);
    UI::drawFooter("OK/EXE: Reveal   Back: Main Setup");
  };

  drawScreen();

  while (true) {
    UI::NavKey key = UI::waitForNavKey();
    if (UI::isConfirmKey(key)) {
      if (UI::showConfirmModal(
              (s.imposterCount == 1) ? "Reveal Imposter?" : "Reveal Imposters?",
              "Show who the imposter was", "and the secret word?",
              UI::Color::kImposter)) {
        return ScreenResult::Proceed;
      }
      drawScreen();
    } else if (UI::isExitKey(key)) {
      if (UI::showExitWarningModal()) {
        return ScreenResult::ExitApp;
      }
      drawScreen();
    } else if (key == UI::NavKey::Back) {
      if (UI::showConfirmModal("End Round?", "Return to Main Setup?", nullptr,
                               UI::Color::kAmber)) {
        return ScreenResult::BackToSetup;
      }
      drawScreen();
    }
  }
}

// ============================================================================
// Screen: End-of-Round Reveal (Imposter(s) + Secret Word + Play Again)
// ============================================================================
ScreenResult runEndRevealScreen(const GameSettings& s, const RoundState& r) {
  char impList[96];
  impList[0] = '\0';
  uint8_t impFound = 0;
  for (uint8_t i = 0; i < s.playerCount; i++) {
    if (r.isImposter[i]) {
      if (impFound > 0) appendStr(impList, sizeof(impList), ", ");
      appendStr(impList, sizeof(impList), s.playerNames[i]);
      impFound++;
    }
  }

  auto drawButtons = [&](bool playAgainSelected) {
    UI::drawButton(16, 180, 138, 28, "Play Again", playAgainSelected,
                   UI::Color::kAccentBlue);
    UI::drawButton(166, 180, 138, 28, "Main Setup", !playAgainSelected,
                   UI::Color::kCardBorder);
  };

  bool playAgainSelected = true;

  auto drawScreen = [&]() {
    eadk_display_wait_for_vblank();
    UI::fillScreen();
    UI::drawHeader("ROUND OVER", nullptr, UI::Color::kImposter);

    // Card 1: Imposter(s)
    UI::drawCard(16, 42, 288, 62, UI::Color::kImposterBg, UI::Color::kImposter);
    UI::drawCenteredText(
        (impFound == 1) ? "THE IMPOSTER WAS" : "THE IMPOSTERS WERE", 48, false,
        UI::Color::kImposter, UI::Color::kImposterBg);

    if (impFound == 1) {
      UI::drawCenteredText(impList, 70, true, UI::Color::kTextPrimary,
                           UI::Color::kImposterBg);
    } else {
      UI::drawWrappedCenteredText(impList, UI::kScreenW / 2, 68, 268, 16, false,
                                  UI::Color::kTextPrimary,
                                  UI::Color::kImposterBg, 2);
    }

    // Card 2: Secret Word & Category
    UI::drawCard(16, 110, 288, 62, UI::Color::kCrewmateBg,
                 UI::Color::kCrewmate);
    UI::drawCenteredText("SECRET WORD", 116, false, UI::Color::kCrewmate,
                         UI::Color::kCrewmateBg);

    if (UI::textWidth(r.resolved.word, true) <= 272) {
      UI::drawCenteredText(r.resolved.word, 132, true, UI::Color::kTextPrimary,
                           UI::Color::kCrewmateBg);
    } else {
      UI::drawCenteredText(r.resolved.word, 134, false, UI::Color::kTextPrimary,
                           UI::Color::kCrewmateBg);
    }

    char catLine[48];
    catLine[0] = '\0';
    appendStr(catLine, sizeof(catLine), "Category: ");
    appendStr(catLine, sizeof(catLine), r.resolved.category);
    UI::drawCenteredText(catLine, 154, false, UI::Color::kTextSecondary,
                         UI::Color::kCrewmateBg);

    UI::drawFooter("Left/Right: Choose   OK: Select");
    drawButtons(playAgainSelected);
  };

  drawScreen();

  while (true) {
    UI::NavKey key = UI::waitForNavKey();
    if (key == UI::NavKey::Left || key == UI::NavKey::Right) {
      playAgainSelected = !playAgainSelected;
      drawButtons(playAgainSelected);
    } else if (UI::isConfirmKey(key)) {
      return playAgainSelected ? ScreenResult::Proceed
                               : ScreenResult::BackToSetup;
    } else if (key == UI::NavKey::Back) {
      return ScreenResult::BackToSetup;
    } else if (UI::isExitKey(key)) {
      if (UI::showExitWarningModal()) {
        return ScreenResult::ExitApp;
      }
      drawScreen();
    }
  }
}

}  // namespace

// ============================================================================
// Entry Point
// ============================================================================
int main(int argc, char* argv[]) {
  (void)argc;
  (void)argv;

  WordBank::Bank bank;
  bank.init();

  GameSettings settings;
  initSettings(settings);
  WordHistory history;
  UI::syncKeyboardState();

  while (true) {
    if (!runSetupScreen(bank, settings)) {
      break;  // Clean exit back to NumWorks Home menu
    }

    bool running = true;
    while (running) {
      RoundState round;
      startNewRound(bank, settings, round, history);

      ScreenResult res = runRevealLoop(settings, round);
      if (res == ScreenResult::ExitApp) return 0;
      if (res == ScreenResult::BackToSetup) break;

      res = runRoundStartScreen(settings, round);
      if (res == ScreenResult::ExitApp) return 0;
      if (res == ScreenResult::BackToSetup) break;

      res = runEndRevealScreen(settings, round);
      if (res == ScreenResult::ExitApp) return 0;
      running = (res == ScreenResult::Proceed);
    }
  }

  return 0;
}
