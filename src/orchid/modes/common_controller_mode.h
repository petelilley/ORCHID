#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * Controller inputs, in the frame of a player holding the calculator rotated 90 degrees clockwise
 * (keys facing the player, the 2nd/alpha column along the top edge), as the controller screens
 * show it. Names follow the DualShock 4 / Xbox layout.
 */
typedef struct orchid_controller_state {
  // -1, 0 or +1. x: -1 is left; y: -1 is up.
  int8_t left_stick_x, left_stick_y;
  int8_t right_stick_x, right_stick_y;
  int8_t dpad_x, dpad_y;

  bool face_north;  // Triangle / Y
  bool face_south;  // Cross / A
  bool face_east;   // Circle / B
  bool face_west;   // Square / X

  bool left_bumper, right_bumper;    // L1 / LB, R1 / RB
  bool left_trigger, right_trigger;  // L2 / LT, R2 / RT
  bool left_stick_click, right_stick_click;  // L3, R3

  bool select;    // Share / Back
  bool start;     // Options / Start
  bool home;      // PS / Xbox
  bool touchpad;  // DualShock 4 touchpad click
} orchid_controller_state_t;

/**
 * Reads the controller keys into a state.
 */
void orchid_read_controller_state(orchid_controller_state_t* state);

/**
 * Handles the axis intensity keys (y=, window, zoom, trace, graph), updating the screen.
 */
void orchid_process_controller_axis_intensity(void);

/**
 * The selected axis intensity, 1 (100%) to 5 (20%).
 */
uint8_t orchid_get_controller_axis_intensity(void);

/**
 * The selected axis intensity as a percentage: 100, 80, 60, 40 or 20.
 */
uint8_t orchid_get_controller_axis_intensity_percent(void);
