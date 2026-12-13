#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern "C" {
#include <eadk.h>
}

#include "game_data.h"
#include "ui.h"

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
void startNewRound(const GameSettings& s, RoundState& r, WordHistory& hist) {
  // 1. Pick category and word (avoiding recently played words)
  if (s.categoryIndex >= 0 &&
      static_cast<size_t>(s.categoryIndex) < GameData::kCategoryCount) {
    r.categoryIdx = static_cast<size_t>(s.categoryIndex);
    const auto& cat = GameData::kCategories[r.categoryIdx];
    size_t chosen = 0;
    for (int attempt = 0; attempt < 24; attempt++) {
      chosen = static_cast<size_t>(randRange(static_cast<uint32_t>(cat.count)));
      uint32_t uid = static_cast<uint32_t>((r.categoryIdx << 16) | chosen);
      if (!hist.contains(uid)) break;
    }
    r.wordIdx = chosen;
  } else {
    // Uniform across all words across all categories
    size_t totalWords = 0;
    for (size_t c = 0; c < GameData::kCategoryCount; c++) {
      totalWords += GameData::kCategories[c].count;
    }
    size_t chosenCat = 0;
    size_t chosenWord = 0;
    for (int attempt = 0; attempt < 24; attempt++) {
      size_t flat = static_cast<size_t>(randRange(static_cast<uint32_t>(totalWords)));
      for (size_t c = 0; c < GameData::kCategoryCount; c++) {
        if (flat < GameData::kCategories[c].count) {
          chosenCat = c;
          chosenWord = flat;
          break;
        }
        flat -= GameData::kCategories[c].count;
      }
      uint32_t uid = static_cast<uint32_t>((chosenCat << 16) | chosenWord);
      if (!hist.contains(uid)) break;
    }
    r.categoryIdx = chosenCat;
    r.wordIdx = chosenWord;
  }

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

  char title[32];
  title[0] = '\0';
  appendStr(title, sizeof(title), "Rename Player ");
  appendUInt(title, sizeof(title), static_cast<uint32_t>(playerIdx + 1));

  while (true) {
    UI::drawCard(boxX, boxY, boxW, boxH, UI::Color::kHeaderBg,
                 UI::Color::kAccentBlue);
    UI::drawRectOutline(boxX, boxY, boxW, boxH, UI::Color::kAccentBlue, 2);

    UI::drawCenteredText(title, static_cast<uint16_t>(boxY + 12), true,
                         UI::Color::kTextPrimary, UI::Color::kHeaderBg);

    // Input field
    const uint16_t fieldX = static_cast<uint16_t>(boxX + 18);
    const uint16_t fieldY = static_cast<uint16_t>(boxY + 46);
    const uint16_t fieldW = static_cast<uint16_t>(boxW - 36);
    const uint16_t fieldH = 30;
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

    UI::drawCenteredText("Press Alpha for letters, Del to erase",
                         static_cast<uint16_t>(boxY + 88), false,
                         UI::Color::kTextSecondary, UI::Color::kHeaderBg);
    UI::drawCenteredText("Leave blank for default name",
                         static_cast<uint16_t>(boxY + 104), false,
                         UI::Color::kTextMuted, UI::Color::kHeaderBg);
    UI::drawCenteredText("OK/EXE: Save   Back: Cancel",
                         static_cast<uint16_t>(boxY + 122), false,
                         UI::Color::kAccentCyan, UI::Color::kHeaderBg);

    eadk_event_t ev = UI::waitForEvent();
    if (UI::isConfirmEvent(ev)) {
      // Trim trailing spaces
      while (len > 0 && buf[len - 1] == ' ') {
        buf[--len] = '\0';
      }
      if (len == 0) {
        setDefaultPlayerName(s, playerIdx);
      } else {
        copyStr(s.playerNames[playerIdx], kMaxNameLen + 1, buf);
        s.hasCustomName[playerIdx] = true;
      }
      return;
    } else if (ev == eadk_event_back) {
      return;
    } else if (ev == eadk_event_backspace) {
      if (len > 0) {
        buf[--len] = '\0';
      }
    } else if (ev == eadk_event_clear) {
      len = 0;
      buf[0] = '\0';
    } else {
      char ch = UI::eventToChar(ev);
      if (ch != '\0' && len < kMaxNameLen) {
        // Avoid leading spaces
        if (!(len == 0 && ch == ' ')) {
          buf[len++] = ch;
          buf[len] = '\0';
        }
      }
    }
  }
}

