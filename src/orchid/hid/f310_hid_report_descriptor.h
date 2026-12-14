#pragma once

#include <stdint.h>

// Logitech Gamepad F310 with the switch on its back set to D (DirectInput). In that mode it is a
// plain HID joystick, the same as Logitech's older Dual Action gamepad: two sticks, a D-pad and 12
// buttons, with the triggers as buttons rather than axes. (With the switch set to X it is an
// XInput device instead, which isn't HID.)

// clang-format off

// Descriptor size: 99 (bytes)
// +----------+--------+-------------------+
// | ReportId | Kind   | ReportSizeInBytes |
// +----------+--------+-------------------+
// |   (none) | Input  |                 8 |
// |   (none) | Output |                 7 |
// +----------+--------+-------------------+
static const uint8_t orchid_f310_hid_report_descriptor[] =
{
    0x05, 0x01,                      // UsagePage(Generic Desktop[0x0001])
    0x09, 0x04,                      // UsageId(Joystick[0x0004])
    0xA1, 0x01,                      // Collection(Application)
    0xA1, 0x02,                      //     Collection(Logical)
    0x75, 0x08,                      //         ReportSize(8)
    0x95, 0x04,                      //         ReportCount(4)
    0x15, 0x00,                      //         LogicalMinimum(0)
    0x26, 0xFF, 0x00,                //         LogicalMaximum(255)
    0x35, 0x00,                      //         PhysicalMinimum(0)
    0x46, 0xFF, 0x00,                //         PhysicalMaximum(255)
    0x09, 0x30,                      //         UsageId(X[0x0030])
    0x09, 0x31,                      //         UsageId(Y[0x0031])
    0x09, 0x32,                      //         UsageId(Z[0x0032])
    0x09, 0x35,                      //         UsageId(Rz[0x0035])
    0x81, 0x02,                      //         Input(Data, Variable, Absolute, NoWrap, Linear, PreferredState, NoNullPosition, BitField)
    0x75, 0x04,                      //         ReportSize(4)
    0x95, 0x01,                      //         ReportCount(1)
    0x25, 0x07,                      //         LogicalMaximum(7)
    0x46, 0x3B, 0x01,                //         PhysicalMaximum(315)
    0x65, 0x14,                      //         Unit('degrees', EnglishRotation, Degrees:1)
    0x09, 0x39,                      //         UsageId(Hat Switch[0x0039])
    0x81, 0x42,                      //         Input(Data, Variable, Absolute, NoWrap, Linear, PreferredState, NullState, BitField)
    0x65, 0x00,                      //         Unit(None)
    0x75, 0x01,                      //         ReportSize(1)
    0x95, 0x0C,                      //         ReportCount(12)
    0x25, 0x01,                      //         LogicalMaximum(1)
    0x45, 0x01,                      //         PhysicalMaximum(1)
    0x05, 0x09,                      //         UsagePage(Button[0x0009])
    0x19, 0x01,                      //         UsageIdMin(Button 1[0x0001])
    0x29, 0x0C,                      //         UsageIdMax(Button 12[0x000C])
    0x81, 0x02,                      //         Input(Data, Variable, Absolute, NoWrap, Linear, PreferredState, NoNullPosition, BitField)
    0x06, 0x00, 0xFF,                //         UsagePage(Vendor Defined[0xFF00])
    0x75, 0x01,                      //         ReportSize(1)
    0x95, 0x10,                      //         ReportCount(16)
    0x25, 0x01,                      //         LogicalMaximum(1)
    0x45, 0x01,                      //         PhysicalMaximum(1)
    0x09, 0x01,                      //         UsageId(0x0001)
    0x81, 0x02,                      //         Input(Data, Variable, Absolute, NoWrap, Linear, PreferredState, NoNullPosition, BitField)
    0xC0,                            //     EndCollection()
    0xA1, 0x02,                      //     Collection(Logical)
    0x75, 0x08,                      //         ReportSize(8)
    0x95, 0x07,                      //         ReportCount(7)
    0x46, 0xFF, 0x00,                //         PhysicalMaximum(255)
    0x26, 0xFF, 0x00,                //         LogicalMaximum(255)
    0x09, 0x02,                      //         UsageId(0x0002)
    0x91, 0x02,                      //         Output(Data, Variable, Absolute, NoWrap, Linear, PreferredState, NoNullPosition, NonVolatile, BitField)
    0xC0,                            //     EndCollection()
    0xC0,                            // EndCollection()
};

// clang-format on

// The input report, built byte by byte with the offsets below. It has no report ID.
typedef struct orchid_f310_hid_report {
  uint8_t data[8];
} orchid_f310_hid_report_t;

#define ORCHID_F310_OFFSET_LEFT_STICK_X   0  // 0 to 255, centered at 128
#define ORCHID_F310_OFFSET_LEFT_STICK_Y   1  // 0 is up
#define ORCHID_F310_OFFSET_RIGHT_STICK_X  2
#define ORCHID_F310_OFFSET_RIGHT_STICK_Y  3  // 0 is up
#define ORCHID_F310_OFFSET_BUTTONS0       4  // D-pad in the low 4 bits, buttons 1 to 4 in the high 4
#define ORCHID_F310_OFFSET_BUTTONS1       5  // Buttons 5 to 12
// Bytes 6 and 7: vendor-defined, left 0.

#define ORCHID_F310_STICK_CENTER 0x80
#define ORCHID_F310_STICK_MAX_DEFLECTION 127

// D-pad (hat switch): 0 to 7 clockwise from up; 8 (out of range) is centered.
#define ORCHID_F310_HAT_UP         0
#define ORCHID_F310_HAT_UP_RIGHT   1
#define ORCHID_F310_HAT_RIGHT      2
#define ORCHID_F310_HAT_DOWN_RIGHT 3
#define ORCHID_F310_HAT_DOWN       4
#define ORCHID_F310_HAT_DOWN_LEFT  5
#define ORCHID_F310_HAT_LEFT       6
#define ORCHID_F310_HAT_UP_LEFT    7
#define ORCHID_F310_HAT_NONE       8

#define ORCHID_F310_BUTTONS0_X (1 << 4)  // Button 1
#define ORCHID_F310_BUTTONS0_A (1 << 5)  // Button 2
#define ORCHID_F310_BUTTONS0_B (1 << 6)  // Button 3
#define ORCHID_F310_BUTTONS0_Y (1 << 7)  // Button 4

#define ORCHID_F310_BUTTONS1_LB    (1 << 0)  // Button 5
#define ORCHID_F310_BUTTONS1_RB    (1 << 1)  // Button 6
#define ORCHID_F310_BUTTONS1_LT    (1 << 2)  // Button 7
#define ORCHID_F310_BUTTONS1_RT    (1 << 3)  // Button 8
#define ORCHID_F310_BUTTONS1_BACK  (1 << 4)  // Button 9
#define ORCHID_F310_BUTTONS1_START (1 << 5)  // Button 10
#define ORCHID_F310_BUTTONS1_LS    (1 << 6)  // Button 11
#define ORCHID_F310_BUTTONS1_RS    (1 << 7)  // Button 12
