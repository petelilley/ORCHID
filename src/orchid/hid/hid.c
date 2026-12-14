#include <orchid/hid/hid.h>
#include <orchid/hid/keyboard_hid_report_descriptor.h>
#include <orchid/hid/mouse_hid_report_descriptor.h>
#include <orchid/hid/dualshock4_hid_report_descriptor.h>
#include <orchid/hid/xboxone_model_1708_hid_report_descriptor.h>
#include <orchid/hid/buttons_board_hid_report_descriptor.h>
#include <orchid/macros.h>
#include <orchid/fatal_error.h>

#include <usbdrvce.h>

#include <stdbool.h>
#include <string.h>

static bool s_was_usb_initialized = false;
static orchid_device_type_t s_device_type;

// Set only once the host has configured the device. Endpoint 0x81 does not exist before that.
static bool s_is_usb_connected = false;
static usb_endpoint_t s_in_endpoint = NULL;

// Large enough for the largest input report of any device type.
#define MAX_REPORT_SIZE 64

// Transfer buffers must stay valid until the transfer completes, so reports are copied here
// rather than sent from the caller's (stack-allocated) report.
static uint8_t s_in_flight_report[MAX_REPORT_SIZE];
static bool s_is_transfer_in_flight = false;

// The newest report submitted while a transfer was in flight. Sent when that transfer completes,
// so that no state change (e.g. a key release) is lost.
static uint8_t s_pending_report[MAX_REPORT_SIZE];
static size_t s_pending_report_size = 0;
static bool s_has_pending_report = false;

static const usb_string_descriptor_t s_product_name = {
    .bLength = sizeof(s_product_name),
    .bDescriptorType = USB_STRING_DESCRIPTOR,
    .bString = L"ORCHID",
};

static const usb_string_descriptor_t* s_strings[] = {&s_product_name};
static const usb_string_descriptor_t s_langids = {
    .bLength = sizeof(s_langids),
    .bDescriptorType = USB_STRING_DESCRIPTOR,
    .bString =
        {
            0x0009,  // English
        },
};

static const uint8_t s_num_strings = sizeof(s_strings) / sizeof(*s_strings);

// The configuration descriptor set is built as raw bytes rather than from the usbdrvce.h structs:
// this toolchain aligns uint16_t to 2 bytes, so those structs contain padding and their sizeof does
// not match the descriptor sizes on the wire (e.g. 10 instead of 9). The library walks the set by
// bLength and rejects SET_CONFIGURATION unless the lengths add up to exactly wTotalLength.
#define LO(x) ((uint8_t)((x) & 0xFF))
#define HI(x) ((uint8_t)(((x) >> 8) & 0xFF))

#define CONFIGURATION_DESCRIPTOR_SIZE 9
#define INTERFACE_DESCRIPTOR_SIZE 9
#define HID_DESCRIPTOR_SIZE 9
#define ENDPOINT_DESCRIPTOR_SIZE 7

#define HID_DESCRIPTOR_OFFSET (CONFIGURATION_DESCRIPTOR_SIZE + INTERFACE_DESCRIPTOR_SIZE)
#define ENDPOINT_DESCRIPTOR_OFFSET (HID_DESCRIPTOR_OFFSET + HID_DESCRIPTOR_SIZE)
#define CONFIGURATION_TOTAL_SIZE (ENDPOINT_DESCRIPTOR_OFFSET + ENDPOINT_DESCRIPTOR_SIZE)

// Offsets of the fields filled in by orchid_hid_init().
#define HID_W_DESCRIPTOR_LENGTH_OFFSET (HID_DESCRIPTOR_OFFSET + 7)
#define ENDPOINT_W_MAX_PACKET_SIZE_OFFSET (ENDPOINT_DESCRIPTOR_OFFSET + 4)
#define INTERFACE_B_INTERFACE_SUB_CLASS_OFFSET (CONFIGURATION_DESCRIPTOR_SIZE + 6)
#define INTERFACE_B_INTERFACE_PROTOCOL_OFFSET (CONFIGURATION_DESCRIPTOR_SIZE + 7)

