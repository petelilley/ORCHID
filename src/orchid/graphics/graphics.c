#include <orchid/graphics/graphics.h>
#include <orchid/macros.h>
#include <orchid/fatal_error.h>
#include <orchid/modes/buttons_board_mode.h>
#include <gfx/gfx.h>
#include <graphx.h>
#include <compression.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

enum {  // Defined in convimg.yaml
  COLOR_BLACK = 0,
  COLOR_WHITE,
  COLOR_MID_GRAY,
  COLOR_LIGHT_GRAY,
  COLOR_LIGHTER_GRAY,
  COLOR_RED,
  COLOR_BLUE,
  COLOR_GREEN,
};

#define DEFAULT_LINE_WIDTH 4

static void draw_line_horizontal(int x, int y, int end_x) {
  int start_x = MIN(x, end_x);
  int length = abs(end_x - x);

  gfx_FillRectangle_NoClip(start_x, y - DEFAULT_LINE_WIDTH / 2, length, DEFAULT_LINE_WIDTH);
}

static void draw_line_vertical(int x, int y, int end_y) {
  int start_y = MIN(y, end_y);
  int length = abs(end_y - y);

  gfx_FillRectangle_NoClip(x - DEFAULT_LINE_WIDTH / 2, start_y, DEFAULT_LINE_WIDTH, length);
}

static void draw_text_vertical(int x, int y, const char* text) {
  int letter_y = y - 8;  // gfx_RotateSpriteCC pivot point is center, -8 makes it top left corner

  gfx_TempSprite(sprite_char, 8, 8);

  char c;
  while ((c = *text) != '\0') {
    gfx_Sprite_NoClip(gfx_RotateSpriteCC(gfx_GetSpriteChar(c), sprite_char), x, letter_y);
    letter_y -= gfx_GetCharWidth(c);
    text++;
  }
}

static void draw_text_vertical_centered_in_region(int x, int y_offset, int region_height, const char* text) {
  int text_size = gfx_GetStringWidth(text);
  int y = y_offset + (region_height - text_size) / 2 + text_size;
  draw_text_vertical(x, y, text);
}

static void draw_text_horizontal(int x, int y, const char* text) {
  gfx_SetTextXY(x, y);
  gfx_PrintString(text);
}

static void draw_text_horizontal_centered_in_region(int x_offset, int region_width, int y, const char* text) {
  int text_size = gfx_GetStringWidth(text);
  int x = x_offset + (region_width - text_size) / 2;
  draw_text_horizontal(x, y, text);
}

static void draw_text_horizontal_centered(int y, const char* text) {
  draw_text_horizontal_centered_in_region(0, GFX_LCD_WIDTH, y, text);
}

void orchid_graphics_init(void) {
  gfx_Begin();

  gfx_SetPalette(global_palette, sizeof_global_palette, 0);

  gfx_SetDrawBuffer();

  gfx_SetMonospaceFont(8);
}

void orchid_graphics_deinit(void) {
  gfx_End();
}

void orchid_graphics_draw_fatal_error_screen(const char* error_message) {
  gfx_FillScreen(COLOR_BLUE); // Blue screen of death

  gfx_SetTextFGColor(COLOR_WHITE);
  gfx_SetTextBGColor(COLOR_BLUE);

  draw_text_horizontal_centered(100, "FATAL ERROR:");

  // Split error message into lines.

  char line_buffer[256];
  const char* line_start = error_message;
  int i = 0;
  while (*line_start && i < 8) {
    const char* line_end = strchr(line_start, '\n');
    const bool is_last_line = line_end == NULL;
    int line_length;
    if (is_last_line) {
      line_length = strlen(line_start);
    }
    else {
      line_length = line_end - line_start;
    }

    strncpy(line_buffer, line_start, line_length);
    line_buffer[line_length] = '\0';

    draw_text_horizontal_centered(120 + 12 * i++, line_buffer);

    line_start += line_length + (is_last_line ? 0 : 1);
  }

  gfx_SwapDraw();
}

