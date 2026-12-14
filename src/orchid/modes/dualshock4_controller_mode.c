#include <orchid/modes/dualshock4_controller_mode.h>
#include <orchid/modes/common_controller_mode.h>
#include <orchid/hid/hid.h>
#include <orchid/hid/dualshock4_hid_report_descriptor.h>

#include <stdint.h>

#define STICK_CENTER 0x80
#define STICK_MAX_DEFLECTION 127
#define TRIGGER_MAX 255

static uint8_t s_report_counter = 0;

static uint8_t stick_value(int8_t direction, uint8_t intensity_percent) {
  int16_t deflection = (int16_t)(STICK_MAX_DEFLECTION * intensity_percent / 100);
  return (uint8_t)(STICK_CENTER + direction * deflection);
}

static uint8_t trigger_value(bool pressed, uint8_t intensity_percent) {
  return pressed ? (uint8_t)(TRIGGER_MAX * intensity_percent / 100) : 0;
}

static uint8_t hat_value(int8_t x, int8_t y) {
  // Indexed by [y + 1][x + 1].
  static const uint8_t hats[3][3] = {
      {ORCHID_DS4_HAT_UP_LEFT, ORCHID_DS4_HAT_UP, ORCHID_DS4_HAT_UP_RIGHT},
      {ORCHID_DS4_HAT_LEFT, ORCHID_DS4_HAT_NONE, ORCHID_DS4_HAT_RIGHT},
      {ORCHID_DS4_HAT_DOWN_LEFT, ORCHID_DS4_HAT_DOWN, ORCHID_DS4_HAT_DOWN_RIGHT},
  };
  return hats[y + 1][x + 1];
}

static void build_report(const orchid_controller_state_t* state, orchid_dualshock4_hid_report_t* report) {
  uint8_t* data = (uint8_t*)report;
  uint8_t intensity = orchid_get_controller_axis_intensity_percent();

  data[0] = ORCHID_DUALSHOCK4_HID_REPORT_DESCRIPTOR_ID;

  data[ORCHID_DS4_OFFSET_LEFT_STICK_X] = stick_value(state->left_stick_x, intensity);
  data[ORCHID_DS4_OFFSET_LEFT_STICK_Y] = stick_value(state->left_stick_y, intensity);
  data[ORCHID_DS4_OFFSET_RIGHT_STICK_X] = stick_value(state->right_stick_x, intensity);
  data[ORCHID_DS4_OFFSET_RIGHT_STICK_Y] = stick_value(state->right_stick_y, intensity);

  uint8_t buttons0 = hat_value(state->dpad_x, state->dpad_y);
  if (state->face_west) buttons0 |= ORCHID_DS4_BUTTONS0_SQUARE;
  if (state->face_south) buttons0 |= ORCHID_DS4_BUTTONS0_CROSS;
  if (state->face_east) buttons0 |= ORCHID_DS4_BUTTONS0_CIRCLE;
  if (state->face_north) buttons0 |= ORCHID_DS4_BUTTONS0_TRIANGLE;
  data[ORCHID_DS4_OFFSET_BUTTONS0] = buttons0;

  uint8_t buttons1 = 0;
  if (state->left_bumper) buttons1 |= ORCHID_DS4_BUTTONS1_L1;
  if (state->right_bumper) buttons1 |= ORCHID_DS4_BUTTONS1_R1;
  if (state->left_trigger) buttons1 |= ORCHID_DS4_BUTTONS1_L2;
  if (state->right_trigger) buttons1 |= ORCHID_DS4_BUTTONS1_R2;
  if (state->select) buttons1 |= ORCHID_DS4_BUTTONS1_SHARE;
  if (state->start) buttons1 |= ORCHID_DS4_BUTTONS1_OPTIONS;
  if (state->left_stick_click) buttons1 |= ORCHID_DS4_BUTTONS1_L3;
  if (state->right_stick_click) buttons1 |= ORCHID_DS4_BUTTONS1_R3;
  data[ORCHID_DS4_OFFSET_BUTTONS1] = buttons1;

  uint8_t buttons2 = (uint8_t)(s_report_counter << ORCHID_DS4_BUTTONS2_COUNTER_SHIFT);
  if (state->home) buttons2 |= ORCHID_DS4_BUTTONS2_PS;
  if (state->touchpad) buttons2 |= ORCHID_DS4_BUTTONS2_TOUCHPAD;
  data[ORCHID_DS4_OFFSET_BUTTONS2] = buttons2;
  s_report_counter = (uint8_t)((s_report_counter + 1) & 0x3F);  // 6-bit counter

  data[ORCHID_DS4_OFFSET_LEFT_TRIGGER] = trigger_value(state->left_trigger, intensity);
  data[ORCHID_DS4_OFFSET_RIGHT_TRIGGER] = trigger_value(state->right_trigger, intensity);

  // Cable connected, battery full.
  data[ORCHID_DS4_OFFSET_STATUS] = 0x10 | 0x0B;

  // One touch report, with neither finger touching.
  data[ORCHID_DS4_OFFSET_TOUCH_REPORT_COUNT] = 1;
  data[ORCHID_DS4_OFFSET_TOUCH_POINT1] = 0x80;
  data[ORCHID_DS4_OFFSET_TOUCH_POINT2] = 0x80;
}

void orchid_process_dualshock4_controller_mode(bool were_keys_changed) {
  (void)were_keys_changed;

  orchid_process_controller_axis_intensity();

  orchid_controller_state_t state = {0};
  orchid_read_controller_state(&state);

  orchid_dualshock4_hid_report_t report = {0};
  build_report(&state, &report);

  // Sent every loop, like a real controller, rather than only on changes.
  orchid_hid_send_dualshock4_controller_input(&report);
}
