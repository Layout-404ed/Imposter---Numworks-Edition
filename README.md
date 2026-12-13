# Imposter — NumWorks Edition

A pass-and-play social deduction party game for the **NumWorks N0120** calculator (Verified works on N0120, Epsilon 23.2.6 and 26.4.2, should work on other versions as well).

> **Note:** This project was created with some help from AI. This repository will probably not be receiving updates as this was a one-time project—if you need anything, feel free to reach out to me.

## How to Play
1. **Setup**: Choose the number of players (**3–12**), number of imposters (**1–3**, bounded by player count), a category (or **All (Random)**), whether **Imposter Hints** are enabled, whether multiple imposters **Know Each Other**, and optionally customize player names.
2. **Pass & Reveal**: Pass the calculator around. Each player presses **OK** to privately view their role:
   - **Crewmates** see the **Category** and the **Secret Word**.
   - **Imposters** see the **Category** and (if enabled) a subtle **Hint**.
3. **Discuss & Reveal**: Once everyone has seen their role, the calculator announces who speaks first (`<Player> starts!`). When your group is ready, press **OK** on **Reveal Imposter(s)** to see who the imposter(s) were and what the secret word was.

## Controls
- **Arrow Keys**: Navigate menus and adjust settings
- **OK / EXE**: Confirm / Advance / Select
- **Alpha / Shift+Alpha** (Name Editor): Type custom player names (`Backspace` deletes, `Clear` wipes)
- **Back**: Go back / Abort round (with confirmation)
- **Home**: Exit to the NumWorks Home menu

## Installing on Your Calculator
**Option A — Browser (No setup required):**
1. Download the `imposter.nwa` from releases
2. Open [my.numworks.com/apps](https://my.numworks.com/apps) in Chrome or Edge.
3. Connect your NumWorks N0120 via USB and upload `imposter.nwa`.

**Option B — Command Line (`nwlink`):**
1. Download the `imposter.nwa` from releases or the source code
2. Connect your NumWorks N0120 via USB.
3. Run:
  (source code)
   ```bash
   nwlink install-nwa build/imposter.nwa
   ```
   (release)
   ```bash
   nwlink install-nwa [path to release]/imposter.nwa
   ```
   *(Or `make run` if building from source.)*

## Customizing Words & Categories
To add or edit categories, secret words, or hints:
1. Edit [`src/game_data.h`](src/game_data.h) (comments inside the file show the exact format).
2. Rebuild and install (requires `arm-none-eabi-g++` and `nwlink`):
   ```bash
   make run
   ```

## License
Licensed under the [MIT License](LICENSE).
