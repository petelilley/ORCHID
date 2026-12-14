#include <orchid/modes/keyboard_mode.h>
#include <orchid/hid/usb_hid_keys.h>
#include <orchid/hid/keyboard_hid_report_descriptor.h>
#include <orchid/hid/hid.h>
#include <orchid/graphics/graphics.h>
#include <keypadc.h>
#include <ti/getcsc.h>
#include <stdint.h>



/**

State of this

Keys m and 0 are acting weird rn. For some reason, immediately after connection, m and 0 are sent to the computer??? Then trying to send m and 0 after doesn't work. This is puzzling, especially since its just those two keys.




 */

enum {
  KEYBOARD_MODE_FACE,
  KEYBOARD_MODE_2ND,
  KEYBOARD_MODE_ALPHA,
} s_keyboard_mode = KEYBOARD_MODE_ALPHA;

static uint8_t get_hid_keycode_face_mode(uint8_t sk_key, bool* needs_shift) {
  switch (sk_key) {
    case sk_Power:
      *needs_shift = true;
      return KEY_6; // ^
    case sk_Comma:
      return KEY_COMMA;
    case sk_LParen:
      *needs_shift = true;
      return KEY_9; // (
    case sk_RParen:
      *needs_shift = true;
      return KEY_0; // )
    case sk_Div:
      return KEY_KPSLASH;
    case sk_7:
      return KEY_7;
    case sk_8:
      return KEY_8;
    case sk_9:
      return KEY_9;
    case sk_Mul:
      return KEY_KPASTERISK;
    case sk_4:
      return KEY_4;
    case sk_5:
      return KEY_5;
    case sk_6:
      return KEY_6;
    case sk_Sub:
      return KEY_KPMINUS;
    case sk_1:
      return KEY_1;
    case sk_2:
      return KEY_2;
    case sk_3:
      return KEY_3;
    case sk_Add:
      return KEY_KPPLUS;
    case sk_0:
      return KEY_0;
    case sk_DecPnt:
      return KEY_DOT;
    case sk_Chs:
      return KEY_KPMINUS;
  }

  return KEY_NONE;
}

static uint8_t get_hid_keycode_2nd_mode(uint8_t sk_key, bool* needs_shift) {
  switch (sk_key) {
    case sk_LParen:
      *needs_shift = true;
      return KEY_LEFTBRACE;
    case sk_RParen:
      *needs_shift = true;
      return KEY_RIGHTBRACE;
    case sk_Mul:
      return KEY_LEFTBRACE;
    case sk_Sub:
      return KEY_RIGHTBRACE;
  }

  return KEY_NONE;
}

static uint8_t get_hid_keycode_alpha_mode(uint8_t sk_key, bool* needs_shift) {
  switch (sk_key) {
    case sk_Math:
      return KEY_A;
    case sk_Apps:
      return KEY_B;
    case sk_Prgm:
      return KEY_C;
    case sk_Recip:
      return KEY_D;
    case sk_Sin:
      return KEY_E;
    case sk_Cos:
      return KEY_F;
    case sk_Tan:
      return KEY_G;
    case sk_Power:
      return KEY_H;
    case sk_Square:
      return KEY_I;
    case sk_Comma:
      return KEY_J;
    case sk_LParen:
      return KEY_K;
    case sk_RParen:
      return KEY_L;
    case sk_Div:
      return KEY_M;
    case sk_Log:
      return KEY_N;
    case sk_7:
      return KEY_O;
    case sk_8:
      return KEY_P;
    case sk_9:
      return KEY_Q;
    case sk_Mul:
      return KEY_R;
    case sk_Ln:
      return KEY_S;
    case sk_4:
      return KEY_T;
    case sk_5:
      return KEY_U;
    case sk_6:
      return KEY_V;
    case sk_Sub:
      return KEY_W;
    case sk_Store:
      return KEY_X;
    case sk_1:
      return KEY_Y;
    case sk_2:
      return KEY_Z;
    case sk_Add:
      *needs_shift = true;
      return KEY_APOSTROPHE;  // "
    case sk_0:
      return KEY_SPACE;
    case sk_DecPnt:
      *needs_shift = true;
      return KEY_SEMICOLON;  // :
    case sk_Chs:
      *needs_shift = true;
      return KEY_SLASH;  // ?
  }

  return KEY_NONE;
}

static uint8_t get_hid_keycode_common(uint8_t sk_key) {
  switch (sk_key) {
    case sk_Up:
      return KEY_UP;
    case sk_Down:
      return KEY_DOWN;
    case sk_Left:
      return KEY_LEFT;
    case sk_Right:
      return KEY_RIGHT;
    case sk_Del:
      return KEY_BACKSPACE;
    case sk_Vars:
      return KEY_TAB;
    case sk_Clear:
      return KEY_ESC;
    case sk_Enter:
      return KEY_ENTER;
  }

  return KEY_NONE;
}

