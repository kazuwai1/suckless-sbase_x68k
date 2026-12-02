# sbase version
VERSION = 0.1

# paths
PREFIX = /usr/local
MANPREFIX = $(PREFIX)/share/man

# tools
CC = m68k-xelf-gcc
AR = m68k-xelf-ar
RANLIB = m68k-xelf-ranlib
SMAKE = $(MAKE)

# flags
ARFLAGS  = -rvU
CFLAGS   = -m68000 -Os -std=c99 -Wall -I. -ffunction-sections -fdata-sections
LDFLAGS  = -s -specs=hupair.specs -Wl,--gc-sections