// ============================================================================
// Screen: Player Names List
// ============================================================================
void runPlayerNamesScreen(GameSettings& s) {
  uint8_t selected = 0;
  uint8_t scrollTop = 0;
  static constexpr uint8_t kVisibleRows = 6;

  while (true) {
    if (selected < scrollTop) scrollTop = selected;
    if (selected >= scrollTop + kVisibleRows) {
      scrollTop = static_cast<uint8_t>(selected - kVisibleRows + 1);
    }

    UI::fillScreen();
    char badge[16];
    badge[0] = '\0';
    appendUInt(badge, sizeof(badge), s.playerCount);
    appendStr(badge, sizeof(badge), " Players");
    UI::drawHeader("PLAYER NAMES", badge, UI::Color::kAccentBlue);

    const uint16_t rowH = 26;
    const uint16_t startY = 40;
    const uint16_t listW = (s.playerCount > kVisibleRows) ? 290 : 296;

    for (uint8_t i = 0; i < kVisibleRows; i++) {
      uint8_t idx = static_cast<uint8_t>(scrollTop + i);
      if (idx >= s.playerCount) break;

      uint16_t y = static_cast<uint16_t>(startY + i * rowH);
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
    }

    // Scrollbar if more than kVisibleRows players
    if (s.playerCount > kVisibleRows) {
      const uint16_t trackX = 307;
      const uint16_t trackY = startY;
      const uint16_t trackH = static_cast<uint16_t>(kVisibleRows * rowH - 3);
      UI::fillRect(trackX, trackY, 4, trackH, UI::Color::kCardBg);

      uint16_t thumbH = static_cast<uint16_t>(
          (trackH * kVisibleRows) / s.playerCount);
      if (thumbH < 18) thumbH = 18;
      uint16_t maxScroll = static_cast<uint8_t>(s.playerCount - kVisibleRows);
      uint16_t thumbY = static_cast<uint16_t>(
          trackY + ((trackH - thumbH) * scrollTop) / maxScroll);
      UI::fillRect(trackX, thumbY, 4, thumbH, UI::Color::kAccentBlue);
    }

    UI::drawCenteredText("Clear: Reset all names to default", 200, false,
                         UI::Color::kTextMuted, UI::Color::kBg);
    UI::drawFooter("Up/Down: Pick  OK: Edit  Back: Done");

    eadk_event_t ev = UI::waitForEvent();
    if (ev == eadk_event_up) {
      selected = (selected == 0) ? static_cast<uint8_t>(s.playerCount - 1)
                                 : static_cast<uint8_t>(selected - 1);
    } else if (ev == eadk_event_down) {
      selected = static_cast<uint8_t>((selected + 1) % s.playerCount);
    } else if (UI::isConfirmEvent(ev)) {
      runEditSingleNameModal(s, selected);
    } else if (ev == eadk_event_clear) {
      if (UI::showConfirmModal("Reset Names?", "Reset all players to",
                               "Player 1, Player 2, ...?",
                               UI::Color::kAmber)) {
        for (uint8_t i = 0; i < kMaxPlayers; i++) {
          setDefaultPlayerName(s, i);
        }
      }
    } else if (ev == eadk_event_back) {
      return;
    }
  }
}

