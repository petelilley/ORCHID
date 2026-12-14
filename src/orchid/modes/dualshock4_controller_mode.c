#include <orchid/modes/dualshock4_controller_mode.h>
#include <orchid/modes/common_controller_mode.h>

void orchid_process_dualshock4_controller_mode(bool were_keys_changed) {
  orchid_process_controller_axis_intensity();

  (void)were_keys_changed;
}

