//TODO: Fix Building Issue

#include "app.h"

static const Category* ALL_CATEGORIES[] = {
    &CATEGORY_FOOD,
    &CATEGORY_ANIMALS,
    &CATEGORY_LOCATIONS
};
static const int TOTAL_CATEGORIES = 3;

extern "C" {
    void extapp_main(void) {
        extapp_pushRectUniform(0, 0, 320, 240, COLOR_BG_DARK);
        
        extapp_drawTextLarge("IMPOSTOR GAME", 80, 20, COLOR_WHITE, COLOR_BG_DARK, false);
        extapp_drawTextSmall("Press BACK to exit", 90, 100, COLOR_ACCENT, COLOR_BG_DARK, false);

        while (true) {
            uint64_t key = extapp_getKeyState();
            
            if (key & EXTAPP_KEY_BACK) {
                break;
            }
            
            extapp_msleep(20);
        }
    }
}