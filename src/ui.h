#ifndef IMPOSTER_UI_H
#define IMPOSTER_UI_H

#include <stddef.h>
#include <stdint.h>

extern "C" {
#include <eadk.h>
}

namespace UI {

// Convert 8-bit RGB to NumWorks RGB565
constexpr eadk_color_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<eadk_color_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) |
                                   (b >> 3));
}

// Font metrics for NumWorks Epsilon built-in fonts
static constexpr uint16_t kLargeCharW = 10;
static constexpr uint16_t kLargeCharH = 18;
static constexpr uint16_t kSmallCharW = 7;
static constexpr uint16_t kSmallCharH = 14;

static constexpr uint16_t kScreenW = EADK_SCREEN_WIDTH;   // 320
static constexpr uint16_t kScreenH = EADK_SCREEN_HEIGHT;  // 240
static constexpr uint16_t kHeaderH = 34;
static constexpr uint16_t kFooterH = 22;

// Color Palette (dark navy theme matching assets/icon.png)
namespace Color {
static constexpr eadk_color_t kBg           = rgb565(10, 14, 28);
static constexpr eadk_color_t kHeaderBg     = rgb565(15, 21, 42);
static constexpr eadk_color_t kFooterBg     = rgb565(15, 21, 42);
static constexpr eadk_color_t kCardBg       = rgb565(20, 28, 54);
static constexpr eadk_color_t kCardBorder   = rgb565(46, 62, 108);
static constexpr eadk_color_t kSelectedBg   = rgb565(30, 48, 106);

static constexpr eadk_color_t kAccentBlue   = rgb565(64, 112, 255);
static constexpr eadk_color_t kAccentCyan   = rgb565(56, 189, 248);

static constexpr eadk_color_t kCrewmate     = rgb565(34, 211, 138);
static constexpr eadk_color_t kCrewmateBg   = rgb565(14, 48, 42);

static constexpr eadk_color_t kImposter     = rgb565(244, 63, 84);
static constexpr eadk_color_t kImposterBg   = rgb565(58, 18, 30);

static constexpr eadk_color_t kAmber        = rgb565(251, 184, 48);
static constexpr eadk_color_t kAmberBg      = rgb565(54, 40, 16);

static constexpr eadk_color_t kTextPrimary  = rgb565(248, 250, 255);
static constexpr eadk_color_t kTextSecondary= rgb565(168, 180, 214);
static constexpr eadk_color_t kTextMuted    = rgb565(108, 122, 162);
}  // namespace Color

// Basic primitives
void fillScreen(eadk_color_t color = Color::kBg);
void fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
              eadk_color_t color);
void drawRectOutline(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                     eadk_color_t color, uint16_t thickness = 1);
void drawCard(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
              eadk_color_t fillColor = Color::kCardBg,
              eadk_color_t borderColor = Color::kCardBorder);

// Chrome elements
void drawHeader(const char* title, const char* rightBadge = nullptr,
                eadk_color_t accentColor = Color::kAccentBlue);
void drawFooter(const char* hintText);
void drawButton(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                const char* label, bool selected,
                eadk_color_t activeColor = Color::kAccentBlue,
                eadk_color_t inactiveColor = Color::kCardBg);

// Text helpers
uint16_t textWidth(const char* text, bool largeFont);
void drawText(const char* text, uint16_t x, uint16_t y, bool largeFont,
              eadk_color_t fg, eadk_color_t bg);
void drawCenteredText(const char* text, uint16_t y, bool largeFont,
                      eadk_color_t fg, eadk_color_t bg);
void drawCenteredTextInRect(const char* text, eadk_rect_t rect, bool largeFont,
                            eadk_color_t fg, eadk_color_t bg);
void drawRightText(const char* text, uint16_t rightX, uint16_t y,
                   bool largeFont, eadk_color_t fg, eadk_color_t bg);

// Draws word-wrapped centered text inside [centerX - maxWidth/2, ...].
// Returns the Y coordinate just below the last drawn line.
uint16_t drawWrappedCenteredText(const char* text, uint16_t centerX,
                                 uint16_t startY, uint16_t maxWidth,
                                 uint16_t lineHeight, bool largeFont,
                                 eadk_color_t fg, eadk_color_t bg,
                                 uint8_t maxLines = 3);

// Input helpers
enum class NavKey {
  None,
  Up,
  Down,
  Left,
  Right,
  Ok,
  Exe,
  Back,
  Clear,
  Home,
  Power,
};

// Reliable hardware-matrix keypad polling (rising-edge + arrow auto-repeat)
NavKey waitForNavKey();
void syncKeyboardState();
void waitForKeysReleased();
bool isConfirmKey(NavKey key);
bool isExitKey(NavKey key);

// Event-based input (used for Alpha/Shift text entry in Name Editor)
eadk_event_t waitForEvent();
bool isConfirmEvent(eadk_event_t ev);
char eventToChar(eadk_event_t ev);

// Confirmation modal overlay (returns true on OK/EXE, false on Back)
bool showConfirmModal(const char* title, const char* line1,
                      const char* line2 = nullptr,
                      eadk_color_t accentColor = Color::kAccentBlue);

// Exit warning overlay triggered by Home or Power button.
// Returns true if user presses Home/Power again to close, false on OK/Back.
bool showExitWarningModal();

}  // namespace UI

#endif  // IMPOSTER_UI_H
