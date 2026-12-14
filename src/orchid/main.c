#include <orchid/hid/hid.h>
#include <orchid/graphics/graphics.h>

#include <orchid/modes/menu_mode.h>
#include <orchid/modes/keyboard_mouse_mode.h>
#include <orchid/modes/dualshock4_controller_mode.h>
#include <orchid/modes/xboxone_controller_mode.h>
#include <orchid/modes/buttons_board_mode.h>

#include <keypadc.h>
#include <sys/timers.h>

#include <stdbool.h>
#include <stdlib.h>

int main(void) {
  kb_EnableOnLatch();
  kb_ClearOnLatch();

  orchid_graphics_init();
  atexit(orchid_graphics_deinit);

  orchid_graphics_draw_menu_screen();
  bool is_device_selected = false;
  orchid_device_type_t device_type = ORCHID_MOUSE;

  uint8_t last_kb_Data[8] = {0xFF};
  while (true) {
    kb_Scan();

    if (kb_On)
      break;

    bool were_keys_changed = false;
    for (uint8_t i = 0; i < 8; i++) {
      if (last_kb_Data[i] != kb_Data[i]) {
        were_keys_changed = true;
      }
      last_kb_Data[i] = kb_Data[i];
    }

    if (is_device_selected) {
      orchid_hid_handle_events();

      switch (device_type) {
        case ORCHID_KEYBOARD:
        case ORCHID_MOUSE:
          orchid_process_keyboard_mouse_mode(were_keys_changed, &device_type);
          break;
        case ORCHID_DUALSHOCK4_CONTROLLER:
          orchid_process_dualshock4_controller_mode(were_keys_changed);
          break;
        case ORCHID_XBOXONE_CONTROLLER:
          orchid_process_xboxone_controller_mode(were_keys_changed);
          break;
        case ORCHID_BUTTONS_BOARD:
          orchid_process_buttons_board_mode(were_keys_changed);
          break;
      }
    } else {
      is_device_selected = orchid_process_menu_mode(were_keys_changed, &device_type);
    }

    usleep(10000);  // 10ms
  }

  return 0;
}

