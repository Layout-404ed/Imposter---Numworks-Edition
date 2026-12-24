#include "ui.h"

#include <string.h>

namespace UI {

void fillScreen(eadk_color_t color) {
  eadk_display_push_rect_uniform(eadk_screen_rect, color);
}

void fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
              eadk_color_t color) {
  if (w == 0 || h == 0) return;
  eadk_display_push_rect_uniform({x, y, w, h}, color);
}

void drawRectOutline(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                     eadk_color_t color, uint16_t thickness) {
  if (w == 0 || h == 0 || thickness == 0) return;
  fillRect(x, y, w, thickness, color);
  fillRect(x, static_cast<uint16_t>(y + h - thickness), w, thickness, color);
  fillRect(x, y, thickness, h, color);
  fillRect(static_cast<uint16_t>(x + w - thickness), y, thickness, h, color);
}

void drawCard(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
              eadk_color_t fillColor, eadk_color_t borderColor) {
  fillRect(x, y, w, h, fillColor);
  drawRectOutline(x, y, w, h, borderColor, 1);
}

void drawHeader(const char* title, const char* rightBadge,
                eadk_color_t accentColor) {
  fillRect(0, 0, kScreenW, kHeaderH - 2, Color::kHeaderBg);
  fillRect(0, kHeaderH - 2, kScreenW, 2, accentColor);

  drawText(title, 12, 8, true, Color::kTextPrimary, Color::kHeaderBg);
  if (rightBadge != nullptr && rightBadge[0] != '\0') {
    drawRightText(rightBadge, kScreenW - 12, 10, false, Color::kTextSecondary,
                  Color::kHeaderBg);
  }
}

void drawFooter(const char* hintText) {
  uint16_t y = kScreenH - kFooterH;
  fillRect(0, y, kScreenW, 1, Color::kCardBorder);
  fillRect(0, static_cast<uint16_t>(y + 1), kScreenW,
           static_cast<uint16_t>(kFooterH - 1), Color::kFooterBg);
  drawCenteredText(hintText, static_cast<uint16_t>(y + 4), false,
                   Color::kTextMuted, Color::kFooterBg);
}

void drawButton(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                const char* label, bool selected, eadk_color_t activeColor,
                eadk_color_t inactiveColor) {
  eadk_color_t bg = selected ? activeColor : inactiveColor;
  eadk_color_t border = selected ? Color::kTextPrimary : Color::kCardBorder;
  eadk_color_t fg = selected ? Color::kTextPrimary : Color::kTextSecondary;

  fillRect(x, y, w, h, bg);
  drawRectOutline(x, y, w, h, border, selected ? 2 : 1);
  drawCenteredTextInRect(label, {x, y, w, h}, false, fg, bg);
}

namespace {
size_t utf8CodepointCount(const char* text) {
  if (text == nullptr) return 0;
  size_t count = 0;
  for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text);
       *p != '\0'; p++) {
    if ((*p & 0xC0) != 0x80) count++;
  }
  return count;
}
}  // namespace

uint16_t textWidth(const char* text, bool largeFont) {
  if (text == nullptr) return 0;
  size_t len = utf8CodepointCount(text);
  uint16_t charW = largeFont ? kLargeCharW : kSmallCharW;
  return static_cast<uint16_t>(len * charW);
}

void drawText(const char* text, uint16_t x, uint16_t y, bool largeFont,
              eadk_color_t fg, eadk_color_t bg) {
  if (text == nullptr || text[0] == '\0') return;
  eadk_display_draw_string(text, {x, y}, largeFont, fg, bg);
}

void drawCenteredText(const char* text, uint16_t y, bool largeFont,
                      eadk_color_t fg, eadk_color_t bg) {
  uint16_t w = textWidth(text, largeFont);
  uint16_t x = (w < kScreenW) ? static_cast<uint16_t>((kScreenW - w) / 2) : 0;
  drawText(text, x, y, largeFont, fg, bg);
}

void drawCenteredTextInRect(const char* text, eadk_rect_t rect, bool largeFont,
                            eadk_color_t fg, eadk_color_t bg) {
  uint16_t w = textWidth(text, largeFont);
  uint16_t h = largeFont ? kLargeCharH : kSmallCharH;
  uint16_t x = rect.x;
  if (w < rect.width) {
    x = static_cast<uint16_t>(rect.x + (rect.width - w) / 2);
  }
  uint16_t y = rect.y;
  if (h < rect.height) {
    y = static_cast<uint16_t>(rect.y + (rect.height - h) / 2);
  }
  drawText(text, x, y, largeFont, fg, bg);
}