static uint8_t s_configuration1[CONFIGURATION_TOTAL_SIZE] = {
    // Configuration descriptor
    CONFIGURATION_DESCRIPTOR_SIZE,     // bLength
    USB_CONFIGURATION_DESCRIPTOR,      // bDescriptorType
    LO(CONFIGURATION_TOTAL_SIZE),      // wTotalLength
    HI(CONFIGURATION_TOTAL_SIZE),      //
    1,                                 // bNumInterfaces
    1,                                 // bConfigurationValue
    0,                                 // iConfiguration
    0b10000000,                        // bmAttributes: Bus Powered (no Remote Wakeup: it isn't supported)
    0,                                 // bMaxPower

    // Interface 0 descriptor
    INTERFACE_DESCRIPTOR_SIZE,         // bLength
    USB_INTERFACE_DESCRIPTOR,          // bDescriptorType
    0,                                 // bInterfaceNumber
    0,                                 // bAlternateSetting
    1,                                 // bNumEndpoints
    USB_HID_CLASS,                     // bInterfaceClass
    0,                                 // bInterfaceSubClass: set by orchid_hid_init()
    0,                                 // bInterfaceProtocol: set by orchid_hid_init()
    0,                                 // iInterface

    // HID descriptor
    HID_DESCRIPTOR_SIZE,               // bLength
    0x21,                              // bDescriptorType: HID
    LO(0x0110),                        // bcdHID: HID Class Spec release number 1.10
    HI(0x0110),                        //
    0,                                 // bCountryCode
    1,                                 // bNumDescriptors
    0x22,                              // bDescriptorType: Report
    0,                                 // wDescriptorLength: set by orchid_hid_init()
    0,                                 //

    // Endpoint 0x81 descriptor
    ENDPOINT_DESCRIPTOR_SIZE,          // bLength
    USB_ENDPOINT_DESCRIPTOR,           // bDescriptorType
    USB_DEVICE_TO_HOST | 1,            // bEndpointAddress
    USB_INTERRUPT_TRANSFER,            // bmAttributes
    0,                                 // wMaxPacketSize: set by orchid_hid_init()
    0,                                 //
    1,                                 // bInterval
};

static const usb_configuration_descriptor_t* s_configurations[1] = {
    (const usb_configuration_descriptor_t*)s_configuration1,
};

static usb_device_descriptor_t s_device = {
    .bLength = sizeof(s_device),
    .bDescriptorType = USB_DEVICE_DESCRIPTOR,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0,
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = 0x40,
    .idVendor = 0x0,      // TEMPORARY
    .idProduct = 0x0,     // TEMPORARY
    .bcdDevice = 0x0000,  // TEMPORARY
    .iManufacturer = 0,
    .iProduct = 0,
    .iSerialNumber = 0,
    .bNumConfigurations = 1,
};

static usb_standard_descriptors_t s_standard;

// Checks if the setup event data is a valid Get_Descriptor Request
static bool is_get_descriptor_report_request(usb_control_setup_t* setup_event_data) {
  // bmRequestType
  bool request_type_is_expected = (setup_event_data->bmRequestType == 0b10000001);
  // bRequest
  bool request_is_expected = (setup_event_data->bRequest == 0x06);  // GET_DESCRIPTOR
  // wValue
  bool descriptor_type_is_expected = ((setup_event_data->wValue >> 8) == 0x22);     // Report
  bool descriptor_index_is_expected = ((setup_event_data->wValue & 0xFF) == 0x00);  // Index 0
  // wIndex
  bool interface_is_expected = (setup_event_data->wIndex == 0x00);  // Interface 0

  // Don't care about Descriptor Length (wLength)

  return request_type_is_expected && request_is_expected && descriptor_type_is_expected &&
         descriptor_index_is_expected && interface_is_expected;
}