static void draw_menu_item(orchid_device_type_t hovered_device, bool is_selected, bool blit) {
  if (is_selected) {
    gfx_SetColor(COLOR_MID_GRAY);
    gfx_SetTextFGColor(COLOR_WHITE);
    gfx_SetTextBGColor(COLOR_MID_GRAY);
  } else {
    gfx_SetColor(COLOR_WHITE);
    gfx_SetTextFGColor(COLOR_BLACK);
    gfx_SetTextBGColor(COLOR_WHITE);
  }

  if (hovered_device == ORCHID_KEYBOARD) {
    hovered_device = ORCHID_MOUSE;  // MOUSE and KEYBOARD are same selection.
  }

  int y = 32 + ((int)hovered_device - 1) * 32;

  gfx_FillRectangle_NoClip(0, y, 320, 32);

  const char* text = "";
  switch (hovered_device) {
    case ORCHID_KEYBOARD:
    case ORCHID_MOUSE:
      text = "1: Keyboard/Mouse";
      break;
    case ORCHID_DUALSHOCK4_CONTROLLER:
      text = "2: DualShock 4 Controller";
      break;
    case ORCHID_F310_CONTROLLER:
      text = "3: Logitech F310";
      break;
    case ORCHID_BUTTONS_BOARD:
      text = "4: Buttons Board";
      break;
  }

  draw_text_horizontal(20, y + 12, text);

  if (blit) {
    gfx_BlitRectangle(gfx_buffer, 0, y, 320, 32);
  }
}

void orchid_graphics_draw_menu_screen(void) {
  gfx_FillScreen(COLOR_WHITE);

  // Title
  gfx_SetColor(COLOR_BLUE);
  gfx_SetTextFGColor(COLOR_WHITE);
  gfx_SetTextBGColor(COLOR_BLUE);
  gfx_FillRectangle_NoClip(0, 0, 320, 32);
  draw_text_horizontal_centered(12, "Select Which Device to Simulate");

  // Menu items
  draw_menu_item(ORCHID_MOUSE, true, false);
  draw_menu_item(ORCHID_DUALSHOCK4_CONTROLLER, false, false);
  draw_menu_item(ORCHID_F310_CONTROLLER, false, false);
  draw_menu_item(ORCHID_BUTTONS_BOARD, false, false);

  // Credits
  gfx_SetColor(COLOR_BLACK);
  gfx_SetTextFGColor(COLOR_WHITE);
  gfx_SetTextBGColor(COLOR_BLACK);
  gfx_FillRectangle_NoClip(0, 220, 320, 20);
  draw_text_horizontal(5, 226, "ORCHID by Peter Lilley & Eric Butcher");

  gfx_SwapDraw();
}

static void draw_bottom_tab_bar(const char* title, uint8_t selected_tabs, const char* tab_names, bool blit) {
  const bool has_title = (title != NULL);

  int bar_min = 208 + (has_title ? 0 : 16);
  int bar_height = 32 - (has_title ? 0 : 16);

  gfx_SetColor(COLOR_WHITE);
  gfx_FillRectangle_NoClip(0, bar_min, 320, bar_height);

  if (has_title) {
    gfx_SetColor(COLOR_BLACK);
    gfx_Line(0, bar_min, 320, bar_min);

    gfx_SetTextFGColor(COLOR_BLACK);
    gfx_SetTextBGColor(COLOR_WHITE);
    draw_text_horizontal_centered(GFX_LCD_HEIGHT - 28, title);
  }

  const char* tab_name = tab_names;
  int tab_name_length = 0;
  for (int i = 0; i < 5; i++, tab_name += tab_name_length + 1) {
    tab_name_length = strlen(tab_name);
    if (!tab_name_length)
      continue;

    int x = 4 * (i + 1) + 59 * i;
    bool is_selected = selected_tabs & (1 << i);

    uint8_t bg_color = is_selected ? COLOR_MID_GRAY : COLOR_WHITE;
    uint8_t text_color = is_selected ? COLOR_WHITE : COLOR_BLACK;
    gfx_SetColor(bg_color);
    gfx_FillRectangle_NoClip(x, 224, 59, 16);

    gfx_SetColor(COLOR_BLACK);
    gfx_Rectangle_NoClip(x, 224, 59, 16 + 1);

    gfx_SetTextFGColor(text_color);
    gfx_SetTextBGColor(bg_color);

    draw_text_horizontal_centered_in_region(x, 59, 228, tab_name);
  }

  if (blit) {
    gfx_BlitRectangle(gfx_buffer, 0, bar_min, 320, bar_height);
  }
}

