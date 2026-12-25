# <img src="assets/icon.png" alt="Imposter icon" width="32" align="center"> Imposter — NumWorks Edition

A pass-and-play social deduction party game for the **NumWorks N0120** calculator (verified on N0120 running Epsilon 23.2.6 and 26.4.2; should work on other versions as well).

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
- **Alpha / Shift+Alpha** (Name Editor): Type custom player names (`Backspace` deletes, `Clear` wipes; `Backspace` on the Player Names list resets all names to default)
- **Back**: Go back / Abort round (with confirmation) / Exit from Setup
- **Home**: Opens an exit warning (press **Home** again to close, **OK**/**Back** to keep playing)

## Installing on Your Calculator

**Option A — Command Line (`nwlink`, supports external JSON word packs):**

1. Connect your NumWorks N0120 via USB.
2. Install with a word pack (no recompiling needed to swap packs):

   ```bash
   # Standard pack (23 categories, 1,606 words)
   nwlink install-nwa -d assets/words_standard.json build/imposter-json.nwa

   # Family pack (4 categories, 240 words)
   nwlink install-nwa -d assets/words_family.json build/imposter-json.nwa

   # Standalone (uses built-in 8 categories / 144 words)
   nwlink install-nwa build/imposter.nwa
   ```
   *(If building from source with `make`, you can also run `make run`, `make run-family`, `make run-builtin`, or `make run DATA_FILE=my_words.json`.)*

**Option B — Browser (`my.numworks.com/apps`, no CLI needed):**

1. Open [my.numworks.com/apps](https://my.numworks.com/apps) in Chrome or Edge and connect your NumWorks N0120 via USB.
2. Choose which `.nwa` to upload:
   - **`build/imposter-json.nwa`** — prompts you in the browser to attach `assets/words_standard.json`, `assets/words_family.json`, or your own custom JSON pack.
   - **`build/imposter.nwa`** — installs standalone with the built-in 8 categories / 144 words (no extra file required).
3. If using `build/imposter-json.nwa`, select your external JSON word pack when prompted.

## Customizing Words & Categories

**Without recompiling (JSON pack — recommended):**

1. Edit [`assets/words_standard.json`](assets/words_standard.json), [`assets/words_family.json`](assets/words_family.json), or create your own JSON file using this structure:

   ```json
   {
     "categories": {
       "my_category": {
         "name": "My Category",
         "words": [
           { "word": "Pizza", "hint": "Friday" },
           { "word": "Sushi", "hint": "Cold" }
         ]
       }
     }
   }
   ```

2. Flash it directly onto your calculator with `nwlink install-nwa -d path/to/your_words.json build/imposter-json.nwa` (or upload `build/imposter-json.nwa` + your JSON at [my.numworks.com/apps](https://my.numworks.com/apps)).

*(You can also edit the built-in fallback list in [`src/game_data.h`](src/game_data.h) and rebuild with `make`.)*

## Preview

<p align="center">
  <img src="assets/image.jpg" alt="Imposter running on a NumWorks N0120 calculator" width="420">
</p>

## License

Licensed under the [MIT License](LICENSE).
