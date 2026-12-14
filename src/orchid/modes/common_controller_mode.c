#include <orchid/modes/common_controller_mode.h>
#include <orchid/graphics/graphics.h>

#include <keypadc.h>

// Matches the tab the controller screens draw as selected initially (60%).
#define DEFAULT_AXIS_INTENSITY 3

static uint8_t s_axis_intensity = DEFAULT_AXIS_INTENSITY;

// The calculator is held rotated 90 degrees clockwise, so for the player:
//   up = the calculator's left, right = the calculator's up,
//   down = the calculator's right, left = the calculator's down.
// A 3x3 block of keys, listed in the player's frame (top row first), gives an axis pair.
typedef struct key_grid {
  kb_lkey_t keys[3][3];  // [row][column]; 0 for no key
} key_grid_t;

static bool is_down(kb_lkey_t key) {
  return key && kb_IsDown(key);
}

static int8_t axis(bool negative, bool positive) {
  return (int8_t)positive - (int8_t)negative;
}

static void read_key_grid(const key_grid_t* grid, int8_t* x, int8_t* y) {
  bool left = false, right = false, up = false, down = false;
  for (uint8_t row = 0; row < 3; row++) {
    for (uint8_t column = 0; column < 3; column++) {
      if (!is_down(grid->keys[row][column]))
        continue;
      left |= (column == 0);
      right |= (column == 2);
      up |= (row == 0);
      down |= (row == 2);
    }
  }
  *x = axis(left, right);
  *y = axis(up, down);
}

// Left stick: the number pad. Its center (5) is L3.
static const key_grid_t s_left_stick_keys = {{
    {kb_Key1, kb_Key4, kb_Key7},
    {kb_Key2, 0, kb_Key8},
    {kb_Key3, kb_Key6, kb_Key9},
}};

// D-pad: the prgm/vars/clear, cos/tan/^, (/)/÷ block. Its center (tan) is unassigned.
static const key_grid_t s_dpad_keys = {{
    {kb_KeyLParen, kb_KeyCos, kb_KeyPrgm},
    {kb_KeyRParen, 0, kb_KeyVars},
    {kb_KeyDiv, kb_KeyPower, kb_KeyClear},
}};

void orchid_read_controller_state(orchid_controller_state_t* state) {
  read_key_grid(&s_left_stick_keys, &state->left_stick_x, &state->left_stick_y);
  read_key_grid(&s_dpad_keys, &state->dpad_x, &state->dpad_y);

  // Right stick: the arrow keys.
  state->right_stick_x = axis(kb_IsDown(kb_KeyDown), kb_IsDown(kb_KeyUp));
  state->right_stick_y = axis(kb_IsDown(kb_KeyLeft), kb_IsDown(kb_KeyRight));

  // Face buttons: the mode/del, X,T,θ,n/stat block.
  state->face_north = kb_IsDown(kb_KeyGraphVar);
  state->face_east = kb_IsDown(kb_KeyMode);
  state->face_south = kb_IsDown(kb_KeyDel);
  state->face_west = kb_IsDown(kb_KeyStat);

  // Shoulder buttons and menu buttons: the left column of keys.
  state->right_trigger = kb_IsDown(kb_Key2nd);
  state->right_bumper = kb_IsDown(kb_KeyAlpha);
  state->start = kb_IsDown(kb_KeyMath);
  state->home = kb_IsDown(kb_KeyRecip);
  state->touchpad = kb_IsDown(kb_KeySin);
  state->select = kb_IsDown(kb_KeySquare);
  state->left_bumper = kb_IsDown(kb_KeyLn);
  state->left_trigger = kb_IsDown(kb_KeySto);

  state->left_stick_click = kb_IsDown(kb_Key5);
  state->right_stick_click = false;  // No key assigned yet.
}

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

uint8_t orchid_get_controller_axis_intensity_percent(void) {
  return (uint8_t)(120 - 20 * s_axis_intensity);
}
