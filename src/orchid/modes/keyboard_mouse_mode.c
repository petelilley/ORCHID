#include <orchid/modes/keyboard_mouse_mode.h>
#include <orchid/modes/keyboard_mode.h>
#include <orchid/modes/mouse_mode.h>
#include <orchid/hid/hid.h>
#include <orchid/graphics/graphics.h>
#include <keypadc.h>

static void swap_devices(orchid_device_type_t* device_type) {
  orchid_hid_deinit();

  if (*device_type == ORCHID_KEYBOARD) {
    *device_type = ORCHID_MOUSE;
    orchid_graphics_draw_mouse_screen();
  } else {
    *device_type = ORCHID_KEYBOARD;
    orchid_graphics_draw_keyboard_screen();
  }

  orchid_hid_init(*device_type);
}

void orchid_process_keyboard_mouse_mode(bool were_keys_changed, orchid_device_type_t* device_type) {
  switch (*device_type) {
    case ORCHID_MOUSE:
      orchid_process_mouse_mode(were_keys_changed);
      break;
    case ORCHID_KEYBOARD:
      orchid_process_keyboard_mode(were_keys_changed);
      break;
    default:
      return;
  }

  if (were_keys_changed) {
    static bool was_should_swap_devices = false;
    bool should_swap_devices = kb_IsDown(kb_KeyYequ);

    if (should_swap_devices && !was_should_swap_devices) {
      swap_devices(device_type);
    }
    was_should_swap_devices = should_swap_devices;
  }
}