static bool is_get_descriptor_hid_request(usb_control_setup_t* setup_event_data) {
  // bmRequestType
  bool request_type_is_expected = (setup_event_data->bmRequestType == 0b10000001);
  // bRequest
  bool request_is_expected = (setup_event_data->bRequest == 0x06);  // GET_DESCRIPTOR
  // wValue
  bool descriptor_type_is_expected = ((setup_event_data->wValue >> 8) == 0x21);     // HID
  bool descriptor_index_is_expected = ((setup_event_data->wValue & 0xFF) == 0x00);  // Index 0
  // wIndex
  bool interface_is_expected = (setup_event_data->wIndex == 0x00);  // Interface 0

  // Don't care about Descriptor Length (wLength)

  return request_type_is_expected && request_is_expected && descriptor_type_is_expected &&
         descriptor_index_is_expected && interface_is_expected;
}

static void* get_report_descriptor_data(void) {
  switch (s_device_type) {
    case ORCHID_MOUSE:
      return (void*)orchid_mouse_hid_report_descriptor;
    case ORCHID_KEYBOARD:
      return (void*)orchid_keyboard_hid_report_descriptor;
    case ORCHID_DUALSHOCK4_CONTROLLER:
      return (void*)orchid_dualshock4_hid_report_descriptor;
    case ORCHID_XBOXONE_CONTROLLER:
      return (void*)orchid_xboxone_model_1708_hid_report_descriptor;
    case ORCHID_BUTTONS_BOARD:
      return (void*)orchid_buttons_board_hid_report_descriptor;
  }
}

static uint16_t get_report_descriptor_length(void) {
  switch (s_device_type) {
    case ORCHID_MOUSE:
      return sizeof(orchid_mouse_hid_report_descriptor);
    case ORCHID_KEYBOARD:
      return sizeof(orchid_keyboard_hid_report_descriptor);
    case ORCHID_DUALSHOCK4_CONTROLLER:
      return sizeof(orchid_dualshock4_hid_report_descriptor);
    case ORCHID_XBOXONE_CONTROLLER:
      return sizeof(orchid_xboxone_model_1708_hid_report_descriptor);
    case ORCHID_BUTTONS_BOARD:
      return sizeof(orchid_buttons_board_hid_report_descriptor);
  }
}

static void reset_connection_state(void) {
  s_is_usb_connected = false;
  s_in_endpoint = NULL;
  s_is_transfer_in_flight = false;
  s_has_pending_report = false;
}

static usb_endpoint_t get_control_endpoint(void) {
  usb_device_t host = usb_FindDevice(NULL, NULL, USB_SKIP_HUBS);
  return host ? usb_GetDeviceEndpoint(host, 0) : NULL;
}

// Answers a request with data on the default control endpoint. Returns USB_IGNORE on success, which
// tells the library the request was answered here and must not also be handled automatically.
static usb_error_t send_control_data(const usb_control_setup_t* setup, const void* data, uint16_t length) {
  usb_endpoint_t control_endpoint = get_control_endpoint();
  if (!control_endpoint)
    return USB_ERROR_NO_DEVICE;

  // Never send more than the host asked for.
  usb_error_t result =
      usb_ScheduleTransfer(control_endpoint, (void*)data, MIN(length, setup->wLength), NULL, NULL);
  return (result == USB_SUCCESS) ? USB_IGNORE : result;
}

// Receives (and discards) the data of a host-to-device request, e.g. a DualShock 4 output report
// setting rumble or the light bar, which ORCHID doesn't support. Accepting it keeps drivers from
// seeing errors.
static usb_error_t receive_control_data(const usb_control_setup_t* setup) {
  static uint8_t s_buffer[64];
  if (setup->wLength > sizeof(s_buffer))
    return USB_SUCCESS;  // Too large: let the library reject it.

  usb_endpoint_t control_endpoint = get_control_endpoint();
  if (!control_endpoint)
    return USB_ERROR_NO_DEVICE;

  usb_error_t result = usb_ScheduleControlTransfer(control_endpoint, setup, s_buffer, NULL, NULL);
  return (result == USB_SUCCESS) ? USB_IGNORE : result;
}

