#pragma once

#include <orchid/device_type.h>
#include <stdbool.h>

void orchid_hid_init(orchid_device_type_t device_type);
void orchid_hid_deinit(void);

bool orchid_is_usb_connected(void);
void orchid_hid_handle_events(void);

typedef struct orchid_mouse_hid_report orchid_mouse_hid_report_t;
typedef struct orchid_keyboard_hid_report orchid_keyboard_hid_report_t;
typedef struct orchid_dualshock4_hid_report orchid_dualshock4_hid_report_t;
typedef struct orchid_xboxone_model_1708_hid_report orchid_xboxone_model_1708_hid_report_t;
typedef struct orchid_buttons_board_hid_report orchid_buttons_board_hid_report_t;

int orchid_hid_send_mouse_input(const orchid_mouse_hid_report_t* report);
int orchid_hid_send_keyboard_input(const orchid_keyboard_hid_report_t* report);
int orchid_hid_send_dualshock4_controller_input(const orchid_dualshock4_hid_report_t* report);
int orchid_hid_send_xboxone_model_1708_controller_input(const orchid_xboxone_model_1708_hid_report_t* report);
int orchid_hid_send_buttons_board_input(const orchid_buttons_board_hid_report_t* report);

