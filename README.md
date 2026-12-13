# Imposter — NumWorks Edition

A standalone native C++ external application (`.nwa`) for the **NumWorks N0120** running **Epsilon 23.2.6** that brings the pass-and-play social deduction party game **Imposter** to your calculator.

## Features
- **Pre-Game Setup**:
  - **3 to 12 players** (numbered `Player 1..N` by default, with optional custom name editing via the calculator keypad)
  - **1 to 3 imposters** (automatically bounded by total player count)
  - **Category selector** (specific category or `All (Random)` with anti-repeat word history)
  - **Imposter Hints** toggle (`ON` / `OFF`)
  - **Imposters Know Each Other** toggle (`OFF` / `ON`, active when 2+ imposters are selected)
- **Pass-and-Play Privacy Loop**:
  - Privacy handoff screen before each player's turn
  - Role reveal screen (Crewmates see Category + Secret Word; Imposters see Category, optional Hint, and optional fellow Imposter names)
  - Hide & Pass confirmation screen between players so previous roles are never exposed
- **Round Start & Reveal**:
  - Randomly picks and announces who starts (`<Player> starts!`)
  - Protected `Reveal Imposter(s)` button leading to the End-of-Round Reveal screen with quick **Play Again** or **Main Setup**

## Project Structure
```
Imposter - Numworks Edition/
├── Makefile             # Builds build/imposter.nwa using arm-none-eabi-g++ and nwlink
├── assets/
│   └── icon.png         # 55x56 PNG home-screen icon (converted to .rodata.eadk_app_icon)
├── src/
│   ├── game_data.h      # Data-driven categories, secret words, and imposter hints
│   ├── ui.h             # RGB565 theme palette, drawing primitives, keypad helpers
│   ├── ui.cpp
│   └── main.cpp         # App metadata, game state machine, and all screens
└── build/
    └── imposter.nwa     # Compiled native NumWorks external application
```

## Customizing Categories, Words, and Hints
All game content lives in `src/game_data.h`:

1. **Add a word to an existing category**:
   Add a line to any `kWords_*` array:
   ```cpp
   {"Secret Word", "Subtle hint for the imposter"},
   ```
2. **Add a new category**:
   Define a new `static constexpr WordEntry kWords_MyCategory[] = { ... };` array and register it in `kCategories[]`:
   ```cpp
   IMPOSTER_CATEGORY("My Category", kWords_MyCategory),
   ```
3. **Rebuild and re-upload**:
   Run `make` (or `make run` to flash over USB).

## Build & Upload Instructions (Epsilon 23.2.6 / N0120)

### Prerequisites
- ARM GNU Toolchain (`arm-none-eabi-g++`)
- Node.js + `nwlink` (`npm install -g nwlink`)

### 1. Build the `.nwa` binary
```bash
make
```
This compiles `src/main.cpp` and `src/ui.cpp`, converts `assets/icon.png` into an ELF icon object via `nwlink png-icon-o`, and outputs `build/imposter.nwa`.

To also verify linking against the N0120 flash/RAM layout:
```bash
make verify
```

### 2. Install onto your NumWorks N0120

**Option A: Direct USB install via `nwlink` (Recommended)**
1. Connect your NumWorks N0120 to your Mac via USB-C.
2. Run:
   ```bash
   make run
   ```
   (Equivalent to `nwlink install-nwa build/imposter.nwa`.)
3. The **Imposter** app and icon will appear on your calculator's Home screen alongside your existing apps.

**Option B: Browser / WebDFU (`my.numworks.com/apps`)**
1. Open [https://my.numworks.com/apps](https://my.numworks.com/apps) in Chrome/Edge.
2. Connect your NumWorks N0120 via USB and upload `build/imposter.nwa`.

## Controls
- **Arrow Keys**: Navigate menus and adjust settings
- **OK / EXE**: Confirm / Reveal / Start
- **Alpha / Shift+Alpha** (in Name Editor): Type custom player names (`Backspace` deletes, `Clear` wipes)
- **Back**: Return to previous screen (or exit cleanly from Setup back to the NumWorks Home screen)