static void draw_keyboard_bar(uint8_t keyboard_mode, bool blit) {
  draw_bottom_tab_bar(NULL, 1 << (keyboard_mode + 2),
                      "MOUSE\0"
                      "\0"
                      "Face\0"
                      "2nd\0"
                      "Alpha",
                      blit);
}

static void draw_mouse_bar(bool fast, bool left_click, bool right_click, bool blit) {
  uint8_t selected_tabs = 0;
  if (fast) selected_tabs |= 0b00100;
  if (left_click) selected_tabs |= 0b01000;
  if (right_click) selected_tabs |= 0b10000;
  draw_bottom_tab_bar(NULL, selected_tabs, 
                      "KEYPAD\0"
                      "\0"
                      "Fast\0"
                      "Left\0"
                      "Right",
                      blit);
}

void orchid_graphics_draw_keyboard_screen(void) {
  gfx_FillScreen(COLOR_WHITE);

  // Title
  gfx_SetColor(COLOR_RED);
  gfx_SetTextFGColor(COLOR_WHITE);
  gfx_SetTextBGColor(COLOR_RED);
  gfx_FillRectangle_NoClip(0, 0, 320, 32);
  draw_text_horizontal_centered(12, "Keyboard");

  // Info
  gfx_SetTextFGColor(COLOR_BLACK);
  gfx_SetTextBGColor(COLOR_WHITE);

  draw_text_horizontal(20, 74, "Modifier Keys:");
  draw_text_horizontal(20, 90,  "    2nd : Shift");
  draw_text_horizontal(20, 102, "  alpha : Ctrl");
  draw_text_horizontal(20, 114, "   mode : Alt");
  draw_text_horizontal(20, 126, "X,T,0,n : Meta");

  draw_text_horizontal(180, 74, "Special Keys:");
  draw_text_horizontal(180, 90,  "   vars : Tab");
  draw_text_horizontal(180, 102, "  clear : Esc");

  // Switch to mouse + Keyboard mode
  draw_text_horizontal_centered_in_region(126, 194, 204, "Keyboard Mode:");
  draw_keyboard_bar(2, false);

  gfx_SwapDraw();
}

void orchid_graphics_draw_mouse_screen(void) {
  gfx_FillScreen(COLOR_WHITE);

  // Title
  gfx_SetColor(COLOR_GREEN);
  gfx_SetTextFGColor(COLOR_WHITE);
  gfx_SetTextBGColor(COLOR_GREEN);
  gfx_FillRectangle_NoClip(0, 0, 320, 32);
  draw_text_horizontal_centered(12, "Mouse");

  // Info
  gfx_SetTextFGColor(COLOR_BLACK);
  gfx_SetTextBGColor(COLOR_WHITE);

  draw_text_horizontal(88, 74, " Wheel Keys:");
  draw_text_horizontal(88, 90,  " del : Scroll Up");
  draw_text_horizontal(88, 102, "stat : Scroll Down");

  // Switch to keyboard + Mouse controls
  draw_text_horizontal_centered_in_region(190, 130, 204, "Buttons:");
  draw_mouse_bar(false, false, false, false);

  gfx_SwapDraw();
}

static void draw_controller_axis_intensity_bar(uint8_t intensity, bool blit) {
  draw_bottom_tab_bar("Axis Intensities", 1 << (intensity - 1),
                      "100%\0"
                      "80%\0"
                      "60%\0"
                      "40%\0"
                      "20%",
                      blit);
}

// The calculator keys sprite is stored compressed (see convimg.yaml). It is decompressed into the heap
// the first time it is drawn and kept for the rest of the program.
static gfx_sprite_t* get_calculator_keys_sprite(void) {
  static gfx_sprite_t* s_sprite = NULL;
  if (!s_sprite) {
    s_sprite = malloc(sprite_calculator_keys_size);
    if (!s_sprite)
      orchid_fatal_error("Out of memory decompressing\nthe calculator keys sprite");
    zx0_Decompress(s_sprite, sprite_calculator_keys_compressed);
  }
  return s_sprite;
}

