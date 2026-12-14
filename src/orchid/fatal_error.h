#pragma once

/**
 * Display an error, pause for user input, then exit the program.
 */
void orchid_fatal_error(const char* fmt, ...);

#define ORCHID_UNREACHABLE() \
  orchid_fatal_error("BUG: Unreachable code reached\nFile: %s\nLine: %d", __FILE__, __LINE__)

