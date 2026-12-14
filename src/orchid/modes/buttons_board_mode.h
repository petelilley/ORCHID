#pragma once

#include <keypadc.h>

#include <stdbool.h>
#include <stdint.h>

/**
 * A calculator key and the HID button it presses. Every key but on (which quits ORCHID) is a
 * button, numbered row by row from the top left to the bottom right of the keypad. The arrow keys
 * are kept together: they follow del, the key beside the top of their cluster.
 */
typedef struct orchid_buttons_board_key {
  kb_lkey_t key;
  const char* label;    // As printed on the key, in the font's characters.
  uint8_t row, column;  // Where the buttons board screen shows it, on a 5 column grid.
} orchid_buttons_board_key_t;

#define ORCHID_BUTTONS_BOARD_KEY_COUNT 49

// In button order: index 0 is button 1.
extern const orchid_buttons_board_key_t orchid_buttons_board_keys[ORCHID_BUTTONS_BOARD_KEY_COUNT];

void orchid_process_buttons_board_mode(bool were_keys_changed);