static void draw_common_controller_button_assignments(void) {
  gfx_Sprite_NoClip(get_calculator_keys_sprite(), 105, 12);

  gfx_SetColor(COLOR_RED);
  gfx_SetTextFGColor(COLOR_BLACK);
  gfx_SetTextBGColor(COLOR_WHITE);

  // LB
  draw_line_horizontal(127, 131, 74);
  draw_line_vertical(74, 131, 185);
  gfx_FillCircle(127, 131, 6);
  draw_text_vertical(61, 185, "LB");

  // LT
  draw_line_horizontal(127, 148, 98);
  draw_line_vertical(98, 148, 185);
  gfx_FillCircle(127, 148, 6);
  draw_text_vertical(85, 185, "LT");

  // SHARE/BACK
  draw_line_horizontal(127, 96, 74);
  draw_line_vertical(74, 96, 121);
  gfx_FillCircle(127, 96, 6);

  // OPTIONS/START
  draw_line_horizontal(127, 62, 50);
  draw_line_vertical(50, 62, 9);
  gfx_FillCircle(127, 62, 6);

  // RB
  draw_line_horizontal(127, 45, 74);
  draw_line_vertical(74, 45, 9);
  gfx_FillCircle(127, 44, 6);
  draw_text_vertical(61, 26, "RB");

  // RT
  draw_line_horizontal(127, 27, 98);
  draw_line_vertical(98, 27, 9);
  gfx_FillCircle(127, 27, 6);
  draw_text_vertical(85, 26, "RT");

  // L STICK
  draw_line_horizontal(205, 122, 258);
  draw_line_vertical(258, 122, 185);
  draw_text_vertical(245, 185, "L STICK");

  // D-PAD
  draw_line_horizontal(227, 96, 283);
  draw_line_vertical(283, 96, 185);
  draw_text_vertical(270, 185, "D-PAD");

  // R STICK
  draw_line_horizontal(223, 26, 258);
  draw_line_vertical(258, 26, 87);
  draw_text_vertical(246, 87, "R STICK");

  // BUTTONS
  draw_line_vertical(161, 18, 8);
  draw_line_horizontal(161, 8, 289);
  draw_line_vertical(289, 8, 45);

  // Speeds
  draw_controller_axis_intensity_bar(3, false);
}

void orchid_graphics_draw_dualshock4_controller_screen(void) {
  gfx_FillScreen(COLOR_WHITE);

  draw_common_controller_button_assignments();

  gfx_SetColor(COLOR_RED);
  gfx_SetTextFGColor(COLOR_BLACK);
  gfx_SetTextBGColor(COLOR_WHITE);

  // TOUCHPAD/PS LOGO
  draw_line_horizontal(127, 79, 50);
  gfx_FillCircle(127, 79, 6);
  draw_line_horizontal(150, 79, 127);
  draw_line_vertical(50, 79, 164);
  draw_text_vertical(37, 163, "TOUCHPAD/");
  gfx_Sprite_NoClip(sprite_ps_logo, 36, 82);
  gfx_FillCircle(150, 79, 6);

  // SHARE
  draw_text_vertical(61, 133, "SHARE");

  // OPTIONS
  draw_text_vertical(36, 65, "OPTIONS");

  // BUTTONS
  gfx_Sprite_NoClip(sprite_ds4_controller_button_group, 272, 45);

  // Title
  {
    gfx_SetColor(COLOR_BLACK);
    gfx_FillRectangle_NoClip(0, 0, 24, 208);

    gfx_SetTextFGColor(COLOR_WHITE);
    gfx_SetTextBGColor(COLOR_BLACK);

    draw_text_vertical_centered_in_region(8, 0, GFX_LCD_HEIGHT - 32, "DS4 Controller Key Map");
  }

  gfx_SwapDraw();
}

void orchid_graphics_draw_f310_controller_screen(void) {
  gfx_FillScreen(COLOR_WHITE);

  draw_common_controller_button_assignments();

  gfx_SetColor(COLOR_RED);
  gfx_SetTextFGColor(COLOR_BLACK);
  gfx_SetTextBGColor(COLOR_WHITE);

  // BACK
  draw_text_vertical(61, 125, "BACK");

  // START
  draw_text_vertical(36, 51, "START");

  // BUTTONS
  gfx_Sprite_NoClip(sprite_xbox_controller_button_group, 272, 45);

  // Title
  {
    gfx_SetColor(COLOR_BLACK);
    gfx_FillRectangle_NoClip(0, 0, 24, 208);

    gfx_SetTextFGColor(COLOR_WHITE);
    gfx_SetTextBGColor(COLOR_BLACK);

    draw_text_vertical_centered_in_region(8, 0, GFX_LCD_HEIGHT - 32, "F310 Controller Key Map");
  }

  gfx_SwapDraw();
}