static uint8_t get_hid_keycode(uint8_t sk_key, bool* needs_shift) {
  uint8_t k = KEY_NONE;
  switch (s_keyboard_mode) {
    case KEYBOARD_MODE_FACE:
      k = get_hid_keycode_face_mode(sk_key, needs_shift);
      break;
    case KEYBOARD_MODE_2ND:
      k = get_hid_keycode_2nd_mode(sk_key, needs_shift);
      break;
    case KEYBOARD_MODE_ALPHA:
      k = get_hid_keycode_alpha_mode(sk_key, needs_shift);
      break;
  }

  if (k == KEY_NONE) {
    k = get_hid_keycode_common(sk_key);
  }

  return k;
}

static uint8_t get_hid_mod_keycode(uint8_t sk_key) {
  switch (sk_key) {
    case sk_2nd:
      return KEY_MOD_LSHIFT;
    case sk_Alpha:
      return KEY_MOD_LCTRL;
    case sk_Mode:
      return KEY_MOD_LALT;
    case sk_GraphVar:
      return KEY_MOD_LMETA;
  }

  return KEY_NONE;
}

#define MAX_KEYCODES 6  // Slots in a keyboard report

// Keys pressed this scan, split by whether they need Shift added to produce their character.
typedef struct pressed_keys {
  uint8_t modifiers;
  uint8_t keycodes[MAX_KEYCODES];
  uint8_t count;  // May exceed MAX_KEYCODES; only the first MAX_KEYCODES are stored
  uint8_t shifted_keycodes[MAX_KEYCODES];
  uint8_t shifted_count;  // May exceed MAX_KEYCODES; only the first MAX_KEYCODES are stored
} pressed_keys_t;

static void add_keycode(uint8_t* keycodes, uint8_t* count, uint8_t keycode) {
  if (*count < MAX_KEYCODES)
    keycodes[*count] = keycode;
  if (*count < UINT8_MAX)
    (*count)++;
}

static void add_sk_key(uint8_t key, pressed_keys_t* pressed) {
  // Modifier keys only set bits in the modifier byte; they don't use a keycode slot.
  uint8_t hid_mod_keycode = get_hid_mod_keycode(key);
  if (hid_mod_keycode != KEY_NONE) {
    pressed->modifiers |= hid_mod_keycode;
    return;
  }

  bool needs_shift = false;
  uint8_t hid_keycode = get_hid_keycode(key, &needs_shift);

  // Keys with no mapping (e.g. the mode keys) don't use a keycode slot either.
  if (hid_keycode == KEY_NONE)
    return;

  if (needs_shift) {
    add_keycode(pressed->shifted_keycodes, &pressed->shifted_count, hid_keycode);
  } else {
    add_keycode(pressed->keycodes, &pressed->count, hid_keycode);
  }
}

static void fill_report(const pressed_keys_t* pressed, orchid_keyboard_hid_report_t* report) {
  report->modifiers = pressed->modifiers;

  // Shift applies to every key in a report, so keys that need Shift can't be sent together with
  // keys that don't. When both are held, the keys that need Shift are sent and the others wait
  // until they are released.
  const uint8_t* keycodes = pressed->keycodes;
  uint8_t count = pressed->count;
  if (pressed->shifted_count) {
    report->modifiers |= KEY_MOD_LSHIFT;
    keycodes = pressed->shifted_keycodes;
    count = pressed->shifted_count;
  }

  if (count > MAX_KEYCODES) {
    // Too many keys: report ErrorRollOver in every slot, as the HID spec requires.
    for (uint8_t i = 0; i < MAX_KEYCODES; i++)
      report->keycodes[i] = KEY_ERR_OVF;
    return;
  }

  for (uint8_t i = 0; i < count; i++)
    report->keycodes[i] = keycodes[i];
}

void orchid_process_keyboard_mode(bool were_keys_changed) {
  if (!were_keys_changed)
    return;

  uint8_t last_keyboard_mode = s_keyboard_mode;
  if (kb_IsDown(kb_KeyZoom)) {
    s_keyboard_mode = KEYBOARD_MODE_FACE;
  } else if (kb_IsDown(kb_KeyTrace)) {
    s_keyboard_mode = KEYBOARD_MODE_2ND;
  } else if (kb_IsDown(kb_KeyGraph)) {
    s_keyboard_mode = KEYBOARD_MODE_ALPHA;
  }
  if (s_keyboard_mode != last_keyboard_mode) {
    orchid_graphics_keyboard_screen_update_keyboard_mode(s_keyboard_mode);
  }

  pressed_keys_t pressed = {0};
  for (uint8_t key = 1, byte = 7; byte; --byte) {
    for (uint8_t mask = 1; mask; mask <<= 1, ++key) {
      if (kb_Data[byte] & mask) {
        add_sk_key(key, &pressed);
      }
    }
  }

  orchid_keyboard_hid_report_t keyboard_report = {0};
  keyboard_report.report_id = ORCHID_KEYBOARD_HID_REPORT_DESCRIPTOR_ID;
  fill_report(&pressed, &keyboard_report);

  orchid_hid_send_keyboard_input(&keyboard_report);
}