// ============================================================================
// Screen: Main Pre-Game Setup
// Returns true to start a round, false to exit app cleanly to Home menu.
// ============================================================================
bool runSetupScreen(GameSettings& s) {
  static constexpr uint8_t kRowPlayers = 0;
  static constexpr uint8_t kRowImposters = 1;
  static constexpr uint8_t kRowCategory = 2;
  static constexpr uint8_t kRowHints = 3;
  static constexpr uint8_t kRowKnowEachOther = 4;
  static constexpr uint8_t kRowNames = 5;
  static constexpr uint8_t kRowStart = 6;
  static constexpr uint8_t kNumRows = 7;

  uint8_t selected = kRowStart;

  while (true) {
    // Keep imposter count bounded by player count
    uint8_t maxImp = maxImpostersFor(s.playerCount);
    if (s.imposterCount > maxImp) s.imposterCount = maxImp;

    UI::fillScreen();
    UI::drawHeader("IMPOSTER", "Setup", UI::Color::kAccentBlue);

    const uint16_t startY = 40;
    const uint16_t rowH = 23;

    auto drawSettingRow = [&](uint8_t rowIdx, const char* label,
                              const char* value, eadk_color_t valColor,
                              bool showArrows) {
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

    // Row 0: Players
    char playersVal[8];
    playersVal[0] = '\0';
    appendUInt(playersVal, sizeof(playersVal), s.playerCount);
    drawSettingRow(kRowPlayers, "Players", playersVal, UI::Color::kTextPrimary,
                   true);

    // Row 1: Imposters
    char impVal[16];
    impVal[0] = '\0';
    appendUInt(impVal, sizeof(impVal), s.imposterCount);
    if (maxImp > 1) {
      appendStr(impVal, sizeof(impVal), " (max ");
      appendUInt(impVal, sizeof(impVal), maxImp);
      appendStr(impVal, sizeof(impVal), ")");
    }
    drawSettingRow(kRowImposters, "Imposters", impVal, UI::Color::kImposter,
                   maxImp > 1);

    // Row 2: Category
    const char* catName =
        (s.categoryIndex < 0)
            ? "All (Random)"
            : GameData::kCategories[s.categoryIndex].name;
    drawSettingRow(kRowCategory, "Category", catName, UI::Color::kAccentCyan,
                   true);

    // Row 3: Imposter Hints
    drawSettingRow(kRowHints, "Imposter Hints", s.imposterHints ? "ON" : "OFF",
                   s.imposterHints ? UI::Color::kCrewmate
                                   : UI::Color::kTextMuted,
                   true);

    // Row 4: Imposters Know Each Other
    const char* knowStr = "N/A (1 imp)";
    eadk_color_t knowColor = UI::Color::kTextMuted;
    if (s.imposterCount >= 2) {
      knowStr = s.impostersKnowEachOther ? "ON" : "OFF";
      knowColor = s.impostersKnowEachOther ? UI::Color::kAmber
                                           : UI::Color::kTextSecondary;
    }
    drawSettingRow(kRowKnowEachOther, "Imposters Know", knowStr, knowColor,
                   s.imposterCount >= 2);

    // Row 5: Player Names
    char namesVal[20];
    namesVal[0] = '\0';
    uint8_t customCnt = countCustomNames(s);
    if (customCnt == 0) {
      appendStr(namesVal, sizeof(namesVal), "Default >");
    } else {
      appendUInt(namesVal, sizeof(namesVal), customCnt);
      appendStr(namesVal, sizeof(namesVal), " custom >");
    }
    drawSettingRow(kRowNames, "Player Names", namesVal,
                   customCnt > 0 ? UI::Color::kAccentCyan
                                 : UI::Color::kTextSecondary,
                   false);

    // Row 6: Start Game button
    UI::drawButton(46, 184, 228, 28, "START GAME", selected == kRowStart,
                   UI::Color::kAccentBlue, UI::Color::kCardBg);

    UI::drawFooter("Arrows: Change  OK: Select  Back: Exit");

    eadk_event_t ev = UI::waitForEvent();
    if (ev == eadk_event_up) {
      selected = (selected == 0) ? static_cast<uint8_t>(kNumRows - 1)
                                 : static_cast<uint8_t>(selected - 1);
    } else if (ev == eadk_event_down) {
      selected = static_cast<uint8_t>((selected + 1) % kNumRows);
    } else if (ev == eadk_event_left || ev == eadk_event_right) {
      int delta = (ev == eadk_event_right) ? 1 : -1;
      if (selected == kRowPlayers) {
        int next = static_cast<int>(s.playerCount) + delta;
        if (next < kMinPlayers) next = kMaxPlayers;
        if (next > kMaxPlayers) next = kMinPlayers;
        s.playerCount = static_cast<uint8_t>(next);
      } else if (selected == kRowImposters && maxImp > 1) {
        int next = static_cast<int>(s.imposterCount) + delta;
        if (next < 1) next = maxImp;
        if (next > maxImp) next = 1;
        s.imposterCount = static_cast<uint8_t>(next);
      } else if (selected == kRowCategory) {
        int next = static_cast<int>(s.categoryIndex) + delta;
        int maxCat = static_cast<int>(GameData::kCategoryCount) - 1;
        if (next < -1) next = maxCat;
        if (next > maxCat) next = -1;
        s.categoryIndex = static_cast<int16_t>(next);
      } else if (selected == kRowHints) {
        s.imposterHints = !s.imposterHints;
      } else if (selected == kRowKnowEachOther && s.imposterCount >= 2) {
        s.impostersKnowEachOther = !s.impostersKnowEachOther;
      }
    } else if (ev == eadk_event_exe) {
      // Quick-start from anywhere with EXE (unless on Edit Names)
      if (selected == kRowNames) {
        runPlayerNamesScreen(s);
      } else {
        return true;
      }
    } else if (ev == eadk_event_ok) {
      if (selected == kRowStart) {
        return true;
      } else if (selected == kRowNames) {
        runPlayerNamesScreen(s);
      } else if (selected == kRowHints) {
        s.imposterHints = !s.imposterHints;
      } else if (selected == kRowKnowEachOther && s.imposterCount >= 2) {
        s.impostersKnowEachOther = !s.impostersKnowEachOther;
      } else if (selected == kRowCategory) {
        int next = static_cast<int>(s.categoryIndex) + 1;
        if (next >= static_cast<int>(GameData::kCategoryCount)) next = -1;
        s.categoryIndex = static_cast<int16_t>(next);
      }
    } else if (ev == eadk_event_back) {
      return false;
    }
  }
}

// ============================================================================
// Screen: Pass-and-Play Reveal Loop
// Returns true if all players viewed their roles, false if aborted.
// ============================================================================
bool runRevealLoop(const GameSettings& s, const RoundState& r) {
  const auto& cat = GameData::kCategories[r.categoryIdx];
  const auto& entry = cat.words[r.wordIdx];

  for (uint8_t p = 0; p < s.playerCount; p++) {
    char progressBadge[16];
    progressBadge[0] = '\0';
    appendUInt(progressBadge, sizeof(progressBadge), static_cast<uint32_t>(p + 1));
    appendStr(progressBadge, sizeof(progressBadge), " / ");
    appendUInt(progressBadge, sizeof(progressBadge), s.playerCount);

    // ------------------------------------------------------------------------
    // Step A: Privacy Screen ("Pass to Player X")
    // ------------------------------------------------------------------------
    while (true) {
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

      eadk_event_t ev = UI::waitForEvent();
      if (UI::isConfirmEvent(ev)) {
        break;
      } else if (ev == eadk_event_back) {
        if (UI::showConfirmModal("Abort Round?", "Return to Main Setup?",
                                 nullptr, UI::Color::kImposter)) {
          return false;
        }
      }
    }

    // ------------------------------------------------------------------------
    // Step B: Role Reveal Screen (Crewmate or Imposter)
    // ------------------------------------------------------------------------
    const bool isLastPlayer = (p + 1 >= s.playerCount);
    const char* nextBtnLabel =
        isLastPlayer ? "OK: Hide & Start Round" : "OK: Hide & Pass";

    while (true) {
      UI::fillScreen();

      if (!r.isImposter[p]) {
        // CREWMATE VIEW
        UI::drawHeader("CREWMATE", s.playerNames[p], UI::Color::kCrewmate);

        UI::drawCard(18, 46, 284, 122, UI::Color::kCrewmateBg,
                     UI::Color::kCrewmate);

        UI::drawCenteredText("CATEGORY", 56, false, UI::Color::kTextMuted,
                             UI::Color::kCrewmateBg);
        UI::drawCenteredText(cat.name, 72, false, UI::Color::kAccentCyan,
                             UI::Color::kCrewmateBg);

        UI::fillRect(44, 94, 232, 1, UI::Color::kCardBorder);

        UI::drawCenteredText("SECRET WORD", 102, false, UI::Color::kCrewmate,
                             UI::Color::kCrewmateBg);
        UI::drawWrappedCenteredText(entry.word, UI::kScreenW / 2, 124, 260, 20,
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

        char catLine[44];
        catLine[0] = '\0';
        appendStr(catLine, sizeof(catLine), "Category: ");
        appendStr(catLine, sizeof(catLine), cat.name);
        UI::drawCenteredText(catLine, 76, false, UI::Color::kTextSecondary,
                             UI::Color::kImposterBg);

        UI::fillRect(44, 94, 232, 1, UI::Color::kCardBorder);

        if (s.imposterHints) {
          UI::drawCenteredText("HINT", 99, false, UI::Color::kAmber,
                               UI::Color::kImposterBg);
          UI::drawWrappedCenteredText(entry.hint, UI::kScreenW / 2, 115, 264,
                                      15, false, UI::Color::kTextPrimary,
                                      UI::Color::kImposterBg, 2);
        } else {
          UI::drawCenteredText("No hints enabled!", 106, false,
                               UI::Color::kAmber, UI::Color::kImposterBg);
          UI::drawCenteredText("Listen closely & blend in.", 124, false,
                               UI::Color::kTextSecondary,
                               UI::Color::kImposterBg);
        }

        // Optional: show fellow imposter(s) if setting is enabled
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

      eadk_event_t ev = UI::waitForEvent();
      if (UI::isConfirmEvent(ev)) {
        break;
      }
    }

    // ------------------------------------------------------------------------
    // Step C: Hide & Pass Confirmation Screen (between players)
    // ------------------------------------------------------------------------
    if (!isLastPlayer) {
      while (true) {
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

        eadk_event_t ev = UI::waitForEvent();
        if (UI::isConfirmEvent(ev)) {
          break;
        } else if (ev == eadk_event_back) {
          if (UI::showConfirmModal("Abort Round?", "Return to Main Setup?",
                                   nullptr, UI::Color::kImposter)) {
            return false;
          }
        }
      }
    }
  }

  return true;
}

// ============================================================================
// Screen: Round Start ("Player X starts!" + Reveal Imposter(s) button)
// Returns true to reveal imposters, false to return to Main Setup.
// ============================================================================
bool runRoundStartScreen(const GameSettings& s, const RoundState& r) {
  const auto& cat = GameData::kCategories[r.categoryIdx];

  char badge[20];
  badge[0] = '\0';
  appendUInt(badge, sizeof(badge), s.playerCount);
  appendStr(badge, sizeof(badge), "P | ");
  appendUInt(badge, sizeof(badge), s.imposterCount);
  appendStr(badge, sizeof(badge), " Imp");

  const char* revealLabel =
      (s.imposterCount == 1) ? "OK: Reveal Imposter" : "OK: Reveal Imposters";

  while (true) {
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

    char catLine[44];
    catLine[0] = '\0';
    appendStr(catLine, sizeof(catLine), "Category: ");
    appendStr(catLine, sizeof(catLine), cat.name);
    UI::drawCenteredText(catLine, 139, false, UI::Color::kAccentCyan,
                         UI::Color::kCardBg);

    UI::drawButton(40, 174, 240, 32, revealLabel, true, UI::Color::kImposter);
    UI::drawFooter("OK/EXE: Reveal   Back: Main Setup");

    eadk_event_t ev = UI::waitForEvent();
    if (UI::isConfirmEvent(ev)) {
      if (UI::showConfirmModal(
              (s.imposterCount == 1) ? "Reveal Imposter?" : "Reveal Imposters?",
              "Show who the imposter was", "and the secret word?",
              UI::Color::kImposter)) {
        return true;
      }
    } else if (ev == eadk_event_back) {
      if (UI::showConfirmModal("End Round?", "Return to Main Setup?", nullptr,
                               UI::Color::kAmber)) {
        return false;
      }
    }
  }
}

// ============================================================================
// Screen: End-of-Round Reveal (Imposter(s) + Secret Word + Play Again)
// Returns true for "Play Again", false for "Main Setup".
// ============================================================================
bool runEndRevealScreen(const GameSettings& s, const RoundState& r) {
  const auto& cat = GameData::kCategories[r.categoryIdx];
  const auto& entry = cat.words[r.wordIdx];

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

  bool playAgainSelected = true;

  while (true) {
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
    UI::drawCenteredText(entry.word, 132, true, UI::Color::kTextPrimary,
                         UI::Color::kCrewmateBg);

    char catLine[44];
    catLine[0] = '\0';
    appendStr(catLine, sizeof(catLine), "Category: ");
    appendStr(catLine, sizeof(catLine), cat.name);
    UI::drawCenteredText(catLine, 154, false, UI::Color::kTextSecondary,
                         UI::Color::kCrewmateBg);

    // Bottom buttons: Play Again / Main Setup
    UI::drawButton(16, 180, 138, 28, "Play Again", playAgainSelected,
                   UI::Color::kAccentBlue);
    UI::drawButton(166, 180, 138, 28, "Main Setup", !playAgainSelected,
                   UI::Color::kCardBorder);

    UI::drawFooter("Left/Right: Choose   OK: Select");

    eadk_event_t ev = UI::waitForEvent();
    if (ev == eadk_event_left || ev == eadk_event_right) {
      playAgainSelected = !playAgainSelected;
    } else if (UI::isConfirmEvent(ev)) {
      return playAgainSelected;
    } else if (ev == eadk_event_back) {
      return false;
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

  GameSettings settings;
  initSettings(settings);
  WordHistory history;

  while (true) {
    if (!runSetupScreen(settings)) {
      break;  // Clean exit back to NumWorks Home menu
    }

    bool playAgain = true;
    while (playAgain) {
      RoundState round;
      startNewRound(settings, round, history);

      if (!runRevealLoop(settings, round)) {
        break;  // Aborted back to Main Setup
      }

      if (!runRoundStartScreen(settings, round)) {
        break;  // Returned to Main Setup
      }

      playAgain = runEndRevealScreen(settings, round);
    }
  }

  return 0;
}
