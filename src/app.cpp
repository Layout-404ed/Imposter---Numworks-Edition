#include <eadk.h>
#include <stdint.h>

extern "C" {

const char eadk_app_name[] __attribute__((section(".rodata"))) = "Impostor";
const uint32_t eadk_api_level __attribute__((section(".rodata"))) = 0;

void eadk_main(void) {
    eadk_rect_t full_screen = {0, 0, 320, 240};
    eadk_display_push_rect_uniform(full_screen, (eadk_color_t)0x0000);

    while (true) {
        eadk_keyboard_state_t key = eadk_keyboard_scan();
        if (eadk_keyboard_key_down(key, eadk_key_back)) {
            break;
        }
        eadk_timing_msleep(20);
    }
}

}