void drawRightText(const char* text, uint16_t rightX, uint16_t y,
                   bool largeFont, eadk_color_t fg, eadk_color_t bg) {
  uint16_t w = textWidth(text, largeFont);
  uint16_t x = (w < rightX) ? static_cast<uint16_t>(rightX - w) : 0;
  drawText(text, x, y, largeFont, fg, bg);
}

uint16_t drawWrappedCenteredText(const char* text, uint16_t centerX,
                                 uint16_t startY, uint16_t maxWidth,
                                 uint16_t lineHeight, bool largeFont,
                                 eadk_color_t fg, eadk_color_t bg,
                                 uint8_t maxLines) {
  if (text == nullptr || text[0] == '\0' || maxLines == 0) return startY;

  uint16_t charW = largeFont ? kLargeCharW : kSmallCharW;
  size_t maxChars = maxWidth / charW;
  if (maxChars < 4) maxChars = 4;
  if (maxChars > 46) maxChars = 46;

  const char* p = text;
  uint16_t y = startY;
  uint8_t linesDrawn = 0;

  while (*p != '\0' && linesDrawn < maxLines) {
    while (*p == ' ') p++;
    if (*p == '\0') break;

    // Advance up to maxChars UTF-8 codepoints (and <= 60 bytes)
    size_t bytes = 0;
    size_t codepoints = 0;
    size_t lastSpaceBytes = 0;
    bool hitEnd = true;

    while (p[bytes] != '\0') {
      unsigned char ch = static_cast<unsigned char>(p[bytes]);
      size_t seqLen = 1;
      if ((ch & 0xE0) == 0xC0) seqLen = 2;
      else if ((ch & 0xF0) == 0xE0) seqLen = 3;
      else if ((ch & 0xF8) == 0xF0) seqLen = 4;

      if (codepoints >= maxChars || bytes + seqLen >= 60) {
        hitEnd = false;
        break;
      }
      if (ch == ' ') {
        lastSpaceBytes = bytes;
      }
      bytes += seqLen;
      codepoints++;
    }

    size_t takeBytes = bytes;
    if (!hitEnd && lastSpaceBytes > 0) {
      takeBytes = lastSpaceBytes;
    }

    char lineBuf[64];
    if (takeBytes >= sizeof(lineBuf)) takeBytes = sizeof(lineBuf) - 1;
    memcpy(lineBuf, p, takeBytes);
    lineBuf[takeBytes] = '\0';

    while (takeBytes > 0 && lineBuf[takeBytes - 1] == ' ') {
      lineBuf[--takeBytes] = '\0';
    }

    uint16_t w = textWidth(lineBuf, largeFont);
    uint16_t x = (w / 2 < centerX) ? static_cast<uint16_t>(centerX - w / 2) : 0;
    drawText(lineBuf, x, y, largeFont, fg, bg);

    p += takeBytes;
    y = static_cast<uint16_t>(y + lineHeight);
    linesDrawn++;
  }

  return y;
}

namespace {
eadk_keyboard_state_t sPrevKbdState = 0;
bool sKbdInitialized = false;
NavKey sHeldArrow = NavKey::None;
uint64_t sHeldStartMs = 0;
uint64_t sLastRepeatMs = 0;

static constexpr uint32_t kPollMs = 15;
static constexpr uint64_t kRepeatDelayMs = 350;
static constexpr uint64_t kRepeatIntervalMs = 110;

NavKey arrowFromState(eadk_keyboard_state_t state) {
  if (eadk_keyboard_key_down(state, eadk_key_up)) return NavKey::Up;
  if (eadk_keyboard_key_down(state, eadk_key_down)) return NavKey::Down;
  if (eadk_keyboard_key_down(state, eadk_key_left)) return NavKey::Left;
  if (eadk_keyboard_key_down(state, eadk_key_right)) return NavKey::Right;
  return NavKey::None;
}
}  // namespace

void syncKeyboardState() {
  sPrevKbdState = eadk_keyboard_scan();
  sKbdInitialized = true;
  sHeldArrow = NavKey::None;
}

void waitForKeysReleased() {
  while (eadk_keyboard_scan() != 0) {
    eadk_timing_msleep(kPollMs);
  }
  eadk_timing_msleep(kPollMs);
  int32_t zeroTimeout = 0;
  eadk_event_get(&zeroTimeout);
  syncKeyboardState();
}

bool isConfirmKey(NavKey key) {
  return key == NavKey::Ok || key == NavKey::Exe;
}

bool isExitKey(NavKey key) {
  return key == NavKey::Home || key == NavKey::Power;
}