// HID class requests (HID 1.11 section 7.2), on interface 0.
#define HID_REQUEST_TYPE_GET (USB_DEVICE_TO_HOST | USB_CLASS_REQUEST | USB_RECIPIENT_INTERFACE)
#define HID_REQUEST_TYPE_SET (USB_CLASS_REQUEST | USB_RECIPIENT_INTERFACE)
#define HID_GET_REPORT 0x01
#define HID_SET_REPORT 0x09
#define HID_REPORT_TYPE_FEATURE 0x03

static bool is_get_feature_report_request(const usb_control_setup_t* setup) {
  return setup->bmRequestType == HID_REQUEST_TYPE_GET && setup->bRequest == HID_GET_REPORT &&
         (setup->wValue >> 8) == HID_REPORT_TYPE_FEATURE && setup->wIndex == 0;
}

static bool is_set_report_request(const usb_control_setup_t* setup) {
  return setup->bmRequestType == HID_REQUEST_TYPE_SET && setup->bRequest == HID_SET_REPORT &&
         setup->wIndex == 0;
}

// Feature reports a device type answers GET_REPORT with. Returns false if it has none for the ID.
static bool get_feature_report(uint8_t report_id, const uint8_t** data, uint16_t* length) {
  if (s_device_type != ORCHID_DUALSHOCK4_CONTROLLER)
    return false;

  switch (report_id) {
    case 0x02:
      *data = orchid_dualshock4_feature_report_calibration;
      *length = sizeof(orchid_dualshock4_feature_report_calibration);
      return true;
    case 0x12:
      *data = orchid_dualshock4_feature_report_pairing_info;
      *length = sizeof(orchid_dualshock4_feature_report_pairing_info);
      return true;
    case 0xA3:
      *data = orchid_dualshock4_feature_report_firmware_info;
      *length = sizeof(orchid_dualshock4_feature_report_firmware_info);
      return true;
    default:
      return false;
  }
}

static usb_error_t handle_usb_event(usb_event_t event, void* eventData, usb_callback_data_t* callback_data) {
  (void)callback_data;

  switch (event) {
    case USB_DEFAULT_SETUP_EVENT: {
      const usb_control_setup_t* setup = (const usb_control_setup_t*)eventData;
      if (is_get_descriptor_report_request((usb_control_setup_t*)setup)) {
        return send_control_data(setup, get_report_descriptor_data(), get_report_descriptor_length());
      }
      if (is_get_descriptor_hid_request((usb_control_setup_t*)setup)) {
        return send_control_data(setup, &s_configuration1[HID_DESCRIPTOR_OFFSET], HID_DESCRIPTOR_SIZE);
      }
      if (is_get_feature_report_request(setup)) {
        const uint8_t* data;
        uint16_t length;
        if (get_feature_report((uint8_t)setup->wValue, &data, &length))
          return send_control_data(setup, data, length);
      }
      if (is_set_report_request(setup)) {
        return receive_control_data(setup);
      }
      // Let the library handle all other requests (unsupported ones are stalled).
      return USB_SUCCESS;
    }
    case USB_HOST_CONFIGURE_EVENT: {
      // The interrupt IN endpoint only exists once the host has selected a configuration.
      reset_connection_state();
      usb_device_t host = usb_FindDevice(NULL, NULL, USB_SKIP_HUBS);
      if (host) {
        s_in_endpoint = usb_GetDeviceEndpoint(host, USB_DEVICE_TO_HOST | 1);
        s_is_usb_connected = (s_in_endpoint != NULL);
      }
      return USB_SUCCESS;
    }
    case USB_DEVICE_DISCONNECTED_EVENT:
      reset_connection_state();
      return USB_SUCCESS;
    default:
      return USB_SUCCESS;
  }
}