#define BUTTONS_BOARD_GRID_TOP 36
#define BUTTONS_BOARD_CELL_WIDTH 64
#define BUTTONS_BOARD_CELL_HEIGHT 20

// A key on the buttons board screen, filled in while it's pressed.
static void draw_buttons_board_key(uint8_t index, bool is_pressed, bool blit) {
  const orchid_buttons_board_key_t* key = &orchid_buttons_board_keys[index];
  int x = key->column * BUTTONS_BOARD_CELL_WIDTH;
  int y = BUTTONS_BOARD_GRID_TOP + key->row * BUTTONS_BOARD_CELL_HEIGHT;

  uint8_t background_color = is_pressed ? COLOR_BLUE : COLOR_WHITE;
  gfx_SetColor(COLOR_WHITE);
  gfx_FillRectangle_NoClip(x, y, BUTTONS_BOARD_CELL_WIDTH, BUTTONS_BOARD_CELL_HEIGHT);
  gfx_SetColor(background_color);
  gfx_FillRectangle_NoClip(x + 1, y + 1, BUTTONS_BOARD_CELL_WIDTH - 2, BUTTONS_BOARD_CELL_HEIGHT - 2);
  gfx_SetColor(is_pressed ? COLOR_BLUE : COLOR_LIGHT_GRAY);
  gfx_Rectangle_NoClip(x + 1, y + 1, BUTTONS_BOARD_CELL_WIDTH - 2, BUTTONS_BOARD_CELL_HEIGHT - 2);

  char number[4];
  sprintf(number, "%u", (unsigned)(index + 1));
  gfx_SetTextBGColor(background_color);
  gfx_SetTextFGColor(is_pressed ? COLOR_WHITE : COLOR_BLUE);
  draw_text_horizontal(x + 3, y + 6, number);

  gfx_SetTextFGColor(is_pressed ? COLOR_WHITE : COLOR_BLACK);
  draw_text_horizontal(x + 3 + gfx_GetStringWidth(number) + 3, y + 6, key->label);

  if (blit) {
    gfx_BlitRectangle(gfx_buffer, x, y, BUTTONS_BOARD_CELL_WIDTH, BUTTONS_BOARD_CELL_HEIGHT);
  }
}

void orchid_graphics_draw_buttons_board_screen(void) {
  gfx_FillScreen(COLOR_WHITE);

  // Title
  gfx_SetColor(COLOR_BLACK);
  gfx_SetTextFGColor(COLOR_WHITE);
  gfx_SetTextBGColor(COLOR_BLACK);
  gfx_FillRectangle_NoClip(0, 0, 320, 32);
  draw_text_horizontal_centered(12, "Buttons Board");

  // The keypad, each key with the number of the button it presses.
  for (uint8_t i = 0; i < ORCHID_BUTTONS_BOARD_KEY_COUNT; i++) {
    draw_buttons_board_key(i, false, false);
  }

  // on isn't a button: it quits.
  gfx_SetTextFGColor(COLOR_MID_GRAY);
  gfx_SetTextBGColor(COLOR_WHITE);
  draw_text_horizontal(4, BUTTONS_BOARD_GRID_TOP + 9 * BUTTONS_BOARD_CELL_HEIGHT + 6, "on=quit");

  gfx_SwapDraw();
}

void orchid_graphics_menu_screen_update_selection(orchid_device_type_t last_hovered_device,
                                                  orchid_device_type_t hovered_device) {
  draw_menu_item(last_hovered_device, false, true);
  draw_menu_item(hovered_device, true, true);
}

void orchid_graphics_keyboard_screen_update_keyboard_mode(uint8_t keyboard_mode) {
  draw_keyboard_bar(keyboard_mode, true);
}

void orchid_graphics_mouse_screen_update_controls(bool fast, bool left_click, bool right_click) {
  draw_mouse_bar(fast, left_click, right_click, true);
}

void orchid_graphics_buttons_board_screen_update_key(uint8_t index, bool is_pressed) {
  draw_buttons_board_key(index, is_pressed, true);
}

void orchid_graphics_controller_screen_update_axis_intensity(uint8_t intensity) {
  draw_controller_axis_intensity_bar(intensity, true);
}

