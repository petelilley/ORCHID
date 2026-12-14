#include <orchid/modes/mouse_mode.h>
#include <orchid/hid/hid.h>
#include <orchid/hid/mouse_hid_report_descriptor.h>
#include <orchid/graphics/graphics.h>

#include <keypadc.h>
#include <stdint.h>

#define MOUSE_SPEED_SLOW 4
#define MOUSE_SPEED_FAST 14
#define MOUSE_WHEEL_SPEED_SLOW 1
#define MOUSE_WHEEL_SPEED_FAST 3

static int8_t get_axis(bool negative, bool positive, int8_t speed) {
  if (negative == positive)
    return 0;
  return negative ? -speed : speed;
}

void orchid_process_mouse_mode(bool were_keys_changed) {
  static bool s_was_fast = false;
  static bool s_was_left = false;
  static bool s_was_right = false;
  static uint8_t s_last_buttons = 0;

  bool fast = kb_IsDown(kb_KeyZoom);
  bool left = kb_IsDown(kb_KeyTrace);
  bool right = kb_IsDown(kb_KeyGraph);

  if (were_keys_changed && (fast != s_was_fast || left != s_was_left || right != s_was_right)) {
    orchid_graphics_mouse_screen_update_controls(fast, left, right);
    s_was_fast = fast;
    s_was_left = left;
    s_was_right = right;
  }

  int8_t speed = fast ? MOUSE_SPEED_FAST : MOUSE_SPEED_SLOW;
  int8_t wheel_speed = fast ? MOUSE_WHEEL_SPEED_FAST : MOUSE_WHEEL_SPEED_SLOW;

  orchid_mouse_hid_report_t report = {0};
  report.report_id = ORCHID_MOUSE_HID_REPORT_DESCRIPTOR_ID;
  report.dx = (uint8_t)get_axis(kb_IsDown(kb_KeyLeft), kb_IsDown(kb_KeyRight), speed);
  report.dy = (uint8_t)get_axis(kb_IsDown(kb_KeyUp), kb_IsDown(kb_KeyDown), speed);
  report.wheel = (uint8_t)get_axis(kb_IsDown(kb_KeyDel), kb_IsDown(kb_KeyStat), wheel_speed);
  report.buttons = (uint8_t)left | ((uint8_t)right << 1);

  // Movement is relative, so keep sending while keys are held. Otherwise, only
  // send when the button state changes.
  bool is_moving = report.dx || report.dy || report.wheel;
  if (!is_moving && report.buttons == s_last_buttons)
    return;

  if (orchid_hid_send_mouse_input(&report) == 0) {
    s_last_buttons = report.buttons;
  }
}