static uint16_t get_max_packet_size(void) {
  switch (s_device_type) {
    case ORCHID_MOUSE:
      return sizeof(orchid_mouse_hid_report_t);
    case ORCHID_KEYBOARD:
      return sizeof(orchid_keyboard_hid_report_t);
    case ORCHID_DUALSHOCK4_CONTROLLER:
      return sizeof(orchid_dualshock4_hid_report_t);
    case ORCHID_XBOXONE_CONTROLLER:
      return sizeof(orchid_xboxone_model_1708_hid_report_t);
    case ORCHID_BUTTONS_BOARD:
      return sizeof(orchid_buttons_board_hid_report_t);
  }
}

static void get_product_info(uint16_t* vendor_id, uint16_t* product_id, uint16_t* bcd_device) {
  // http://www.linux-usb.org/usb.ids
  switch (s_device_type) {
    case ORCHID_DUALSHOCK4_CONTROLLER:
      *vendor_id = 0x054C;   // Sony Corp.
      *product_id = 0x05C4;  // Sony Computer Entertainment Wireless Controller
      *bcd_device = 0x0100;  // Version 1.00
      break;
    case ORCHID_XBOXONE_CONTROLLER:
      *vendor_id = 0x045E;   // Microsoft Corp.
      *product_id = 0x02D1;  // Xbox One Controller
      *bcd_device = 0x0101;  // Version 1.01 ??
      break;
    case ORCHID_BUTTONS_BOARD:
    case ORCHID_MOUSE:
    case ORCHID_KEYBOARD:
      *vendor_id = 0x0000;
      *product_id = 0x0000;
      *bcd_device = 0x0000;
      break;
  }
}

// HID interface subclass and protocol (HID 1.11 section 4.2, 4.3).
static void get_interface_type(uint8_t* sub_class, uint8_t* protocol) {
  switch (s_device_type) {
    case ORCHID_KEYBOARD:
    case ORCHID_MOUSE:
      // Boot keyboard, as before.
      // TODO: The mouse should be protocol 2 (boot mouse).
      *sub_class = 1;
      *protocol = 1;
      break;
    case ORCHID_DUALSHOCK4_CONTROLLER:
    case ORCHID_XBOXONE_CONTROLLER:
    case ORCHID_BUTTONS_BOARD:
      // No boot interface.
      *sub_class = 0;
      *protocol = 0;
      break;
  }
}

void orchid_hid_init(orchid_device_type_t device_type) {
  s_device_type = device_type;

  // Initialize configuration descriptor
  uint8_t interface_sub_class, interface_protocol;
  get_interface_type(&interface_sub_class, &interface_protocol);
  s_configuration1[INTERFACE_B_INTERFACE_SUB_CLASS_OFFSET] = interface_sub_class;
  s_configuration1[INTERFACE_B_INTERFACE_PROTOCOL_OFFSET] = interface_protocol;

  uint16_t report_descriptor_length = get_report_descriptor_length();
  s_configuration1[HID_W_DESCRIPTOR_LENGTH_OFFSET] = LO(report_descriptor_length);
  s_configuration1[HID_W_DESCRIPTOR_LENGTH_OFFSET + 1] = HI(report_descriptor_length);

  uint16_t max_packet_size = get_max_packet_size();
  s_configuration1[ENDPOINT_W_MAX_PACKET_SIZE_OFFSET] = LO(max_packet_size);
  s_configuration1[ENDPOINT_W_MAX_PACKET_SIZE_OFFSET + 1] = HI(max_packet_size);

  // Initialize device descriptor
  get_product_info(&s_device.idVendor, &s_device.idProduct, &s_device.bcdDevice);

  // Initialize standard descriptor
  {
    s_standard.device = &s_device;
    s_standard.configurations = s_configurations;
    s_standard.langids = &s_langids;
    s_standard.numStrings = s_num_strings;
    s_standard.strings = s_strings;
  }

  usb_error_t result = usb_Init(handle_usb_event, NULL, &s_standard, USB_DEFAULT_INIT_FLAGS);
  s_was_usb_initialized = (result == USB_SUCCESS);

  if (result != USB_SUCCESS) {
    orchid_fatal_error("usb_Init failed: %u", result);
  }
}

