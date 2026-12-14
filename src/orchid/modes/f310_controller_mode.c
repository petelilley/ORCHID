#include <orchid/modes/f310_controller_mode.h>
#include <orchid/modes/common_controller_mode.h>
#include <orchid/hid/hid.h>
#include <orchid/hid/f310_hid_report_descriptor.h>

#include <stdint.h>

static uint8_t stick_value(int8_t direction, uint8_t intensity_percent) {
  int16_t deflection = (int16_t)(ORCHID_F310_STICK_MAX_DEFLECTION * intensity_percent / 100);
  return (uint8_t)(ORCHID_F310_STICK_CENTER + direction * deflection);
}

static uint8_t hat_value(int8_t x, int8_t y) {
  // Indexed by [y + 1][x + 1].
  static const uint8_t hats[3][3] = {
      {ORCHID_F310_HAT_UP_LEFT, ORCHID_F310_HAT_UP, ORCHID_F310_HAT_UP_RIGHT},
      {ORCHID_F310_HAT_LEFT, ORCHID_F310_HAT_NONE, ORCHID_F310_HAT_RIGHT},
      {ORCHID_F310_HAT_DOWN_LEFT, ORCHID_F310_HAT_DOWN, ORCHID_F310_HAT_DOWN_RIGHT},
  };
  return hats[y + 1][x + 1];
}

static void build_report(const orchid_controller_state_t* state, orchid_f310_hid_report_t* report) {
  uint8_t* data = report->data;
  uint8_t intensity = orchid_get_controller_axis_intensity_percent();

  // Like the controller state, the report's Y axes increase downwards.
  data[ORCHID_F310_OFFSET_LEFT_STICK_X] = stick_value(state->left_stick_x, intensity);
  data[ORCHID_F310_OFFSET_LEFT_STICK_Y] = stick_value(state->left_stick_y, intensity);
  data[ORCHID_F310_OFFSET_RIGHT_STICK_X] = stick_value(state->right_stick_x, intensity);
  data[ORCHID_F310_OFFSET_RIGHT_STICK_Y] = stick_value(state->right_stick_y, intensity);

  uint8_t buttons0 = hat_value(state->dpad_x, state->dpad_y);
  if (state->face_west) buttons0 |= ORCHID_F310_BUTTONS0_X;
  if (state->face_south) buttons0 |= ORCHID_F310_BUTTONS0_A;
  if (state->face_east) buttons0 |= ORCHID_F310_BUTTONS0_B;
  if (state->face_north) buttons0 |= ORCHID_F310_BUTTONS0_Y;
  data[ORCHID_F310_OFFSET_BUTTONS0] = buttons0;

  // In DirectInput mode the triggers are buttons, so the axis intensity doesn't apply to them.
  uint8_t buttons1 = 0;
  if (state->left_bumper) buttons1 |= ORCHID_F310_BUTTONS1_LB;
  if (state->right_bumper) buttons1 |= ORCHID_F310_BUTTONS1_RB;
  if (state->left_trigger) buttons1 |= ORCHID_F310_BUTTONS1_LT;
  if (state->right_trigger) buttons1 |= ORCHID_F310_BUTTONS1_RT;
  if (state->select) buttons1 |= ORCHID_F310_BUTTONS1_BACK;
  if (state->start) buttons1 |= ORCHID_F310_BUTTONS1_START;
  if (state->left_stick_click) buttons1 |= ORCHID_F310_BUTTONS1_LS;
  if (state->right_stick_click) buttons1 |= ORCHID_F310_BUTTONS1_RS;
  data[ORCHID_F310_OFFSET_BUTTONS1] = buttons1;

  // The home (Logitech) and touchpad keys have no F310 button in DirectInput mode.
}

void orchid_process_f310_controller_mode(bool were_keys_changed) {
  (void)were_keys_changed;

  orchid_process_controller_axis_intensity();

  orchid_controller_state_t state = {0};
  orchid_read_controller_state(&state);

  orchid_f310_hid_report_t report = {0};
  build_report(&state, &report);

  // Sent every loop, like the DualShock 4.
  orchid_hid_send_f310_controller_input(&report);
}