NavKey waitForNavKey() {
  if (!sKbdInitialized) {
    syncKeyboardState();
  }

  while (true) {
    eadk_keyboard_state_t cur = eadk_keyboard_scan();
    eadk_keyboard_state_t pressed = cur & ~sPrevKbdState;
    sPrevKbdState = cur;

    if (eadk_keyboard_key_down(pressed, eadk_key_home)) {
      sHeldArrow = NavKey::None;
      return NavKey::Home;
    }

    // Check newly pressed non-repeating action keys first
    if (eadk_keyboard_key_down(pressed, eadk_key_ok)) {
      sHeldArrow = NavKey::None;
      return NavKey::Ok;
    }
    if (eadk_keyboard_key_down(pressed, eadk_key_exe)) {
      sHeldArrow = NavKey::None;
      return NavKey::Exe;
    }
    if (eadk_keyboard_key_down(pressed, eadk_key_back)) {
      sHeldArrow = NavKey::None;
      return NavKey::Back;
    }
    if (eadk_keyboard_key_down(pressed, eadk_key_backspace)) {
      sHeldArrow = NavKey::None;
      return NavKey::Clear;
    }

    // Check newly pressed arrow keys
    uint64_t now = eadk_timing_millis();
    NavKey newlyPressedArrow = arrowFromState(pressed);
    if (newlyPressedArrow != NavKey::None) {
      sHeldArrow = newlyPressedArrow;
      sHeldStartMs = now;
      sLastRepeatMs = now;
      return newlyPressedArrow;
    }

    // Handle smooth auto-repeat while an arrow key is held down
    NavKey currentlyHeldArrow = arrowFromState(cur);
    if (currentlyHeldArrow != NavKey::None &&
        currentlyHeldArrow == sHeldArrow) {
      if (now - sHeldStartMs >= kRepeatDelayMs &&
          now - sLastRepeatMs >= kRepeatIntervalMs) {
        sLastRepeatMs = now;
        return currentlyHeldArrow;
      }
    } else {
      sHeldArrow = NavKey::None;
    }

    eadk_timing_msleep(kPollMs);
  }
}

eadk_event_t waitForEvent() {
  int32_t timeout = -1;
  return eadk_event_get(&timeout);
}

bool isConfirmEvent(eadk_event_t ev) {
  return ev == eadk_event_ok || ev == eadk_event_exe;
}

char eventToChar(eadk_event_t ev) {
  switch (ev) {
    // Lowercase letters (note: EADK enum has non-contiguous values)
    case eadk_event_lower_a: return 'a';
    case eadk_event_lower_b: return 'b';
    case eadk_event_lower_c: return 'c';
    case eadk_event_lower_d: return 'd';
    case eadk_event_lower_e: return 'e';
    case eadk_event_lower_f: return 'f';
    case eadk_event_lower_g: return 'g';
    case eadk_event_lower_h: return 'h';
    case eadk_event_lower_i: return 'i';
    case eadk_event_lower_j: return 'j';
    case eadk_event_lower_k: return 'k';
    case eadk_event_lower_l: return 'l';
    case eadk_event_lower_m: return 'm';
    case eadk_event_lower_n: return 'n';
    case eadk_event_lower_o: return 'o';
    case eadk_event_lower_p: return 'p';
    case eadk_event_lower_q: return 'q';
    case eadk_event_lower_r: return 'r';
    case eadk_event_lower_s: return 's';
    case eadk_event_lower_t: return 't';
    case eadk_event_lower_u: return 'u';
    case eadk_event_lower_v: return 'v';
    case eadk_event_lower_w: return 'w';
    case eadk_event_lower_x: return 'x';
    case eadk_event_lower_y: return 'y';
    case eadk_event_lower_z: return 'z';

    // Uppercase letters
    case eadk_event_upper_a: return 'A';
    case eadk_event_upper_b: return 'B';
    case eadk_event_upper_c: return 'C';
    case eadk_event_upper_d: return 'D';
    case eadk_event_upper_e: return 'E';
    case eadk_event_upper_f: return 'F';
    case eadk_event_upper_g: return 'G';
    case eadk_event_upper_h: return 'H';
    case eadk_event_upper_i: return 'I';
    case eadk_event_upper_j: return 'J';
    case eadk_event_upper_k: return 'K';
    case eadk_event_upper_l: return 'L';
    case eadk_event_upper_m: return 'M';
    case eadk_event_upper_n: return 'N';
    case eadk_event_upper_o: return 'O';
    case eadk_event_upper_p: return 'P';
    case eadk_event_upper_q: return 'Q';
    case eadk_event_upper_r: return 'R';
    case eadk_event_upper_s: return 'S';
    case eadk_event_upper_t: return 'T';
    case eadk_event_upper_u: return 'U';
    case eadk_event_upper_v: return 'V';
    case eadk_event_upper_w: return 'W';
    case eadk_event_upper_x: return 'X';
    case eadk_event_upper_y: return 'Y';
    case eadk_event_upper_z: return 'Z';

    // Digits & common punctuation
    case eadk_event_zero:       return '0';
    case eadk_event_one:        return '1';
    case eadk_event_two:        return '2';
    case eadk_event_three:      return '3';
    case eadk_event_four:       return '4';
    case eadk_event_five:       return '5';
    case eadk_event_six:        return '6';
    case eadk_event_seven:      return '7';
    case eadk_event_eight:      return '8';
    case eadk_event_nine:       return '9';
    case eadk_event_space:      return ' ';
    case eadk_event_minus:      return '-';
    case eadk_event_underscore: return '_';
    case eadk_event_dot:        return '.';
    default:                    return '\0';
  }
}

