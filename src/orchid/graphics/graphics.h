#pragma once

#include <orchid/device_type.h>
#include <stdint.h>
#include <stdbool.h>

/**
 * Initialize graphx, set palette, configure graphics.
 */
void orchid_graphics_init(void);

/**
 * De-initialize graphx, restore original palette.
 */
void orchid_graphics_deinit(void);

/**
 * Draw an error screen with message.
 */
void orchid_graphics_draw_fatal_error_screen(const char* error_message);

/**
 * Displays the menu screen.
 */
void orchid_graphics_draw_menu_screen(void);

/**
 * Displays the keyboard screen.
 */
void orchid_graphics_draw_keyboard_screen(void);

/**
 * Dispays the mouse screen.
 */
void orchid_graphics_draw_mouse_screen(void);

/**
 * Displays the dualshock4 controller screen.
 */
void orchid_graphics_draw_dualshock4_controller_screen(void);

/**
 * Displays the Logitech F310 controller screen.
 */
void orchid_graphics_draw_f310_controller_screen(void);

/**
 * Displays the buttons board screen.
 */
void orchid_graphics_draw_buttons_board_screen(void);

/**
 * Updates which menu item is selected (assuming menu screen was previously drawn).
 */
void orchid_graphics_menu_screen_update_selection(orchid_device_type_t last_hovered_device,
                                                  orchid_device_type_t hovered_device);

/**
 * Updates which keyboard mode tab is selected on the keyboard screen.
 */
void orchid_graphics_keyboard_screen_update_keyboard_mode(uint8_t keyboard_mode);

/**
 * Updates the mouse controls on the mouse screen.
 */
void orchid_graphics_mouse_screen_update_controls(bool fast, bool left_click, bool right_click);

/**
 * Shows whether a key is pressed on the buttons board screen. The index is the key's in
 * orchid_buttons_board_keys (its button number less 1).
 */
void orchid_graphics_buttons_board_screen_update_key(uint8_t index, bool is_pressed);

/**
 * Updates which axis intensity tab is selected on a controller screen (DualShock 4 or F310).
 */
void orchid_graphics_controller_screen_update_axis_intensity(uint8_t intensity);

