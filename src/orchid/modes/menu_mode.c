#include <orchid/modes/menu_mode.h>
#include <orchid/hid/hid.h>
#include <orchid/graphics/graphics.h>
#include <orchid/fatal_error.h>
#include <keypadc.h>
#include <stdlib.h>

bool orchid_process_menu_mode(bool were_keys_changed, orchid_device_type_t* device_type) {
  if (!were_keys_changed)
    return false;

  bool is_selected = false;

  // ORCHID_KEYBOARD is excluded because it can be switched to from within ORCHID_MOUSE mode
  bool up = kb_IsDown(kb_KeyUp) && *device_type > ORCHID_MOUSE;
  bool down = kb_IsDown(kb_KeyDown) && *device_type < ORCHID_BUTTONS_BOARD;
  if (up != down) {
    orchid_device_type_t last_device_type = *device_type;
    if (up)
      (*device_type)--;
    if (down)
      (*device_type)++;

    orchid_graphics_menu_screen_update_selection(last_device_type, *device_type);
  }

  bool enter = kb_IsDown(kb_KeyEnter);

  bool option1 = kb_IsDown(kb_Key1);
  bool option2 = kb_IsDown(kb_Key2);
  bool option3 = kb_IsDown(kb_Key3);
  bool option4 = kb_IsDown(kb_Key4);

  bool single_option_key_pressed =
      ((uint8_t)option1 + (uint8_t)option2 + (uint8_t)option3 + (uint8_t)option4) == 1;
  if (single_option_key_pressed) {
    if (option1) {
      *device_type = ORCHID_MOUSE;
    } else if (option2) {
      *device_type = ORCHID_DUALSHOCK4_CONTROLLER;
    } else if (option3) {
      *device_type = ORCHID_XBOXONE_CONTROLLER;
    } else if (option4) {
      *device_type = ORCHID_BUTTONS_BOARD;
    }
    enter = true;
  }

  if (enter) {
    orchid_hid_init(*device_type);
    atexit(orchid_hid_deinit);

    is_selected = true;

    if (*device_type == ORCHID_KEYBOARD) {
      *device_type = ORCHID_MOUSE;
    }

    switch (*device_type) {
      case ORCHID_MOUSE:
        orchid_graphics_draw_mouse_screen();
        break;
      case ORCHID_DUALSHOCK4_CONTROLLER:
        orchid_graphics_draw_dualshock4_controller_screen();
        break;
      case ORCHID_XBOXONE_CONTROLLER:
        orchid_graphics_draw_xboxone_controller_screen();
        break;
      case ORCHID_BUTTONS_BOARD:
        orchid_graphics_draw_buttons_board_screen();
        break;
      default:
        ORCHID_UNREACHABLE();
    }
  }

  return is_selected;
}