bool showConfirmModal(const char* title, const char* line1, const char* line2,
                      eadk_color_t accentColor) {
  const uint16_t boxW = 248;
  const uint16_t boxH = 114;
  const uint16_t boxX = (kScreenW - boxW) / 2;
  const uint16_t boxY = (kScreenH - boxH) / 2;

  eadk_display_wait_for_vblank();
  drawCard(boxX, boxY, boxW, boxH, Color::kHeaderBg, accentColor);
  drawRectOutline(boxX, boxY, boxW, boxH, accentColor, 2);

  drawCenteredText(title, static_cast<uint16_t>(boxY + 12), true,
                   Color::kTextPrimary, Color::kHeaderBg);
  if (line1 != nullptr) {
    drawCenteredText(line1, static_cast<uint16_t>(boxY + 40), false,
                     Color::kTextSecondary, Color::kHeaderBg);
  }
  if (line2 != nullptr) {
    drawCenteredText(line2, static_cast<uint16_t>(boxY + 56), false,
                     Color::kTextMuted, Color::kHeaderBg);
  }

  auto drawButtons = [&](bool yesSelected) {
    drawButton(static_cast<uint16_t>(boxX + 18),
               static_cast<uint16_t>(boxY + 78), 98, 24, "Back: No",
               !yesSelected, Color::kCardBorder, Color::kCardBg);
    drawButton(static_cast<uint16_t>(boxX + 132),
               static_cast<uint16_t>(boxY + 78), 98, 24, "OK: Yes",
               yesSelected, accentColor, Color::kCardBg);
  };

  bool yesSelected = true;
  drawButtons(yesSelected);

  while (true) {
    NavKey key = waitForNavKey();
    if (key == NavKey::Left || key == NavKey::Right) {
      yesSelected = !yesSelected;
      drawButtons(yesSelected);
    } else if (isConfirmKey(key)) {
      return yesSelected;
    } else if (key == NavKey::Back) {
      return false;
    }
  }
}

bool showExitWarningModal() {
  const uint16_t boxW = 264;
  const uint16_t boxH = 122;
  const uint16_t boxX = (kScreenW - boxW) / 2;
  const uint16_t boxY = (kScreenH - boxH) / 2;

  eadk_display_wait_for_vblank();
  drawCard(boxX, boxY, boxW, boxH, Color::kHeaderBg, Color::kImposter);
  drawRectOutline(boxX, boxY, boxW, boxH, Color::kImposter, 2);

  drawCenteredText("CLOSE APP?", static_cast<uint16_t>(boxY + 12), true,
                   Color::kImposter, Color::kHeaderBg);
  drawCenteredText("Press Home again", static_cast<uint16_t>(boxY + 40), false,
                   Color::kTextPrimary, Color::kHeaderBg);
  drawCenteredText("to exit Imposter.", static_cast<uint16_t>(boxY + 56),
                   false, Color::kTextSecondary, Color::kHeaderBg);

  drawButton(static_cast<uint16_t>(boxX + 24),
             static_cast<uint16_t>(boxY + 82),
             static_cast<uint16_t>(boxW - 48), 26, "OK / Back: Continue", true,
             Color::kAccentBlue, Color::kCardBg);

  // Wait until Home is completely released and debounced so holding or
  // switch bounce on the first press can never trigger the second press.
  uint8_t cleanSamples = 0;
  while (cleanSamples < 4) {
    if (eadk_keyboard_key_down(eadk_keyboard_scan(), eadk_key_home)) {
      cleanSamples = 0;
    } else {
      cleanSamples++;
    }
    eadk_timing_msleep(kPollMs);
  }
  syncKeyboardState();

  while (true) {
    NavKey key = waitForNavKey();
    if (key == NavKey::Home) {
      return true;
    } else if (isConfirmKey(key) || key == NavKey::Back) {
      return false;
    }
  }
}

}  // namespace UI