void orchid_hid_deinit(void) {
  if (s_was_usb_initialized) {
    // Reset first so that transfer callbacks fired during cleanup don't schedule anything new.
    reset_connection_state();
    usb_Cleanup();
    s_was_usb_initialized = false;
  }
}

bool orchid_is_usb_connected(void) {
  return s_is_usb_connected;
}

void orchid_hid_handle_events(void) {
  if (!s_was_usb_initialized)
    return;

  usb_HandleEvents();
}

static usb_error_t schedule_report(const void* report, size_t report_size);

static usb_error_t handle_report_transfer_complete(usb_endpoint_t endpoint,
                                                   usb_transfer_status_t status,
                                                   size_t transferred,
                                                   usb_transfer_data_t* data) {
  (void)endpoint;
  (void)transferred;
  (void)data;

  s_is_transfer_in_flight = false;

  if (status & USB_TRANSFER_NO_DEVICE) {
    reset_connection_state();
    return USB_SUCCESS;
  }

  // Send the newest report that arrived while this one was in flight.
  if (s_has_pending_report && s_is_usb_connected) {
    s_has_pending_report = false;
    schedule_report(s_pending_report, s_pending_report_size);
  }

  return USB_SUCCESS;
}

static usb_error_t schedule_report(const void* report, size_t report_size) {
  memcpy(s_in_flight_report, report, report_size);

  usb_error_t result = usb_ScheduleInterruptTransfer(s_in_endpoint, s_in_flight_report, report_size,
                                                     handle_report_transfer_complete, NULL);
  if (result == USB_SUCCESS) {
    s_is_transfer_in_flight = true;
  } else if (result == USB_ERROR_NO_DEVICE) {
    reset_connection_state();
  }

  return result;
}

static int orchid_hid_send_input(orchid_device_type_t device_type, const void* report, size_t report_size) {
  if (!s_is_usb_connected || !s_in_endpoint || s_device_type != device_type)
    return USB_SUCCESS;

  if (report_size > MAX_REPORT_SIZE)
    return USB_ERROR_INVALID_PARAM;

  if (s_is_transfer_in_flight) {
    // Keep only the newest report; it is sent when the current transfer completes.
    memcpy(s_pending_report, report, report_size);
    s_pending_report_size = report_size;
    s_has_pending_report = true;
    return USB_SUCCESS;
  }

  return schedule_report(report, report_size);
}

int orchid_hid_send_mouse_input(const orchid_mouse_hid_report_t* report) {
  return orchid_hid_send_input(ORCHID_MOUSE, (void*)report, sizeof(orchid_mouse_hid_report_t));
}

int orchid_hid_send_keyboard_input(const orchid_keyboard_hid_report_t* report) {
  return orchid_hid_send_input(ORCHID_KEYBOARD, (void*)report, sizeof(orchid_keyboard_hid_report_t));
}

int orchid_hid_send_dualshock4_controller_input(const orchid_dualshock4_hid_report_t* report) {
  return orchid_hid_send_input(ORCHID_DUALSHOCK4_CONTROLLER, (void*)report,
                               sizeof(orchid_dualshock4_hid_report_t));
}

int orchid_hid_send_xboxone_model_1708_controller_input(
    const orchid_xboxone_model_1708_hid_report_t* report) {
  return orchid_hid_send_input(ORCHID_XBOXONE_CONTROLLER, (void*)report,
                               sizeof(orchid_xboxone_model_1708_hid_report_t));
}

int orchid_hid_send_buttons_board_input(const orchid_buttons_board_hid_report_t* report) {
  return orchid_hid_send_input(ORCHID_BUTTONS_BOARD, (void*)report,
                               sizeof(orchid_buttons_board_hid_report_t));
}

