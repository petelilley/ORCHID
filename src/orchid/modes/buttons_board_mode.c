#include <orchid/modes/buttons_board_mode.h>
#include <orchid/hid/hid.h>
#include <orchid/hid/buttons_board_hid_report_descriptor.h>
#include <orchid/graphics/graphics.h>

#include <keypadc.h>

#include <stdint.h>

const orchid_buttons_board_key_t orchid_buttons_board_keys[ORCHID_BUTTONS_BOARD_KEY_COUNT] = {
    // y= window zoom trace graph
    {kb_KeyYequ, "y=", 0, 0},
    {kb_KeyWindow, "window", 0, 1},
    {kb_KeyZoom, "zoom", 0, 2},
    {kb_KeyTrace, "trace", 0, 3},
    {kb_KeyGraph, "graph", 0, 4},

    // 2nd mode del, then the arrow keys beside them
    {kb_Key2nd, "2nd", 1, 0},
    {kb_KeyMode, "mode", 1, 1},
    {kb_KeyDel, "del", 1, 2},
    {kb_KeyUp, "up", 1, 3},
    {kb_KeyLeft, "left", 1, 4},
    {kb_KeyRight, "right", 2, 3},
    {kb_KeyDown, "down", 2, 4},

    // alpha X,T,θ,n stat
    {kb_KeyAlpha, "alpha", 2, 0},
    {kb_KeyGraphVar, "XT0n", 2, 1},
    {kb_KeyStat, "stat", 2, 2},

    // math apps prgm vars clear
    {kb_KeyMath, "math", 3, 0},
    {kb_KeyApps, "apps", 3, 1},
    {kb_KeyPrgm, "prgm", 3, 2},
    {kb_KeyVars, "vars", 3, 3},
    {kb_KeyClear, "clear", 3, 4},

    // x⁻¹ sin cos tan ^
    {kb_KeyRecip, "x^-1", 4, 0},
    {kb_KeySin, "sin", 4, 1},
    {kb_KeyCos, "cos", 4, 2},
    {kb_KeyTan, "tan", 4, 3},
    {kb_KeyPower, "^", 4, 4},

    // x² , ( ) ÷
    {kb_KeySquare, "x^2", 5, 0},
    {kb_KeyComma, ",", 5, 1},
    {kb_KeyLParen, "(", 5, 2},
    {kb_KeyRParen, ")", 5, 3},
    {kb_KeyDiv, "/", 5, 4},

    // log 7 8 9 ×
    {kb_KeyLog, "log", 6, 0},
    {kb_Key7, "7", 6, 1},
    {kb_Key8, "8", 6, 2},
    {kb_Key9, "9", 6, 3},
    {kb_KeyMul, "*", 6, 4},

    // ln 4 5 6 −
    {kb_KeyLn, "ln", 7, 0},
    {kb_Key4, "4", 7, 1},
    {kb_Key5, "5", 7, 2},
    {kb_Key6, "6", 7, 3},
    {kb_KeySub, "-", 7, 4},

    // sto→ 1 2 3 +
    {kb_KeySto, "sto", 8, 0},
    {kb_Key1, "1", 8, 1},
    {kb_Key2, "2", 8, 2},
    {kb_Key3, "3", 8, 3},
    {kb_KeyAdd, "+", 8, 4},

    // (on) 0 . (−) enter
    {kb_Key0, "0", 9, 1},
    {kb_KeyDecPnt, ".", 9, 2},
    {kb_KeyChs, "(-)", 9, 3},
    {kb_KeyEnter, "enter", 9, 4},
};

_Static_assert(ORCHID_BUTTONS_BOARD_KEY_COUNT <= 8 * sizeof(((orchid_buttons_board_hid_report_t*)0)->payload),
               "Every button needs a bit in the report");

static void build_report(orchid_buttons_board_hid_report_t* report) {
  report->report_id = ORCHID_BUTTONS_BOARD_HID_REPORT_DESCRIPTOR_ID;

  // Button n is bit n - 1, counting from the low bit of the first byte.
  for (uint8_t i = 0; i < ORCHID_BUTTONS_BOARD_KEY_COUNT; i++) {
    if (kb_IsDown(orchid_buttons_board_keys[i].key))
      report->payload[i / 8] |= (uint8_t)(1 << (i % 8));
  }
}

static bool is_button_pressed(const orchid_buttons_board_hid_report_t* report, uint8_t index) {
  return report->payload[index / 8] & (1 << (index % 8));
}

// Highlights the keys pressed or released since the last report. The screen starts with none pressed.
static void update_screen(const orchid_buttons_board_hid_report_t* report) {
  static orchid_buttons_board_hid_report_t s_last_report = {0};

  for (uint8_t i = 0; i < ORCHID_BUTTONS_BOARD_KEY_COUNT; i++) {
    bool is_pressed = is_button_pressed(report, i);
    if (is_pressed != is_button_pressed(&s_last_report, i))
      orchid_graphics_buttons_board_screen_update_key(i, is_pressed);
  }
  s_last_report = *report;
}

void orchid_process_buttons_board_mode(bool were_keys_changed) {
  // Not just when keys change: the key that chose this mode may still be held when it starts.
  (void)were_keys_changed;

  orchid_buttons_board_hid_report_t report = {0};
  build_report(&report);
  update_screen(&report);

  // Sent every loop, like the controllers.
  orchid_hid_send_buttons_board_input(&report);
}
