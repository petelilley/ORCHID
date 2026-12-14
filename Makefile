# ----------------------------
# Makefile Options
# ----------------------------

NAME = ORCHID
# ICON = icon.png
DESCRIPTION = "Outrageously Repurposed Calculator Human Interface Device"
COMPRESSED = NO

CFLAGS = -Wall -Wextra -pedantic -Werror -Wno-gnu-binary-literal -Wno-c23-extensions -Wno-gnu-flexible-array-initializer -Wno-unused-variable -Wno-format -Oz

# ----------------------------

include $(shell cedev-config --makefile)
