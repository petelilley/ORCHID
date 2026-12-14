#include <orchid/modes/common_controller_mode.h>
#include <orchid/graphics/graphics.h>

#include <keypadc.h>

static uint8_t s_axis_intensity = 0;

void orchid_process_controller_axis_intensity(void) {
  bool intensity1 = kb_IsDown(kb_KeyYequ);
  bool intensity2 = kb_IsDown(kb_KeyWindow);
  bool intensity3 = kb_IsDown(kb_KeyZoom);
  bool intensity4 = kb_IsDown(kb_KeyTrace);
  bool intensity5 = kb_IsDown(kb_KeyGraph);

  bool single_intensity_key_pressed = ((uint8_t)intensity1 + (uint8_t)intensity2 + (uint8_t)intensity3 +
                                       (uint8_t)intensity4 + (uint8_t)intensity5) == 1;

  if (single_intensity_key_pressed) {
    uint8_t last_axis_intensity = s_axis_intensity;
    if (intensity1) {
      s_axis_intensity = 1;
    } else if (intensity2) {
      s_axis_intensity = 2;
    } else if (intensity3) {
      s_axis_intensity = 3;
    } else if (intensity4) {
      s_axis_intensity = 4;
    } else if (intensity5) {
      s_axis_intensity = 5;
    }

    if (last_axis_intensity != s_axis_intensity) {
      orchid_graphics_controller_screen_update_axis_intensity(s_axis_intensity);
    }
  }
}

uint8_t orchid_get_controller_axis_intensity(void) {
  return s_axis_intensity;
}

