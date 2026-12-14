#include <orchid/fatal_error.h>
#include <orchid/graphics/graphics.h>

#include <keypadc.h>

#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>

void orchid_fatal_error(const char* fmt, ...) {
  if (fmt) {
    char buffer[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    orchid_graphics_draw_fatal_error_screen(buffer);

    // Pause for key input.
    do
      kb_Scan();
    while (!kb_On);
  }

  exit(1);
}

